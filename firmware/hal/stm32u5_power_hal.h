#ifndef STM32U5_POWER_HAL_H
#define STM32U5_POWER_HAL_H

#include <stdint.h>
#include <stdbool.h>

/*
 * Hardware Abstraction Layer for STM32U5 (Cortex-M33 TrustZone)
 * - Deep sleep: STOP2 mode (~4.2 uA) or STANDBY (~0.3 uA in LOCKDOWN)
 * - Wake sources: RTC alarm, Tamper EXTI GPIO, Host LPUART/SPI interrupt
 * - Voltage monitor: PVD/BOR for brownout protection
 */

void hal_enter_deep_sleep_stop2(void);
void hal_enter_standby_lockdown(void);
uint32_t hal_read_battery_mv(void);
bool hal_tamper_pin_active(void);

#endif /* STM32U5_POWER_HAL_H */
