# IV_Baseboard-22 (IV-22 VFD Baseboard)

Small STM32F030-based driver for an IV-22 VFD 3-digit display (multiplexed) and a simple UART text protocol.

## Short description

This repository contains firmware for a small baseboard that drives an IV-22 vacuum fluorescent display (3 multiplexed digits) and accepts simple commands over UART to set the displayed value and the PWM used to drive the VFD heater/current. The project uses STM32 HAL and was generated with the Cube toolchain. Key source files live in `Core/Src` and headers in `Core/Inc`.

## Protocol (UART)

Protocol: ASCII command lines terminated by `\n`. Each line includes a XOR CRC encoded as two ASCII hex digits following a `*` just before the newline. The CRC is the XOR of all payload bytes (ASCII of the command text before the `*`). The device listens on USART2 at 38400 8N1 unless you change it in code.

Supported commands:

- `SETVAL:<float>` — Set the numeric value shown on the 3-digit display. Example payload: `SETVAL:12.3`.
- `SETVNZ:<float>` — Set value but suppress drawing of leading zeros.
- `SETPWM:<int>` — Set the TIM3 PWM compare pulse value (0..65535).

Frame format (text):

`<payload>*<crc-2-hex>\n`

Where `<crc-2-hex>` are two uppercase/lowercase hex digits for the single-byte XOR of the payload bytes.

Example: send `SETVAL:12.3`.
1. Payload string: `SETVAL:12.3`
2. CRC = XOR of bytes of the payload; suppose it yields `5A`.
3. Final line: `SETVAL:12.3*5A\n`

The firmware silently ignores frames with bad CRC or malformed payloads.

## Usage examples

Python example (send `SETVAL:12.3*CRC\n` using pyserial):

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
frame = payload + f"*{crc:02X}\n".encode()

with serial.Serial('COM3', 38400, timeout=1) as s:
    s.write(frame)
```

Power-of-two quick checks and debug: you can compute the CRC on the host and append one byte before newline.

Manual example (text+hex):
- ASCII payload: `SETVAL:1.23` -> (hex) 53 45 54 56 41 4C 3A 31 2E 32 33
- Suppose XOR CRC computes to `5A` (example)
- Final line (text): `SETVAL:1.23*5A\n`

## Host Utility (PyQt5)

A simple cross-platform GUI tool is provided to exercise the UART protocol and demo features:

- Path: `host/iv22_pyqt.py`
- Requires Python 3.8+ with `PyQt5` and `pyserial` installed.

Install dependencies and run:

```powershell
pip install PyQt5 pyserial
python host/iv22_pyqt.py
```

Features:
- Enumerate and select serial/COM port, connect/disconnect
- Send `SETVAL` or `SETVNZ` with adjustable value
- Send `SETPWM` value
- Automated test that counts 0→999→0 using a timer (interval adjustable)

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
