# Build and installation

## Repository layout (extension parts)

| Path | Content |
|---|---|
| `Firmware/LogicAnalyzer_V3/` | RP2040/RP2350 firmware; new: `LogicAnalyzer_Banks.*`, `FXL6408.*`, `DAC43204.*`, `LogicAnalyzer_SignalGen.*` |
| `Firmware/PROTOCOL.md` | Serial protocol including the added commands 7–12 |
| `Software/LogicAnalyzer/` | Desktop app (Avalonia, .NET 8), shared driver, CLI tools |
| `Software/LogicAnalyzer/SharedDriver/VcdFile.cs` | VCD (IEEE 1364 value change dump) import |
| `Software/LogicAnalyzer/DeviceSimulator/` | Device simulator and protocol test suite |
| `Software/LogicAnalyzer/ci/package.sh` | Release packaging (AppImage, macOS app, portable Windows exe) |
| `Examples/SignalImport/` | Example VCD files, valid and `invalid/` |
| `docs/TEST_REPORT.md` | Test cases, results, known limitations |
| `.gitlab-ci.yml` | CI: firmware, tests, packages |

## Firmware

Requirements:
- pico-sdk 2.0.0
- arm-none-eabi-gcc
- CMake ≥ 3.13 and Ninja

The VS Code Raspberry Pi Pico extension installs all of these into `~/.pico-sdk`.

```bash
cmake -S Firmware/LogicAnalyzer_V3 -B build -G Ninja -DBOARD_TYPE=BOARD_IES
```

```bash
ninja -C build
```

`BOARD_TYPE` values:

| Value | Board |
|---|---|
| `BOARD_IES` | IES board rev 10 (RP2350, 3 banks, I²C breakout) |
| `BOARD_PICO_2` | Plain Pico 2 (default) |
| `BOARD_PICO` | Plain Pico |
| `BOARD_PICO_W`, `BOARD_PICO_W_WIFI`, `BOARD_ZERO` | Other upstream boards |

Without the VS Code extension, set `PICO_SDK_PATH` and create `~/.pico-sdk/cmake/pico-vscode.cmake` containing `set(PICO_SDK_PATH $ENV{PICO_SDK_PATH})`. CI does the same.

Flashing: hold BOOTSEL while plugging in USB, then copy `build/LogicAnalyzer.uf2` to the drive that appears. A running firmware can also be put into bootloader mode from the app.

Calibration constants for the logic level are in `LogicAnalyzer_Banks.h`:
- `BANK_LDO_TOP_MV`
- `BANK_DAC_FS_MV`
- `BANK_DIR_CAPTURE_LEVEL`

## Desktop app

Requirement: .NET 8 SDK.

```bash
dotnet build Software/LogicAnalyzer/LogicAnalyzer.sln -c Release
```

```bash
dotnet run --project Software/LogicAnalyzer/LogicAnalyzer
```

New in the app: menu **Device → Banks and signal output…**. It is enabled when a device with firmware V6_1 or later is connected, and lets you:
- set the direction and logic level of each bank;
- choose a pattern (zero, one, alternating, or an imported VCD file with a channel mapping);
- set the sample rate and repetitions, then start and stop the output.

### Release packages

```bash
Software/LogicAnalyzer/ci/package.sh linux-x64 6.1.0 artifacts
```

| RID | Output |
|---|---|
| `win-x64` | `LogicAnalyzer-<ver>-win-x64-portable.zip`: a single `LogicAnalyzer.exe`, no installer needed |
| `linux-x64` | `LogicAnalyzer-<ver>-x86_64.AppImage`; needs `appimagetool` on PATH |
| `osx-x64`, `osx-arm64` | `LogicAnalyzer-<ver>-<rid>.app.tar.gz`; unsigned, so open it the first time with right-click → Open |

All packages are self-contained (no .NET install needed on the target) and between 50 and 60 MB.

Installation:
- **Windows:** unzip and run `LogicAnalyzer.exe`.
- **Linux:** `chmod +x` the AppImage and run it. The user needs access to `/dev/ttyACM*`, usually through the `dialout` group.
- **macOS:** extract the archive and move `LogicAnalyzer.app` to Applications.

## Device simulator

Runs the full protocol over TCP, so the app can be tested without hardware:

```bash
dotnet run --project Software/LogicAnalyzer/DeviceSimulator -- --port 4045
```

In the app, choose port **Network** and connect to `127.0.0.1`, port `4045`. Add `--no-i2c` to simulate a board without the I²C breakout.

Protocol and import test suite (exit code 0 = all passed):

```bash
dotnet run --project Software/LogicAnalyzer/DeviceSimulator -- --selftest Examples/SignalImport
```

## CI

`.gitlab-ci.yml` runs on every push:

| Stage | Jobs | Artifacts |
|---|---|---|
| build | `firmware:pico2`, `firmware:ies` | `LogicAnalyzer-<board>-V6_1.uf2` |
| test | `software:test` (build + selftest) | `selftest.txt` |
| package | `package:windows`, `package:linux`, `package:macos-x64`, `package:macos-arm64` | the packages above |

The jobs use the public `ubuntu:24.04` and `mcr.microsoft.com/dotnet/sdk:8.0` images on a Linux Docker runner.
The macOS bundles are cross-published from Linux and are not signed.

## GitHub releases

`.github/workflows/release.yml` builds the firmware and all packages, runs the self-test and publishes a GitHub release when a `v*` tag is pushed.
The release description is taken from `docs/release-notes/<tag>.md`; without that file the release step stops with an error.

1. Copy the previous file in `docs/release-notes/`, rename it to the new tag (for example `v6.1.4.md`), update "What's new" and the version in the file names.
2. Commit and push it.
3. Tag and push: `git tag v6.1.4 && git push github v6.1.4`
