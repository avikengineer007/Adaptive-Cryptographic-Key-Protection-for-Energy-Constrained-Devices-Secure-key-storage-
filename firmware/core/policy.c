#include "policy.h"

static void enter_lockdown(policy_ctx_t *ctx, lockdown_reason_t reason) {
    ctx->state = STATE_LOCKDOWN;
    ctx->lock_reason = reason;
    ctx->keys_in_ram_wiped = true;
}

void policy_init(policy_ctx_t *ctx, uint32_t initial_battery_mv) {
    ctx->state = STATE_NORMAL;
    ctx->lock_reason = LOCK_NONE;
    ctx->failed_auth_count = 0U;
    ctx->req_count_window = 0U;
    ctx->backoff_ms = 0U;
    ctx->battery_mv = initial_battery_mv;
    ctx->tamper_detected = false;
    ctx->keys_in_ram_wiped = false;

    if (initial_battery_mv <= BATTERY_CRIT_MV) {
        enter_lockdown(ctx, LOCK_BATTERY_CRITICAL);
    } else if (initial_battery_mv <= BATTERY_LOW_MV) {
        ctx->state = STATE_LOW_ENERGY;
    }
}

policy_state_t policy_step(policy_ctx_t *ctx,
                           uint32_t battery_mv,
                           bool tamper_irq,
                           bool auth_attempted,
                           bool auth_success,
                           bool is_crypto_request,
                           uint32_t elapsed_ms) {
    ctx->battery_mv = battery_mv;

    /* 1. Physical tamper always forces immediate LOCKDOWN and RAM wipe */
    if (tamper_irq) {
        ctx->tamper_detected = true;
        enter_lockdown(ctx, LOCK_TAMPER);
        return ctx->state;
    }

    /* 2. Critical battery always fails secure */
    if (battery_mv <= BATTERY_CRIT_MV) {
        enter_lockdown(ctx, LOCK_BATTERY_CRITICAL);
        return ctx->state;
    }

    /* 3. If already in LOCKDOWN, remain locked until policy_recover() */
    if (ctx->state == STATE_LOCKDOWN) {
        ctx->keys_in_ram_wiped = true;
        return ctx->state;
    }

    /* 4. Cooldown / backoff decay */
    if (elapsed_ms >= ctx->backoff_ms) {
        ctx->backoff_ms = 0U;
    } else {
        ctx->backoff_ms -= elapsed_ms;
    }

    /* 5. Track request rate */
    if (is_crypto_request) {
        ctx->req_count_window++;
    }

    /* 6. Track authentication */
    if (auth_attempted) {
        if (auth_success) {
            ctx->failed_auth_count = 0U;
            ctx->req_count_window = 0U;
            ctx->backoff_ms = 0U;
            if (ctx->state == STATE_ALERT) {
                ctx->state = (battery_mv <= BATTERY_LOW_MV) ? STATE_LOW_ENERGY : STATE_NORMAL;
            }
        } else {
            ctx->failed_auth_count++;
            /* Exponential backoff: 1s, 2s, 4s, 8s... to prevent cheap battery drain */
            ctx->backoff_ms = 1000U << (ctx->failed_auth_count - 1U);
            if (ctx->failed_auth_count >= MAX_FAILED_AUTH) {
                enter_lockdown(ctx, LOCK_AUTH_FLOOD);
                return ctx->state;
            }
            ctx->state = STATE_ALERT;
            return ctx->state;
        }
    }

    /* 7. Rate-limit flood detection */
    if (ctx->req_count_window > MAX_REQ_PER_WINDOW) {
        ctx->state = STATE_ALERT;
        ctx->backoff_ms = 5000U;
        return ctx->state;
    }

    /* 8. Battery-driven adaptation (never weakens crypto, only throttles/defers) */
    if (battery_mv <= BATTERY_LOW_MV) {
        if (ctx->state == STATE_NORMAL) {
            ctx->state = STATE_LOW_ENERGY;
        }
    } else {
        if (ctx->state == STATE_LOW_ENERGY) {
            ctx->state = STATE_NORMAL;
        }
    }

    return ctx->state;
}

bool policy_allow_crypto(const policy_ctx_t *ctx) {
    if (ctx->state == STATE_LOCKDOWN || ctx->keys_in_ram_wiped) {
        return false;
    }
    if (ctx->backoff_ms > 0U) {
        return false;
    }
    return true;
}

bool policy_recover(policy_ctx_t *ctx, bool authenticated_reset, uint32_t battery_mv) {
    ctx->battery_mv = battery_mv;
    if (battery_mv <= BATTERY_CRIT_MV) {
        return false;
    }
    if (ctx->lock_reason == LOCK_TAMPER && !authenticated_reset) {
        return false;
    }
    if (ctx->lock_reason == LOCK_AUTH_FLOOD && !authenticated_reset) {
        return false;
    }

    ctx->tamper_detected = false;
    ctx->failed_auth_count = 0U;
    ctx->req_count_window = 0U;
    ctx->backoff_ms = 0U;
    ctx->keys_in_ram_wiped = false;
    ctx->lock_reason = LOCK_NONE;
    ctx->state = (battery_mv <= BATTERY_LOW_MV) ? STATE_LOW_ENERGY : STATE_NORMAL;
    return true;
}
