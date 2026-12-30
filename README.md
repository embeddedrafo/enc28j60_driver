# STM32 Stepper Motor Controller over Ethernet (ENC28J60 + TMC2209)

C firmware for **STM32F411CEU6** to control a **TMC2209** stepper driver over Ethernet (**ENC28J60**) using a custom ARP/ICMP/UDP stack and a Linux C console client.

## Features
- **Custom Ethernet Stack (`enc28j60.c`, `net.c`):** SPI driver for ENC28J60, ARP responder, ICMP (`ping`), and UDP listener on port `5000` with callback decoupling.
- **TMC2209 Driver (`tmc2209.c`, `motor_control.c`):** Single-wire Half-Duplex UART (`115200` baud, CRC8), shadow register handling (`IHOLD_IRUN`), `VACTUAL` speed mode, `TIM3` PWM `STEP` mode (`16 Hz – 25 kHz`), current (`IHOLD`/`IRUN`), microstepping, and chopper mode (`StealthChop`/`SpreadCycle`).
- **Linux CLI (`pc_client/main.c`):** Interactive UDP console client for Ubuntu/Linux.

## Pinout & Network
- **ENC28J60 (SPI1):** `PA5` (SCK), `PA6` (MISO), `PA7` (MOSI), `PB0` (CS)
- **TMC2209:** `PA9` (USART1 Half-Duplex TX -> `PDN_UART` via `1 kΩ`), `PB4` (TIM3_CH1 `STEP`)
- **Network:** IP `10.10.10.35` | MAC `02:00:00:12:34:56` | UDP Port `5000`

## UDP Protocol (Big-Endian, Port `5000`)

| Cmd | Action | Payload | Len |
| :--- | :--- | :--- | :--- |
| `0x01` | Enable Motor | `[0x01]` | 1 |
| `0x02` | Disable Motor | `[0x02]` | 1 |
| `0x03` | Set `TIM3` Freq (Hz) | `[0x03, freq_hi, freq_lo]` | 3 |
| `0x04` | Set Current (`IHOLD`, `IRUN`, `Delay`) | `[0x04, ih_h, ih_l, ir_h, ir_l, delay]` | 6 |
| `0x05` | Set `IHOLDDELAY` (`0–15`) | `[0x05, d_hi, d_lo]` | 3 |
| `0x06` | Set `IRUN` (mA) | `[0x06, ir_hi, ir_lo]` | 3 |
| `0x07` | Set `IHOLD` (mA) | `[0x07, ih_hi, ih_lo]` | 3 |
| `0x08` | Inverse Direction (`STEP/DIR`) | `[0x08, 0/1]` | 2 |
| `0x09` | Chopper Mode (`0` Stealth / `1` Spread) | `[0x09, 0/1]` | 2 |
| `0x0A` | Set Microsteps & Intpol | `[0x0A, mres, intpol]` | 3 |
| `0x0B` | Set `VACTUAL` (`int32_t`) | `[0x0B, v3, v2, v1, v0]` | 5 |
| `0x0C` | Init Default | `[0x0C]` | 1 |

## Build & Run

```bash
# Test connection
ping 10.10.10.35

# Build & run Linux client
gcc "console application/main.c" -o motor_cli && ./motor_cli

# Cross-compile for Windows (64-bit & 32-bit) on Linux
x86_64-w64-mingw32-gcc "console application/main.c" -o motor_cli_win64.exe -lws2_32
i686-w64-mingw32-gcc "console application/main.c" -o motor_cli_win32.exe -lws2_32
```
## Roadmap
- [x] ENC28J60 SPI driver, ARP, ICMP, UDP
- [x] TMC2209 UART driver & `0x01`–`0x0C` UDP commands
- [x] Linux UDP console client
- [ ] `TIM3` hardware step counter
- [ ] Custom 2-layer SMD PCB in KiCad
