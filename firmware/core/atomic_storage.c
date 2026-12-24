#include "atomic_storage.h"
#include <string.h>

#define SLOT_MAGIC 0x4B455953U /* "KEYS" */

static uint32_t crc32_compute(const uint8_t *data, size_t len) {
    uint32_t crc = 0xFFFFFFFFU;
    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int b = 0; b < 8; b++) {
            uint32_t mask = -(crc & 1U);
            crc = (crc >> 1) ^ (0xEDB88320U & mask);
        }
    }
    return ~crc;
}

static uint32_t slot_crc(const storage_slot_t *slot) {
    return crc32_compute((const uint8_t *)slot, offsetof(storage_slot_t, crc32));
}

static bool slot_valid(const storage_slot_t *slot) {
    return (slot->magic == SLOT_MAGIC) && (slot->crc32 == slot_crc(slot));
}

void atomic_nv_init(atomic_nv_t *nv) {
    memset(nv, 0, sizeof(*nv));
}

bool atomic_nv_write(atomic_nv_t *nv, const uint8_t wrapped_key[KEY_SIZE_BYTES], bool simulate_power_loss) {
    bool a_ok = slot_valid(&nv->slot_a);
    bool b_ok = slot_valid(&nv->slot_b);

    uint32_t next_seq = 1U;
    storage_slot_t *target = &nv->slot_a;

    if (a_ok && b_ok) {
        if (nv->slot_a.seq >= nv->slot_b.seq) {
            next_seq = nv->slot_a.seq + 1U;
            target = &nv->slot_b;
        } else {
            next_seq = nv->slot_b.seq + 1U;
            target = &nv->slot_a;
        }
    } else if (a_ok) {
        next_seq = nv->slot_a.seq + 1U;
        target = &nv->slot_b;
    } else if (b_ok) {
        next_seq = nv->slot_b.seq + 1U;
        target = &nv->slot_a;
    }

    storage_slot_t staging;
    staging.magic = SLOT_MAGIC;
    staging.seq = next_seq;
    memcpy(staging.wrapped_key, wrapped_key, KEY_SIZE_BYTES);
    staging.crc32 = slot_crc(&staging);

    if (simulate_power_loss) {
        /* Simulate brownout mid-write: partial/corrupted write to target slot */
        target->magic = SLOT_MAGIC;
        target->seq = next_seq;
        target->crc32 = 0xDEADBEEFU;
        return false;
    }

    *target = staging;
    return true;
}

bool atomic_nv_read(const atomic_nv_t *nv, uint8_t wrapped_key_out[KEY_SIZE_BYTES], uint32_t *seq_out) {
    bool a_ok = slot_valid(&nv->slot_a);
    bool b_ok = slot_valid(&nv->slot_b);

    const storage_slot_t *best = NULL;
    if (a_ok && b_ok) {
        best = (nv->slot_a.seq >= nv->slot_b.seq) ? &nv->slot_a : &nv->slot_b;
    } else if (a_ok) {
        best = &nv->slot_a;
    } else if (b_ok) {
        best = &nv->slot_b;
    } else {
        return false;
    }

    memcpy(wrapped_key_out, best->wrapped_key, KEY_SIZE_BYTES);
    if (seq_out != NULL) {
        *seq_out = best->seq;
    }
    return true;
}
