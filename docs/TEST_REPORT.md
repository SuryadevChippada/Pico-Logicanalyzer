# Test report: OS-Logic Analyzer extension (firmware V6_1, software 6.1.0)

Date: 2026-12-03

## Test environment

| Item | Value |
|---|---|
| Firmware build | pico-sdk 2.0.0, arm-none-eabi-gcc, targets `BOARD_PICO_2` and `BOARD_IES` |
| Software build | .NET 8 SDK, `LogicAnalyzer.sln` in Release |
| Device under test | `DeviceSimulator`: same protocol and state rules as the firmware, accessed over TCP through the real `LogicAnalyzerDriver` |
| Run command | `dotnet run --project Software/LogicAnalyzer/DeviceSimulator -c Release -- --selftest Examples/SignalImport` |
| CI | `.gitlab-ci.yml` job `software:test` runs the same command; the output is stored as the `selftest.txt` artifact |

The new IES board (rev 10) was not available, so all tests run against the simulator. Hardware tests are listed separately below and still have to be run on the board.

## Results summary

| Area | Cases | Passed | Failed |
|---|---|---|---|
| Protocol: ID, bank voltage, direction, status | TC-01 … TC-07, TC-10, TC-20 | 9 | 0 |
| Signal output | TC-08, TC-09, TC-11, TC-12, TC-15 … TC-19 | 9 | 0 |
| Capture and output interaction | TC-13, TC-14, TC-21 | 3 | 0 |
| Missing I²C devices | TC-22 … TC-25 | 4 | 0 |
| VCD import | TC-30 … TC-35 (TC-34 once per invalid file) | 11 | 0 |
| **Total** | | **36** | **0** |

Build checks (passed):
- Firmware builds without errors for `BOARD_PICO_2` (88 KB UF2) and `BOARD_IES` (95 KB UF2).
- Regression builds for older hardware also pass: `BOARD_PICO` and `BOARD_ZERO` (RP2040, 95 KB UF2 each).
- `BOARD_PICO_W` and `BOARD_PICO_W_WIFI` do not build, but the unchanged original code fails in the same way (see limitation 11).
- The CI firmware recipe was reproduced locally with a clean home directory.
- The solution builds with 0 errors.
- Packages: `osx-arm64` is 51 MB (app starts), `win-x64` is 49 MB; both are under the 200 MB limit.

## Test cases

| ID | Test case | Expected | Result |
|---|---|---|---|
| TC-01 | ID handshake | Version `V6_1`, 24 channels | Pass |
| TC-02 | Feature detection | `SupportsBankControl` true for V6_1 | Pass |
| TC-03 | Safe power-up state | All banks capture, 3300 mV, expander and DAC present, no output | Pass |
| TC-04 | Set bank voltages 1800 / 2500 / keep | `VOLTAGE_SET` | Pass |
| TC-05 | Value 0 keeps the current level | Status shows 1800 / 2500 / 3300 | Pass |
| TC-06 | 1000 mV (below range) | `ERR_PARAM` | Pass |
| TC-07 | 5000 mV (above range) | `ERR_PARAM` | Pass |
| TC-08 | Upload 100-sample pattern (4 chunks) | `SIGNAL_DATA_OK` for every chunk | Pass |
| TC-09 | Start with no output bank | `ERR_NO_OUTPUT` | Pass |
| TC-10 | Bank 1 to output | `DIRECTION_SET` | Pass |
| TC-11 | Endless output at 1 MHz | `SIGNAL_STARTED:1000000` | Pass |
| TC-12 | Status while running | `signalRunning = 1` | Pass |
| TC-13 | Capture channels 1–2 while bank 1 is output | `CAPTURE_ERROR` | Pass |
| TC-14 | Capture channels 9, 10, 17 while generating | Capture succeeds, data matches the simulator pattern | Pass |
| TC-15 | Stop output | `SIGNAL_STOPPED`, status not running | Pass |
| TC-16 | Two repetitions | Output stops by itself | Pass |
| TC-17 | Sample rate 200 MHz (above sysclk / 3) | `ERR_PARAM` | Pass |
| TC-18 | Pattern with 4097 samples | Rejected (`ERR_PARAM`) | Pass |
| TC-19 | All-zero and all-one patterns | Upload accepted | Pass |
| TC-20 | All banks back to capture | `DIRECTION_SET`, mask 0 | Pass |
| TC-21 | Capture all 24 channels after output | Capture succeeds | Pass |
| TC-22 | No I²C devices: set voltage | `ERR_NO_DEVICE`, no hang | Pass |
| TC-23 | No I²C devices: set output | `ERR_NO_DEVICE` | Pass |
| TC-24 | No I²C devices: status | expander = 0, dac = 0, mask 0 | Pass |
| TC-25 | No I²C devices: capture | Capture works as before | Pass |
| TC-30 | `alternating.vcd` | 8 signals, 1 MHz, samples alternate 0xAA / 0x55 | Pass |
| TC-31 | `all_zero.vcd`, `all_one.vcd` | All samples 0x00 / 0xFF | Pass |
| TC-32 | `i2c_address_0x43.vcd`, SCL mapped to channel 17, SDA unused | Only bit 16 set | Pass |
| TC-33 | VCD resampled beyond 4096 samples | Rejected with a message | Pass |
| TC-34 | `invalid/*.vcd` (6 files: bad timescale, missing `$enddefinitions`, real value, time going backwards, undeclared id, value wider than its variable) | Each rejected with a message | Pass |
| TC-35 | `vector_bus.vcd`: clock plus a 4 bit counter (`reg [3:0]`) | Bus split into `count[0]`…`count[3]`, every sample matches the counter | Pass |

