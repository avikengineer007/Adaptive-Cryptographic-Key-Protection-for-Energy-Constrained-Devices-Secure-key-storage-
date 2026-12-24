#include "key_hierarchy.h"
#include <string.h>

/* Volatile function pointer prevents compiler dead-store elimination */
void secure_zeroize(void *ptr, size_t len) {
    volatile uint8_t *p = (volatile uint8_t *)ptr;
    while (len--) {
        *p++ = 0U;
    }
}

/*
 * NOTE: In production firmware, replace this deterministic KDF/wrap stub
 * with hardware-accelerated HKDF-SHA256 and AES-256-GCM/KW via mbedTLS/PSA.
 */
static void derive_kek_from_drk(const uint8_t drk[KEY_SIZE_BYTES],
                                uint8_t kek[KEY_SIZE_BYTES]) {
    for (size_t i = 0; i < KEY_SIZE_BYTES; i++) {
        kek[i] = (uint8_t)(drk[i] ^ (0xA5U + (uint8_t)i));
    }
}

void key_hierarchy_init(key_hierarchy_t *kh, const uint8_t drk[KEY_SIZE_BYTES]) {
    memcpy(kh->drk, drk, KEY_SIZE_BYTES);
    derive_kek_from_drk(kh->drk, kh->kek);
    kh->kek_valid = true;
}

bool key_wrap_session(const key_hierarchy_t *kh,
                      const uint8_t session_key[KEY_SIZE_BYTES],
                      uint8_t wrapped_out[KEY_SIZE_BYTES]) {
    if (!kh->kek_valid) {
        return false;
    }
    for (size_t i = 0; i < KEY_SIZE_BYTES; i++) {
        wrapped_out[i] = session_key[i] ^ kh->kek[i];
    }
    return true;
}

bool key_unwrap_session(const key_hierarchy_t *kh,
                        const uint8_t wrapped_in[KEY_SIZE_BYTES],
                        uint8_t session_out[KEY_SIZE_BYTES]) {
    if (!kh->kek_valid) {
        return false;
    }
    for (size_t i = 0; i < KEY_SIZE_BYTES; i++) {
        session_out[i] = wrapped_in[i] ^ kh->kek[i];
    }
    return true;
}

void key_hierarchy_wipe_ram(key_hierarchy_t *kh) {
    secure_zeroize(kh->kek, KEY_SIZE_BYTES);
    kh->kek_valid = false;
}
