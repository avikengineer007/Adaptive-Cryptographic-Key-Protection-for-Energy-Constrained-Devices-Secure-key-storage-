# Hardware Schematic & Block Diagram

## Target Platform: STM32U575 (Cortex-M33 TrustZone)

```
+-------------------------------------------------------------------+
|                        CR2032 (3.0V-3.3V)                         |
+---------------------------------+---------------------------------+
                                  |
                          [Voltage Divider / PVD]
                                  |
+---------------------------------v---------------------------------+
|                     STM32U575 (TrustZone MCU)                     |
|                                                                   |
|  +-----------------------------+  +----------------------------+  |
|  |       SECURE WORLD          |  |     NON-SECURE WORLD       |  |
|  | - DRK / KEK / Session Keys  |  | - Host Comms (LPUART/SPI)  |  |
|  | - Policy State Machine      |  | - Application Scheduler    |  |
|  | - Atomic A/B NV Storage     |  |                            |  |
|  | - Secure Boot + Rollback    |  +----------------------------+  |
|  +-----------------------------+                                  |
|                                                                   |
|  PA0 (EXTI0) <--- [Tamper Switch / Enclosure Mesh]                |
|  SWD/JTAG    <--- [Locked in Production; Dev-Only Header]         |
+-------------------------------------------------------------------+
```
