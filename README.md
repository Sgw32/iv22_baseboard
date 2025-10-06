# IV_Baseboard-22 (IV-22 VFD Baseboard)

Small STM32F030-based driver for an IV-22 VFD 3-digit display (multiplexed) and a simple UART text protocol.

## Short description

This repository contains firmware for a small baseboard that drives an IV-22 vacuum fluorescent display (3 multiplexed digits) and accepts simple commands over UART to set the displayed value and the PWM used to drive the VFD heater/current. The project uses STM32 HAL and was generated with the Cube toolchain. Key source files live in `Core/Src` and headers in `Core/Inc`.

## Protocol (UART)

Protocol: ASCII command lines terminated by `\n`. Each line must include a single-byte XOR CRC appended immediately before the newline. The CRC byte is the XOR of all payload bytes (the ASCII command bytes). The device listens on USART2 at 38400 baud (8N1).

Supported commands:

- `SETVAL:<float>` — Set the numeric value shown on the 3-digit display. Example payload: `SETVAL:12.3`.
- `SETPWM:<int>` — Set the TIM3 PWM compare pulse value used for modulation (0..65535). Example payload: `SETPWM:100`.

Frame format (raw bytes):

[payload bytes] [crc byte] `\n`

Where `crc byte` = XOR of all payload bytes.

Example: send `SETVAL:12.3`.
1. Payload bytes (ASCII): 53 45 54 56 41 4C 3A 31 32 2E 33 (hex for `SETVAL:12.3`).
2. CRC = XOR of those bytes. Compute in code or with a tiny script (see examples below).
3. Final bytes sent: payload bytes, CRC byte, `0x0A` (newline).

The firmware silently ignores frames with bad CRC or malformed payloads.

## Usage examples

Python example (send a `SETVAL:12.3` frame using pyserial):

```python
# Requires: pip install pyserial
import serial

def xor_crc(data: bytes) -> int:
    crc = 0
    for b in data:
        crc ^= b
    return crc

payload = b"SETVAL:12.3"
crc = xor_crc(payload)
frame = payload + bytes([crc]) + b"\n"

with serial.Serial('COM3', 38400, timeout=1) as s:
    s.write(frame)
```

Power-of-two quick checks and debug: you can compute the CRC on the host and append one byte before newline.

Manual example (hex bytes):
- ASCII payload: `SETVAL:1.23` -> (hex) 53 45 54 56 41 4C 3A 31 2E 32 33
- Suppose XOR CRC computes to `5A` (example, compute on host)
- Final sequence: 53 45 54 56 41 4C 3A 31 2E 32 33 5A 0A

Note: The actual CRC value depends on the payload bytes — compute programmatically.

## Build & flash (guidance)

What I know from the repository:
- The project targets the STM32F030C8T6 (startup in `Core/Startup/startup_stm32f030c8tx.s`).
- Sources live under `Core/Src` and `Core/Inc`.
- There is a `Debug/makefile` and a `Debug/iv_baseboard22.elf` produced previously.

Recommended build paths:

1) STM32CubeIDE
- Open the project in STM32CubeIDE (import as an existing STM32Cube project). Build and flash using the IDE.

2) Command-line (Makefile)
- Ensure ARM toolchain is installed (e.g. arm-none-eabi-gcc and friends) and in PATH.
- From project root (where `Debug\makefile` is located) run (PowerShell):

```powershell
cd Debug
make all
```

- If `make` is not available on Windows, use a Unix-like environment (MSYS2/MinGW) or run from WSL. Alternatively open the project in CubeIDE which does the build for you.

Flashing:
- Use ST-Link / STM32CubeProgrammer or `st-flash` to write the produced ELF/bin. Example with `st-flash` (from the project root):

```powershell
# convert ELF to binary (if needed) with arm-none-eabi-objcopy, then flash
arm-none-eabi-objcopy -O binary Debug\iv_baseboard22.elf build\iv_baseboard22.bin
# then use your flashing tool (example with st-flash)
st-flash write build\iv_baseboard22.bin 0x8000000
```

Or simply use STM32CubeIDE's Run > Debug/Run which handles flashing.

## Hardware notes

- The display is multiplexed with three anodes. Segments are driven via GPIOs on port B. The PWM for brightness/current is generated using TIM3 CH1.
- TIM1 is used as the multiplex timer and its interrupt drives `iv22_tick()` in `main.c`.
- USART2 at 38400 is used for the simple command protocol via `uart_protocol.c`.

## Files of interest

- `Core/Src/iv22_driver.c` — display driver and PWM setter.
- `Core/Src/uart_protocol.c` — protocol parser and UART receive callback.
- `Core/Src/main.c` — peripheral init, timer start and top-level glue.

## Development tips

- The UART parser currently implements a byte-at-a-time RX via `HAL_UART_Receive_IT` and overrides `HAL_UART_RxCpltCallback` in `uart_protocol.c`.
- The parser ignores frames with bad CRC silently; consider implementing an error response if desired.

## License

See the repository root for any license files. The generated HAL code contains STMicroelectronics copyright headers.
