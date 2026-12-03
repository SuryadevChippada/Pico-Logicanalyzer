# Serial protocol (firmware V6_1)

The host (GUI, CLI tools, device simulator) talks to the RP2350 over USB CDC (serial) or TCP (WiFi build / simulator).
This document describes the complete protocol, including the commands added by the 114 OS-Logic Analyzer Erweiterung project.

## Versioning

The first reply line of the ID command ends in `_V<major>_<minor>`.

| Version | Content |
|---|---|
| V6_0 | Upstream: ID, capture, WiFi, power, bootloader, blink (commands 0–6) |
| V6_1 | Adds bank voltage, bank direction, status and signal output (commands 7–12) |

The host enables the new features only for V6_1 or later (`AnalyzerDriverBase.SupportsBankControl`). Older firmware answers unknown commands with `ERR_UNKNOWN_MSG`, so a newer host still works with it.

## Framing

Host to device: binary frames.

```
0x55 0xAA | command (1 byte) | payload (0..n bytes) | 0xAA 0x55
```

Any `0xAA`, `0x55` or `0xF0` inside command or payload is escaped as `0xF0, byte ^ 0xF0`, for example `0xAA` becomes `0xF0 0x5A`.
The receive buffer holds 512 escaped bytes. A longer frame is dropped with `ERR_MSG_OVERFLOW`.

Device to host: ASCII lines terminated by `\n`, except for the binary capture data (command 1).
All multi-byte integers are little endian.

## Commands

### 0: Device ID

No payload. Five reply lines:

```
LOGIC_ANALYZER_<BOARD>_V6_1      BOARD = PICO, PICO_2, IES, W, WIFI, ZERO (SIMULATOR for the simulator)
FREQ:<max sample rate>
BLASTFREQ:<max blast sample rate>
BUFFER:<capture buffer bytes>
CHANNELS:<channel count>
```

### 1: Capture

The payload is the `CAPTURE_REQUEST` struct (`LogicAnalyzer_Structs.h`) with natural C alignment, 48 bytes:

| Offset | Type | Field |
|---|---|---|
| 0 | u8 | triggerType (0 edge, 1 complex, 2 fast, 3 blast) |
| 1 | u8 | trigger channel / pattern base channel |
| 2 | u8 | inverted (edge) or pattern bit count |
| 4 | u16 | trigger pattern |
| 6 | u8[24] | channel numbers to capture (0-based) |
| 30 | u8 | channel count |
| 32 | u32 | sample frequency |
| 36 | u32 | pre-trigger samples |
| 40 | u32 | post-trigger samples |
| 44 | u8 | loop count (burst mode) |
| 45 | u8 | measure burst delays |
| 46 | u8 | capture mode (0 = 8, 1 = 16, 2 = 24 channels) |

The C# `CaptureRequest` struct must stay byte-identical to this. Bank voltages are not part of the request (see command 7).

Replies:
- `CAPTURE_STARTED`, then later the binary data: u32 sample count, the samples (1, 2 or 4 bytes each depending on mode), a u8 timestamp count, and that many u32 timestamps.
- `CAPTURE_ERROR`. **New in V6_1:** this is also the reply if any requested channel belongs to a bank configured as output.

Any byte sent during a capture aborts it.

### 2, 3: WiFi settings / power status (WiFi build only)

Unchanged from upstream. Other builds reply `ERR_UNSUPPORTED`.

### 4: Bootloader. 5 / 6: Blink on / off

Unchanged from upstream: `RESTARTING_BOOTLOADER`, `BLINKON`, `BLINKOFF`.

### 7: Set bank voltages (V6_1)

| Payload | |
|---|---|
| u16 × 3 | logic level of bank 1, 2, 3 in mV. `0` keeps the current value. Valid range: 1200–3300. |

Replies:
- `VOLTAGE_SET`
- `ERR_PARAM`: wrong length or a value out of range
- `ERR_NO_DEVICE`: the DAC does not answer
- `ERR_UNSUPPORTED`: the board has no I²C breakout (Pico, Pico 2)

Banks are applied in order. The first failure stops the command, so earlier banks stay applied.

### 8: Set bank directions (V6_1)

| Payload | |
|---|---|
| u8 | bit N = 1 means bank N+1 drives its channels (output); 0 means capture (input) |

Replies:
- `DIRECTION_SET`
- `ERR_PARAM`
- `ERR_BUSY`: a capture is running
- `ERR_NO_DEVICE`: the I/O expander does not answer; an output direction is refused

Switching direction stops a running signal output. The firmware never lets the RP2350 and the level shifter drive the same line:
- **To output:** the TXV0108 DIR is set first (RP2350 to target), then the RP2350 pins become outputs, idling low.
- **To input:** the RP2350 pins are released first, then DIR is set back (target to RP2350).

