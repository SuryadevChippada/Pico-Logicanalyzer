# Pico Logic Analyzer (IES edition)

A cheap 24-channel logic analyzer that can also **send** signals.
Plug the board into your computer, open the app, and you can watch and create digital signals (I²C, SPI, UART, anything that is 0 or 1).

It runs on **Windows, macOS and Linux**. You do not need to install anything else.

**Contents:** [What it can do](#what-it-can-do) · [What you need](#what-you-need) · [Step 1: Download](#step-1-download-the-app) · [Step 2: Firmware](#step-2-put-the-firmware-on-the-board) · [Step 3: Connect](#step-3-connect) · [Step 4: Capture](#step-4-look-at-a-signal-capture) · [Step 5: Send](#step-5-send-a-signal-signal-output) · [The main window](#the-main-window) · [Try it without a board](#try-it-without-a-board) · [Problems?](#problems)

---

## What it can do

| Feature | What it means for you |
|---|---|
| **24 channels** | Watch up to 24 wires at the same time. |
| **Voltage per bank** | Set the logic level (1.2 V to 3.3 V) for each group of 8 channels, so it fits 1.8 V, 2.5 V and 3.3 V circuits. |
| **Direction per bank** | Each group of 8 channels can **capture** (listen) or **drive** (send). You can listen on one group while sending on another. |
| **Signal output** | Send test patterns (all 0, all 1, alternating) or a recorded signal file (`.vcd`) into your circuit, once, several times or forever. |
| **VCD import** | Load `.vcd` files from simulators or other analyzers. Single wires and buses (for example an 8-bit data bus) both work, a bus is split into one signal per wire. |
| **Triggers** | Start recording exactly when something happens: a rising or falling edge on one channel, or a pattern on several channels. |
| **Burst mode** | Record several captures in a row with one click, and see the time between them. |
| **Protocol decoders** | Turn raw 0/1 into readable data: I²C, SPI, UART and 100+ more (needs Python, see [Problems](#cannot-load-sigrok-decoders)). |
| **Measurements** | Select a part of the signal and get frequency, period, pulse widths and timing. |
| **Regions** | Mark and name parts of a capture, for example "start of message". |
| **Edit samples** | Cut, copy, paste, insert, delete and shift samples, for example to build a test signal. |
| **Save and export** | Save captures (`.lac`) to open them later, or export them as `.csv` for Excel, Python, etc. |
| **Several boards** | Connect several boards together as one analyzer with more channels (*Multidevice*). |
| **Simulator** | Try everything on your computer without a board. |
| **Safe start** | When the board powers up, all channels listen (nothing is driven) at 3.3 V. |

---

## What you need

- The **IES logic analyzer board** (rev 10). A plain **Raspberry Pi Pico 2** also works for capturing, but has no voltage control.
- A **USB cable** (data cable, not charge-only).
- A computer with Windows 10+, macOS 10.15+ or a 64-bit Linux.
- No board? You can still try the app, see [Try it without a board](#try-it-without-a-board).

---

## Step 1: Download the app

Go to the **[Releases page](https://github.com/SuryadevChippada/Pico-Logicanalyzer/releases/latest)** and scroll down to **Assets**. You will see these files. You only need **one app file** (for your computer) and **one firmware file** (for your board):

| File on the Releases page | What it is | Who needs it |
|---|---|---|
| `LogicAnalyzer-6.1.2-win-x64-portable.zip` | The app for **Windows** | Windows users |
| `LogicAnalyzer-6.1.2-osx-arm64.app.tar.gz` | The app for **Mac with Apple chip** (M1, M2, M3, M4…) | Most Macs from 2021 on |
| `LogicAnalyzer-6.1.2-osx-x64.app.tar.gz` | The app for **Mac with Intel chip** | Older Macs |
| `LogicAnalyzer-6.1.2-x86_64.AppImage` | The app for **Linux** | Linux users |
| `LogicAnalyzer-BOARD_IES-V6_1.uf2` | Firmware for the **IES board** | Used in [Step 2](#step-2-put-the-firmware-on-the-board) |
| `LogicAnalyzer-BOARD_PICO_2-V6_1.uf2` | Firmware for a **plain Raspberry Pi Pico 2** | Used in [Step 2](#step-2-put-the-firmware-on-the-board) |
| `Source code (zip)`, `Source code (tar.gz)` | The program code | Only developers, ignore it |

The version number (`6.1.2`) may be higher, that is fine.

Not sure which Mac you have? Click the Apple menu (top left) → *About This Mac*. If it says "Apple M…", take **osx-arm64**. If it says "Intel", take **osx-x64**.

### Windows

1. Download `LogicAnalyzer-…-win-x64-portable.zip`. It lands in your *Downloads* folder.
2. Right-click the zip → **Extract All…** → **Extract**. A new folder `LogicAnalyzer-…-win-x64-portable` opens.
3. Inside it you see:
   - `LogicAnalyzer.exe` → **this is the app. Double-click it to start.**
   - `decoders` folder → the protocol decoders. Leave it next to `LogicAnalyzer.exe`, do not open or move it.
4. Windows may show "Windows protected your PC". Click **More info** → **Run anyway**. This only happens the first time.
5. Optional: right-click `LogicAnalyzer.exe` → *Show more options* → **Send to → Desktop (create shortcut)** to get an icon on your desktop. Move the whole folder, never only the `.exe`.

Nothing to install, nothing to uninstall: to remove it, delete the folder.

### Mac

1. Download the `.app.tar.gz` for your Mac. It lands in your *Downloads* folder.
2. Double-click it. Next to it appears **LogicAnalyzer.app** → **this is the app.**
3. Drag **LogicAnalyzer.app** into your **Applications** folder.
4. Open *Applications*, **right-click** LogicAnalyzer → **Open** → **Open**. (A normal double-click is blocked the first time, because the app is not from the App Store.)
   If there is no *Open* button: open *System Settings → Privacy & Security*, scroll down, click **Open Anyway**.
5. From now on, start it like any other app (Launchpad, Spotlight, or double-click in *Applications*).

To remove it, drag LogicAnalyzer from *Applications* to the Trash.

### Linux

1. Download `LogicAnalyzer-…-x86_64.AppImage`. **This one file is the app**, there is nothing to unpack or install.
2. Allow it to run: right-click → **Properties** → **Permissions** → tick **Allow executing file as program**.
   Or in a terminal: `chmod +x ~/Downloads/LogicAnalyzer-*.AppImage`
3. Double-click it. Or in a terminal: `~/Downloads/LogicAnalyzer-*.AppImage`
4. So the app may use the USB port, run this once and then log out and back in: `sudo usermod -aG dialout $USER`

To remove it, delete the file.

### What you should see

A window titled *LogicAnalyzer* with a drop-down, **Refresh** and **Open device** at the top left, and a big empty dark area. That is correct, it is waiting for a board.
If a message "Cannot load Sigrok decoders" pops up, click **OK**. Everything works except the protocol decoders, see [how to fix it](#cannot-load-sigrok-decoders).

---

## Step 2: Put the firmware on the board

The firmware is the small program that runs on the board. You only do this once (and again after an update).

1. From the same Releases page download the `.uf2` file for your board:
   - IES board → `LogicAnalyzer-BOARD_IES-V6_1.uf2`
   - Plain Pico 2 → `LogicAnalyzer-BOARD_PICO_2-V6_1.uf2`
2. **Hold down the white BOOTSEL button** on the board.
3. While holding it, **plug the USB cable** into your computer. Then let go.
4. A new drive called **RP2350** appears (like a USB stick).
5. **Drag the `.uf2` file onto that drive.**
6. The drive disappears by itself. Done, the board restarts with the new firmware.

---

## Step 3: Connect

1. Plug in the board (no button this time).
2. Open the app.
3. In the drop-down at the top left, pick the board:
   - Windows: `COM3`, `COM4`, … (the new one that appeared)
   - Mac: `/dev/cu.usbmodem…`
   - Linux: `/dev/ttyACM0`
   - Don't see it? Click **Refresh**.
4. Click **Open device**.

Next to *Current device* you should now see `LOGIC_ANALYZER_IES_V6_1`. The **Capture** button is now active.

---

## Step 4: Look at a signal (capture)

1. Connect your circuit to the pins (see [Which pin is which](#which-pin-is-which)), and connect **GND of your circuit to GND of the board**.
2. Click **Capture**. The *Capture settings* window opens.
3. **Channels:** tick the channels you want to see (the tick box at the start of a row selects 8 at once). You can type a name next to each channel, for example `SDA`.
4. **Frequency:** how fast to sample. Rule of thumb: at least 10 times faster than your signal. For I²C at 100 kHz, use 1–10 MHz.
5. **Presamples / Postsamples:** how much to record before and after the trigger. The defaults are fine to start.
6. **Trigger:** when recording starts.
   - *Edge trigger*: when the chosen channel goes from 0 to 1. Tick *Negative edge* for 1 to 0.
   - *Pattern trigger*: when several channels show a pattern, for example `101`.
7. **Voltage configuration:** type the voltage of your circuit in mV, for example `3300` for 3.3 V or `1800` for 1.8 V. `0` means "leave it as it is".
8. Click **Accept**. The app waits for the trigger, then the signals appear on screen.

Nothing appears? Your trigger never happened. Click **Abort**, check the wiring and trigger channel, and try again.

To repeat the same capture with the same settings, click **Repeat last capture**.

---

## Step 5: Send a signal (signal output)

> **Safety first.** A group set to *Drive* pushes voltage onto its pins. Never let two things drive the same wire: unplug anything that also drives those pins before you switch a group to *Drive*.

1. Menu **Device → Banks and signal output…**
2. For each group (bank) choose:
   - **Direction**: *Capture (input)* to look at signals, *Drive (output)* to send signals.
   - **Logic level**: the voltage of your circuit in mV (1200–3300).
3. Click **Apply configuration** and confirm. The status line shows what the board is doing now.
4. Under *Signal output* pick a **Pattern**:
   - *All zero*, *All one*, *Alternating bits* (good for a first test), or
   - *VCD file* → **Import VCD…** to load a recorded signal. Then choose which channel each signal goes to (0 = not used).
5. Set the **Sample rate** (how fast) and **Repetitions** (`0` = repeat forever).
6. Click **Start output**. Click **Stop output** to stop.

Only groups set to *Drive* send anything. You can capture on the other groups at the same time.

**Quick self-test:** set bank 1 to *Drive*, leave bank 2 on *Capture*, connect channels 1–8 to channels 9–16 with wires, start *Alternating bits* forever, then capture channels 9–16. You should see the pattern you are sending.

**Where do I get a `.vcd` file?** Most simulators (Verilog, VHDL, Wokwi…) and logic analyzer programs (PulseView, GTKWave…) can save one. Ready-made examples are in [`Examples/SignalImport`](Examples/SignalImport):

| File | What it does |
|---|---|
| `alternating.vcd` | 8 signals switching 0/1 every microsecond |
| `all_zero.vcd`, `all_one.vcd` | everything low / everything high |
| `i2c_address_0x43.vcd` | a real I²C message (SDA + SCL) |
| `vector_bus.vcd` | a clock plus a 4-bit counter (a bus is split into one signal per bit) |
| `invalid/…` | broken files, to see the error messages |

---

## The main window

After a capture:

| What you want | How |
|---|---|
| Zoom in / out | Hold **Shift** and turn the mouse wheel, or move the slider at the bottom. |
| Move left / right | Hold **Ctrl** and turn the mouse wheel, or drag the scroll bar at the bottom. |
| Overview | Move the mouse over the scroll bar at the bottom: a preview of the whole capture pops up. |
| Place a marker | Left-click on the sample ruler above the signals. |
| Select a range | Left-click and drag on the ruler, or click once and **Shift**-click a second point. |
| Measure | Select a range, right-click → **Measure**. You get frequency, period and pulse widths. |
| Name a part of the signal | Select a range, right-click → **Create region**. |
| Edit samples | Right-click on the ruler → *Insert*, *Cut*, *Copy*, *Paste*, *Delete* or *Shift*. |
| Decode a protocol | In the decoder list on the right, add a decoder (for example *I²C*), pick its channels in *Decoder options*. The decoded data appears under the signals. |
| Save / open a capture | **File → Save…** / **File → Open…** (`.lac` file). |
| Export for Excel or Python | **File → Export…** (`.csv` file). |
| Start over | **File → New…** |

---

## Which pin is which

| Group (bank) | Channels | Board pins (GPIO) |
|---|---|---|
| Bank 1 | 1 – 8 | GPIO 2 – 9 |
| Bank 2 | 9 – 16 | GPIO 10 – 17 |
| Bank 3 | 17 – 24 | GPIO 18 – 25 |

All 8 channels of a bank share one voltage and one direction.

---

## Try it without a board

There is a **simulator** that pretends to be a board, so you can play with every feature on any computer.
It needs the free [.NET 8 SDK](https://dotnet.microsoft.com/download/dotnet/8.0).

1. Download this repository (green **Code** button → *Download ZIP*, then unzip), open a terminal in its folder and run:

   ```bash
   dotnet run --project Software/LogicAnalyzer/DeviceSimulator
   ```

   Leave this terminal open, it is the "board".
2. Open the app. In the drop-down pick **Network**, click **Open device**, enter address `127.0.0.1`, port `4045`, click **Accept**.
3. Now follow Step 4 and Step 5 as if a real board were connected. The simulator sends test signals on every channel.

Add `-- --no-i2c` to the command to pretend the voltage chips are missing.

---

## Problems?

### It won't open

- **Mac** says it "can't be opened" or "Apple could not verify…":
  open *System Settings → Privacy & Security*, scroll down and click **Open Anyway**. Or right-click the app → **Open**.
  Still blocked? Run this once in *Terminal*: `xattr -dr com.apple.quarantine /Applications/LogicAnalyzer.app`
- **Windows** shows "Windows protected your PC": click **More info → Run anyway**.
- **Linux** does nothing on double-click: make the AppImage executable (Step 1), or run `chmod +x LogicAnalyzer-*.AppImage` in a terminal.

### The board does not show up

- Try another USB cable, many cables only charge.
- Click **Refresh**.
- **Linux:** your user needs access to serial ports. Run `sudo usermod -aG dialout $USER`, then log out and back in.
- Did Step 2 work? If the board shows up as a drive called **RP2350**, it is still waiting for firmware.

### "Cannot load Sigrok decoders"

The protocol decoders (I²C, SPI…) need **Python 3.13 or older** installed ([python.org](https://www.python.org/downloads/)). Everything else works without it, you can just click OK.
If Python is installed but the message stays (for example you only have Python 3.14), create a text file called `python.cfg` that contains only the full path to the Python library, and put it here:
- Windows: in the folder next to `LogicAnalyzer.exe`
- Mac: right-click LogicAnalyzer.app → *Show Package Contents* → `Contents` → `MacOS`

Example paths for the file content:
- Windows: `C:\Users\you\AppData\Local\Programs\Python\Python313\python313.dll`
- Mac: `/opt/homebrew/opt/python@3.13/Frameworks/Python.framework/Versions/3.13/lib/libpython3.13.dylib`
- Linux: `/usr/lib/x86_64-linux-gnu/libpython3.13.so`

### Error when I start a capture

- You tried to capture on a group that is set to **Drive (output)**. Set it back to *Capture (input)* in **Device → Banks and signal output…**, or pick channels from another group.

### The capture never finishes

- The trigger did not happen. Click **Abort**, check that the trigger channel is wired and the signal really changes, or use a different trigger channel.

### Voltage or output does not work, status says "I/O expander missing" / "DAC missing"

The voltage and direction chips do not answer. This is normal on a plain Pico 2. On the IES board check that the I²C part of the board is fitted. Capturing still works either way.

---

## For developers

| What | Where |
|---|---|
| Build the firmware and the app yourself | [docs/BUILD.md](docs/BUILD.md) |
| USB commands between app and board | [Firmware/PROTOCOL.md](Firmware/PROTOCOL.md) |
| Test cases, results, known limitations | [docs/TEST_REPORT.md](docs/TEST_REPORT.md) |
| Run all automatic tests | `dotnet run --project Software/LogicAnalyzer/DeviceSimulator -- --selftest Examples/SignalImport` |
| Firmware source | [Firmware/LogicAnalyzer_V3](Firmware/LogicAnalyzer_V3) |
| App source | [Software/LogicAnalyzer](Software/LogicAnalyzer) |

---

## Credits and license

Based on [LogicAnalyzer](https://github.com/gusmanb/logicanalyzer) by Agustín Gimenez Bernad. His original README with the full project history is kept in [docs/UPSTREAM_README.md](docs/UPSTREAM_README.md).
Extended for the IES board (voltage control, direction control, signal output, VCD import, simulator) as the TU Darmstadt project *114 OS-Logic Analyzer Erweiterung*.

Licensed under the [GNU GPL v3](LICENSE).
