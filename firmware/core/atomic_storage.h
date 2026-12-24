#ifndef ATOMIC_STORAGE_H
#define ATOMIC_STORAGE_H

#include <stdbool.h>
#include <stdint.h>
#include "key_hierarchy.h"

typedef struct {
    uint32_t magic;
    uint32_t seq;
    uint8_t wrapped_key[KEY_SIZE_BYTES];
    uint32_t crc32;
} storage_slot_t;

typedef struct {
    storage_slot_t slot_a;
    storage_slot_t slot_b;
} atomic_nv_t;

void atomic_nv_init(atomic_nv_t *nv);
bool atomic_nv_write(atomic_nv_t *nv, const uint8_t wrapped_key[KEY_SIZE_BYTES], bool simulate_power_loss);
bool atomic_nv_read(const atomic_nv_t *nv, uint8_t wrapped_key_out[KEY_SIZE_BYTES], uint32_t *seq_out);

#endif /* ATOMIC_STORAGE_H */
