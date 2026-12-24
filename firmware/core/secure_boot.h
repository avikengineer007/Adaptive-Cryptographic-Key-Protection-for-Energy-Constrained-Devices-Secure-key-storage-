#ifndef SECURE_BOOT_H
#define SECURE_BOOT_H

#include <stdbool.h>
#include <stdint.h>

#define FW_MAGIC 0x4657494DU /* "FWIM" */

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t image_len;
    uint32_t signature_tag; /* Development-key tag; replace with ECDSA-P256 in prod */
} fw_header_t;

typedef struct {
    uint32_t monotonic_version;
    bool debug_port_locked;
    bool using_dev_keys;
} boot_security_state_t;

void secure_boot_init(boot_security_state_t *bs, uint32_t initial_version);
bool secure_boot_verify_and_update(boot_security_state_t *bs, const fw_header_t *hdr);

#endif /* SECURE_BOOT_H */