## Hardware tests (pending, run on the IES board rev 10)

| ID | Test | Method |
|---|---|---|
| HW-01 | Board starts without the I²C breakout fitted | USB enumerates, capture works, status reports expander = 0, dac = 0 |
| HW-02 | Power-up level | Measure VREF of each bank after reset; expect 3.30 V |
| HW-08 | DIR before firmware start | Measure the three DIR lines while the RP2350 is held in reset or in BOOTSEL mode. The FXL6408 pins are high-Z until the firmware configures them, so DIR must not float into the output direction |
| HW-03 | Voltage accuracy | Set 1200 / 1800 / 2500 / 3300 mV per bank, measure VREF, then adjust `BANK_LDO_TOP_MV` / `BANK_DAC_FS_MV` |
| HW-04 | Direction polarity | Bank set to capture: an external signal is captured. Bank set to output: the pin follows the pattern. If inverted, flip `BANK_DIR_CAPTURE_LEVEL` |
| HW-05 | Output frequency | 1 kHz, 1 MHz and 25 MHz square waves, measured with a scope |
| HW-06 | Loopback | Bank 1 output wired to bank 2 input; capture the pattern and compare |
| HW-07 | GUI walkthrough | "Device → Banks and signal output…" on Windows, Linux AppImage and macOS app |

## Known limitations

1. **Inter-loop gap.** Repetitions are restarted from the DMA interrupt, which adds a short gap of a few hundred ns between loops. Continuous output inside one loop has no gap.
2. **Uncalibrated voltage.** The voltage conversion uses nominal values from the schematic. The client does the final calibration (HW-03).
3. **Direction polarity.** The polarity comes from the TXV0108 datasheet and the netlist and is not confirmed on the board (HW-04).
4. **Unused expander pins.** LAT1–3 and EXT_GPIO0/1 are not used by the firmware.
5. **DAC address.** The DAC43204 A0 pin is floating on rev 10. The firmware probes all four possible addresses; a resistor on A0 is recommended for the next revision.
6. **Plain Pico 2 limits.** Bank 3 cannot output there, because its channels are not on consecutive GPIOs (`ERR_UNSUPPORTED`). The IES board does not have this limit.
7. **RP2040 resources.** On RP2040 builds the signal generator shares `pio1` with capture.
8. **Pattern length.** The signal buffer holds 4096 samples, limited by RAM next to the capture buffer.
9. **Fixed voltage only.** "Arbitrary voltage per channel" in the capture dialog is disabled; the hardware only supports one level per bank.
10. **Unsigned packages.** CI packages are not code-signed. macOS needs right-click → Open the first time, and Windows SmartScreen may warn.
11. **Pico W builds.** The original code does not build for `BOARD_PICO_W` / `BOARD_PICO_W_WIFI`: turbo mode is enabled by default, and with it disabled `LogicAnalyzer_W2812.c` uses the undefined `LED_IO`. This is unchanged from the original repository and outside this project's scope.
12. **Python version for protocol decoders.** The embedded Python bridge (pythonnet 3.0.5) supports Python up to 3.13. With only Python 3.14 installed, set the path to a 3.13 library in `python.cfg` next to the application.
13. **DIR before firmware start.** Until the firmware configures the FXL6408, its outputs are high-Z, so the TXV0108 DIR lines depend on the board's resistors (HW-08).
