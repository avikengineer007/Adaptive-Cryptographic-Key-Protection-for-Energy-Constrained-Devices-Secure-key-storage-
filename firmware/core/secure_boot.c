#include "secure_boot.h"

/*
 * WARNING: Development keys are enabled by default.
 * Do NOT set debug_port_locked = true or blow RDP/TZ fuses on hardware
 * until production keys are provisioned and verified.
 */
#define DEV_KEY_TAG 0xCAFEBABEU

void secure_boot_init(boot_security_state_t *bs, uint32_t initial_version) {
    bs->monotonic_version = initial_version;
    bs->debug_port_locked = false;
    bs->using_dev_keys = true;
}

bool secure_boot_verify_and_update(boot_security_state_t *bs, const fw_header_t *hdr) {
    if (hdr->magic != FW_MAGIC || hdr->image_len == 0U) {
        return false;
    }
    /* Anti-rollback check */
    if (hdr->version < bs->monotonic_version) {
        return false;
    }
    /* Signature check (development tag stub; use ECDSA-P256 on target) */
    if (hdr->signature_tag != DEV_KEY_TAG) {
        return false;
    }

    bs->monotonic_version = hdr->version;
    return true;
}
