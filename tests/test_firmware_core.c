#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../firmware/core/policy.h"
#include "../firmware/core/key_hierarchy.h"
#include "../firmware/core/atomic_storage.h"
#include "../firmware/core/secure_boot.h"

static void test_policy_transitions(void) {
    policy_ctx_t ctx;
    policy_init(&ctx, 3700U);
    assert(ctx.state == STATE_NORMAL);
    assert(policy_allow_crypto(&ctx));

    /* Low energy transition */
    policy_step(&ctx, 3050U, false, false, false, false, 100U);
    assert(ctx.state == STATE_LOW_ENERGY);
    assert(policy_allow_crypto(&ctx)); /* Crypto still allowed, never weakened */

    /* Critical battery -> LOCKDOWN + RAM wipe */
    policy_step(&ctx, 2750U, false, false, false, false, 100U);
    assert(ctx.state == STATE_LOCKDOWN);
    assert(ctx.lock_reason == LOCK_BATTERY_CRITICAL);
    assert(ctx.keys_in_ram_wiped);
    assert(!policy_allow_crypto(&ctx));

    /* Recovery after battery restored */
    assert(policy_recover(&ctx, false, 3600U));
    assert(ctx.state == STATE_NORMAL);
    assert(!ctx.keys_in_ram_wiped);

    /* Auth flood -> ALERT with backoff -> LOCKDOWN */
    for (int i = 0; i < 4; i++) {
        policy_step(&ctx, 3600U, false, true, false, true, 0U);
        assert(ctx.state == STATE_ALERT);
        assert(!policy_allow_crypto(&ctx)); /* Blocked by backoff */
    }
    policy_step(&ctx, 3600U, false, true, false, true, 0U);
    assert(ctx.state == STATE_LOCKDOWN);
    assert(ctx.lock_reason == LOCK_AUTH_FLOOD);

    /* Unauthenticated reset cannot clear AUTH_FLOOD */
    assert(!policy_recover(&ctx, false, 3600U));
    assert(policy_recover(&ctx, true, 3600U));
    assert(ctx.state == STATE_NORMAL);

    /* Physical tamper -> immediate LOCKDOWN */
    policy_step(&ctx, 3600U, true, false, false, false, 0U);
    assert(ctx.state == STATE_LOCKDOWN);
    assert(ctx.lock_reason == LOCK_TAMPER);
    assert(ctx.keys_in_ram_wiped);
}

static void test_key_hierarchy_and_zeroize(void) {
    key_hierarchy_t kh;
    uint8_t drk[KEY_SIZE_BYTES];
    uint8_t session[KEY_SIZE_BYTES];
    uint8_t wrapped[KEY_SIZE_BYTES];
    uint8_t unwrapped[KEY_SIZE_BYTES];

    memset(drk, 0x11, sizeof(drk));
    memset(session, 0x42, sizeof(session));

    key_hierarchy_init(&kh, drk);
    assert(key_wrap_session(&kh, session, wrapped));
    assert(memcmp(wrapped, session, KEY_SIZE_BYTES) != 0);
    assert(key_unwrap_session(&kh, wrapped, unwrapped));
    assert(memcmp(unwrapped, session, KEY_SIZE_BYTES) == 0);

    /* Zeroize RAM */
    key_hierarchy_wipe_ram(&kh);
    assert(!kh.kek_valid);
    for (size_t i = 0; i < KEY_SIZE_BYTES; i++) {
        assert(kh.kek[i] == 0U);
    }
    assert(!key_unwrap_session(&kh, wrapped, unwrapped));
}

static void test_atomic_storage_power_loss(void) {
    atomic_nv_t nv;
    atomic_nv_init(&nv);

    uint8_t k1[KEY_SIZE_BYTES];
    uint8_t k2[KEY_SIZE_BYTES];
    uint8_t out[KEY_SIZE_BYTES];
    uint32_t seq = 0U;

    memset(k1, 0xAA, sizeof(k1));
    memset(k2, 0xBB, sizeof(k2));

    assert(atomic_nv_write(&nv, k1, false));
    assert(atomic_nv_read(&nv, out, &seq));
    assert(seq == 1U);
    assert(memcmp(out, k1, KEY_SIZE_BYTES) == 0);

    /* Simulate brownout mid-write of k2 */
    assert(!atomic_nv_write(&nv, k2, true));
    /* Previous valid key k1 must remain intact */
    assert(atomic_nv_read(&nv, out, &seq));
    assert(seq == 1U);
    assert(memcmp(out, k1, KEY_SIZE_BYTES) == 0);
}

static void test_secure_boot_anti_rollback(void) {
    boot_security_state_t bs;
    secure_boot_init(&bs, 2U);
    assert(!bs.debug_port_locked);
    assert(bs.using_dev_keys);

    fw_header_t valid_v3 = { FW_MAGIC, 3U, 4096U, 0xCAFEBABEU };
    fw_header_t rollback_v1 = { FW_MAGIC, 1U, 4096U, 0xCAFEBABEU };
    fw_header_t bad_sig = { FW_MAGIC, 4U, 4096U, 0xBAD00000U };

    assert(secure_boot_verify_and_update(&bs, &valid_v3));
    assert(bs.monotonic_version == 3U);
    assert(!secure_boot_verify_and_update(&bs, &rollback_v1));
    assert(!secure_boot_verify_and_update(&bs, &bad_sig));
}

int main(void) {
    test_policy_transitions();
    test_key_hierarchy_and_zeroize();
    test_atomic_storage_power_loss();
    test_secure_boot_anti_rollback();
    printf("All C firmware core unit tests passed.\n");
    return 0;
}