### 9: Bank status (V6_1)

No payload. Reply:

```
BANKS:<outputMask>:<mv1>:<mv2>:<mv3>:<expander>:<dac>:<signalRunning>
```

`mvN` is 0 if the level was never set (no DAC). `expander`, `dac` and `signalRunning` are 0 or 1.

### 10: Signal data chunk (V6_1)

| Payload | |
|---|---|
| u16 | sample offset (0..4095) |
| u8 | sample count N (1..32) |
| u32 × N | samples; bit K drives channel K+1 |

Replies:
- `SIGNAL_DATA_OK`
- `ERR_PARAM`: wrong length, N out of range, or offset + N > 4096

Large patterns are sent as several chunks. The host driver splits them in 32-sample chunks, which stay under the receive buffer even if fully escaped.

### 11: Start signal output (V6_1)

| Payload | |
|---|---|
| u32 | sample rate in Hz |
| u16 | number of samples to play from offset 0 (1..4096) |
| u16 | repetitions, 0 = until stopped |

Replies:
- `SIGNAL_STARTED:<actual rate>`. One sample takes an integer number (≥ 3) of system clock cycles, so the actual rate is `sysclk / round(sysclk / rate)`. The maximum is sysclk / 3 (133 MHz at 400 MHz turbo).
- `ERR_PARAM`: bad length, rate 0, or rate too high
- `ERR_NO_OUTPUT`: no bank is configured as output
- `ERR_UNSUPPORTED`: the output channels are not on consecutive GPIOs (bank 3 on the plain Pico 2)
- `ERR_BUSY`: no free PIO state machine or DMA channel

Only the channels of output banks change. After the last repetition the pins keep the last sample until command 12 or a direction change.

### 12: Stop signal output (V6_1)

No payload. Reply: `SIGNAL_STOPPED`. Output pins go back to idle low.

## Firmware implementation map

| Part | File |
|---|---|
| Command handler and framing | `LogicAnalyzer_V3/LogicAnalyzer.c` (`processData`) |
| Board HAL: banks, safe power-up, voltage to DAC code | `LogicAnalyzer_V3/LogicAnalyzer_Banks.c/.h` |
| I/O expander driver | `LogicAnalyzer_V3/FXL6408.c/.h` |
| DAC driver | `LogicAnalyzer_V3/DAC43204.c/.h` |
| Signal generation (DMA to PIO `SIGNAL_OUT`, `pio2` on RP2350) | `LogicAnalyzer_V3/LogicAnalyzer_SignalGen.c/.h`, `LogicAnalyzer.pio` |
| Board selection (`BOARD_IES`) | `LogicAnalyzer_Build_Settings.cmake`, `LogicAnalyzer_Board_Settings.h` |
| Host side | `Software/LogicAnalyzer/SharedDriver/LogicAnalyzerDriver.cs` |
| Simulator (same protocol over TCP) | `Software/LogicAnalyzer/DeviceSimulator` |

## IES board rev 10 hardware mapping (from the KiCad netlist)

| Bank | Channels | GPIO | Level shifter | DIR (FXL6408 pin) | LDO | DAC output |
|---|---|---|---|---|---|---|
| 1 | 1–8 | 2–9 | U3 | GPIO5 | U1 | OUT1 |
| 2 | 9–16 | 10–17 | U5 | GPIO4 | U2 | OUT0 |
| 3 | 17–24 | 18–25 | U6 | GPIO3 | U4 | OUT2 |

- **I²C bus:** I2C1, SDA on GPIO26, SCL on GPIO27.
- **FXL6408 address:** 0x43 (ADDR pulled low). Its INT goes to GPIO28 (unused).
- **DAC43204:** the A0 pin is not connected, so the firmware probes 0x48–0x4B.
- **Unused expander pins:** LAT1–3 and EXT_GPIO0/1 are only routed to the expander; they stay inputs.
- **TXV0108:** OE is tied low. DIR high means A to B, and A is the target side, so high = capture.
- **Logic level:** with the LDO feedback network (R16 = R18 = 50 k, R17 = 71.967 k, Vfb = 1.2246 V), VREF = 3.30 V − V_DAC. The DAC uses its internal 1.21 V reference with 2× gain (full scale 2.42 V), so `code = (3300 − mV) × 256 / 2420`. Calibrate `BANK_LDO_TOP_MV` and `BANK_DAC_FS_MV` in `LogicAnalyzer_Banks.h` on the real board.
- **While the DAC is powered down** (missing or not yet initialized), VREF sits at about 2.07 V. The firmware sets all banks to 3300 mV at power-up.
