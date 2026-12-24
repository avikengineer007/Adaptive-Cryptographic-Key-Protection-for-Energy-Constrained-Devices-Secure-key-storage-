# Evaluation Report & Metrics

> **Note:** All power, current, and battery-life figures below are **SIMULATED** from STM32U575 typical datasheet parameters (`sim/energy_model.py`). Hardware `MEASURED` figures require physical board instrumentation (e.g., Nordic PPK2).

## 1. Power & Battery Life Comparison (`SIMULATED`, CR2032 240 mAh, 12 ops/hr)

| Metric | Adaptive (STM32U5 STOP2) | Always-On Baseline | Label |
| :--- | :--- | :--- | :--- |
| **Average Current** | `0.00424 mA` (`4.24 uA`) | `4.80 mA` | `SIMULATED` |
| **Energy per Operation** | `39.6 uJ` | `39.6 uJ` | `SIMULATED` |
| **Wake Latency** | `12.0 us` | `0.0 us` | `SIMULATED` |
| **Estimated Battery Life** | `56,604.2 hours` (`2,358.5 days`) | `50.0 hours` (`2.1 days`) | `SIMULATED` |

## 2. Attack Test Results (`SIMULATED` / Host Unit Tests)

| Attack Scenario | Test Case | Result |
| :--- | :--- | :--- |
| **Firmware Downgrade** | `test_secure_boot_anti_rollback` | **PASS** — Older version (`v1 < v3`) and invalid signature rejected |
| **Brownout Mid-Key-Write** | `test_atomic_storage_power_loss` | **PASS** — Corrupted slot B ignored; previous valid key in slot A preserved |
| **Memory Dump After Use** | `test_key_hierarchy_and_zeroize` | **PASS** — `secure_zeroize()` clears KEK in RAM; unwrap fails after wipe |
| **Physical Tamper** | `test_policy_transitions` | **PASS** — Immediate `LOCKDOWN`, RAM wiped, unauthenticated reset blocked |
| **Battery-Drain DoS Flood** | `test_attack_battery_drain_dos_mitigation` | **PASS** — Throttled after 10 requests; remaining 990 blocked in `ALERT` |

## 3. Limitations
- **No Physical Hardware Attached:** Power and wake-latency numbers are `SIMULATED`, not `MEASURED` on a physical PCB.
- **Crypto Stubs in Host Build:** `key_hierarchy.c` and `secure_boot.c` use deterministic host stubs so they compile without external mbedTLS dependencies; production builds must link hardware-accelerated AES-GCM, HKDF-SHA256, and ECDSA-P256.
- **Development Keys Only:** `secure_boot.c` defaults to `using_dev_keys = true` and `debug_port_locked = false`. Never blow irreversible RDP/TrustZone fuses until production keys are verified.
