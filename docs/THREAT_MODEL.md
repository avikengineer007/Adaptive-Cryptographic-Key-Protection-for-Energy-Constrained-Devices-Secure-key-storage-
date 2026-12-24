# Threat Model

## In-Scope Threats & Mitigations
| Threat | Attack Vector | Mitigation |
| :--- | :--- | :--- |
| **Firmware Extraction** | Flash readout via programmer or bus | Internal flash readout protection (RDP), TrustZone isolation |
| **Debug-Port Access** | SWD/JTAG connection in the field | Debug port locked in production; dev keys + unlocked debug used only during development |
| **Memory Dumping** | RAM readout via debug/DMA/cold-boot | Keys unwrapped into Secure RAM only during operation; immediate `secure_zeroize()` |
| **Physical Tampering** | Enclosure opening, pin probing | Tamper EXTI interrupt -> immediate `LOCKDOWN` + RAM key wipe |
| **Brownout / Power-Glitch** | Voltage dip mid-write or fault injection | Hardware BOR/PVD + atomic A/B ping-pong NV storage with CRC32 |
| **Firmware Downgrade** | Flashing older signed image | Secure boot signature check + monotonic anti-rollback counter |
| **Battery Drain (DoS)** | Flooding with invalid/repeated requests | `ALERT` state exponential backoff + rate limiting + deep sleep |

## Out of Scope
- Invasive chip decapping, microprobing internal silicon buses, or laser fault injection.
- Advanced side-channel analysis (DPA/CPA, EM emanation) beyond constant-time primitives.
- Silicon supply-chain compromise.
