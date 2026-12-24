#ifndef POLICY_H
#define POLICY_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    STATE_NORMAL = 0,
    STATE_ALERT,
    STATE_LOW_ENERGY,
    STATE_LOCKDOWN
} policy_state_t;

typedef enum {
    LOCK_NONE = 0,
    LOCK_BATTERY_CRITICAL,
    LOCK_AUTH_FLOOD,
    LOCK_TAMPER
} lockdown_reason_t;

typedef struct {
    policy_state_t state;
    lockdown_reason_t lock_reason;
    uint32_t failed_auth_count;
    uint32_t req_count_window;
    uint32_t backoff_ms;
    uint32_t battery_mv;
    bool tamper_detected;
    bool keys_in_ram_wiped;
} policy_ctx_t;

/* Thresholds (millivolts) */
#define BATTERY_LOW_MV      3100U
#define BATTERY_CRIT_MV     2800U
#define MAX_FAILED_AUTH     5U
#define MAX_REQ_PER_WINDOW  10U

void policy_init(policy_ctx_t *ctx, uint32_t initial_battery_mv);
policy_state_t policy_step(policy_ctx_t *ctx,
                           uint32_t battery_mv,
                           bool tamper_irq,
                           bool auth_attempted,
                           bool auth_success,
                           bool is_crypto_request,
                           uint32_t elapsed_ms);
bool policy_allow_crypto(const policy_ctx_t *ctx);
bool policy_recover(policy_ctx_t *ctx, bool authenticated_reset, uint32_t battery_mv);

#endif /* POLICY_H */
