#ifndef KEY_HIERARCHY_H
#define KEY_HIERARCHY_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#define KEY_SIZE_BYTES 32U

typedef struct {
    uint8_t drk[KEY_SIZE_BYTES]; /* Hardware-bound Device Root Key (non-exportable) */
    uint8_t kek[KEY_SIZE_BYTES]; /* Derived Key Encryption Key */
    bool kek_valid;
} key_hierarchy_t;

void secure_zeroize(void *ptr, size_t len);
void key_hierarchy_init(key_hierarchy_t *kh, const uint8_t drk[KEY_SIZE_BYTES]);
bool key_wrap_session(const key_hierarchy_t *kh,
                      const uint8_t session_key[KEY_SIZE_BYTES],
                      uint8_t wrapped_out[KEY_SIZE_BYTES]);
bool key_unwrap_session(const key_hierarchy_t *kh,
                        const uint8_t wrapped_in[KEY_SIZE_BYTES],
                        uint8_t session_out[KEY_SIZE_BYTES]);
void key_hierarchy_wipe_ram(key_hierarchy_t *kh);

#endif /* KEY_HIERARCHY_H */
