# Adaptive Cryptographic Key Protection for Energy-Constrained Devices

Firmware and host-simulation framework that keeps cryptographic keys secure on a battery-powered MCU (targeting **STM32U5 Cortex-M33 with TrustZone**) while adapting operational behavior to threat level and remaining energy.

## Core Rule
**Adaptation never weakens algorithms, key sizes, or access control at any battery level.** When energy is critical, the device **fails secure**: it wipes keys held in RAM and refuses cryptographic operations.

## Repository Structure
- `firmware/core/` — Portable C99 security core:
  - `policy.c` / `policy.h`: Deterministic state machine (`NORMAL`, `ALERT`, `LOW_ENERGY`, `LOCKDOWN`)
  - `key_hierarchy.c` / `key_hierarchy.h`: DRK -> KEK -> wrapped session keys + `secure_zeroize`
  - `atomic_storage.c` / `atomic_storage.h`: Power-loss-safe A/B ping-pong NV storage with CRC32
  - `secure_boot.c` / `secure_boot.h`: Image verification & monotonic anti-rollback counter (uses dev keys; warns before any irreversible lock)
- `firmware/hal/` — STM32U5 power & tamper HAL interface (`STOP2` / `STANDBY`)
- `sim/energy_model.py` — Energy, battery-life, and baseline comparison model (`SIMULATED`)
- `tests/` — C unit tests (`test_firmware_core.c`) and Python `pytest` suite (`test_attacks_and_energy.py`)
- `docs/` — [THREAT_MODEL.md](docs/THREAT_MODEL.md), [SCHEMATIC.md](docs/SCHEMATIC.md), [REPORT.md](docs/REPORT.md)

## Quick Start (Host Verification)
```powershell
gcc -Wall -Wextra -Werror -std=c99 firmware/core/policy.c firmware/core/key_hierarchy.c firmware/core/atomic_storage.c firmware/core/secure_boot.c tests/test_firmware_core.c -o tests/test_firmware_core.exe
.\tests\test_firmware_core.exe
python sim/energy_model.py
pytest tests/test_attacks_and_energy.py -v
```
