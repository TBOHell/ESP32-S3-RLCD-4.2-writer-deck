# Writer Deck

Prototype for Waveshare ESP32-S3-RLCD-4.2, landscape 400 × 300. Confirm your board revision before flashing. The firmware uses the Waveshare ST7305 display driver and one-bit SDMMC on CLK 38, CMD 21 and D0 39.

## First session

1. Insert a backed-up FAT32 microSD card while powered off. The firmware never formats it. Reserve the DECK directory for this application.
2. Power up and wait for Ready. Tap BOOT to scan for a BLE HID keyboard in pairing mode. If a passkey appears, type it on the keyboard and press Enter. Scanning tries nearby HID devices in discovery order, so pair in a controlled space. Bluetooth Classic is unsupported.
3. Alternatively, disconnect the computer and run on battery. Hold BOOT for a second after startup and release for USB host mode. Use a host adapter with independently powered downstream USB and isolation against backfeeding. Do not count on the board sourcing keyboard power. Reset to change modes or restore USB programming.
4. Type using US ASCII, Shift, Caps Lock, Enter, Backspace, Delete and all four arrow keys. The editor wraps words to fit the typeface and margins without inserting line breaks. It expects standard eight-byte keyboard reports. No key repeat or arbitrary HID descriptor parsing yet.
5. Ctrl+S saves. Autosave runs after 1.2 seconds idle or 10 seconds of continued typing. Wait for Ready before powering off. Ctrl+Q or the idle timeout (default ten minutes) puts the chip into deep sleep after saving. Press the left button to wake. The display and other board components can still draw power.

The single document is /DECK/DRAFT.TXT, up to 65536 bytes of printable ASCII and LF newlines. Existing files outside that format block editing. The saved draft is read back from NEW.TMP before rotation. OLD.BAK holds the previous version. If the main file is missing on startup, the backup takes priority. An isolated NEW.TMP needs manual recovery. Copy all three files off the card before troubleshooting. FAT updates can still be interrupted by power loss.

## Top buttons

Facing the screen with USB on your right, the three arrows line up with the button centers in the [V2 drawing](https://docs.waveshare.com/ESP32-S3-RLCD-4.2).

- Left (KEY) opens Menu, goes Back or wakes the deck from sleep. Hold for 0.7 seconds while awake to toggle Shortcuts.
- Center (PWR) controls hardware power. Save before holding it to power off.
- Right (BOOT) selects Input at startup. Tap for BLE or hold for a second for USB. Once selected, press and release to save and sleep.

## Keyboard controls

The first connection uses BOOT. Later boots reuse your last mode after six seconds. Tap or hold BOOT during that window to override it. A serial status query during startup pauses automatic selection for that boot.

Serif and Light are the defaults. Saved preferences take priority. Press F2 to hide the header, footer and menus while writing. F2 again restores them. The cursor remains visible, and critical warnings and pairing prompts still appear. Esc and F1 temporarily open Settings and Help. Text-only view resets at startup.

Press F1 from any screen or choose Settings > Shortcuts. F1 or Esc returns to the previous screen. Under Settings > Appearance, use Left or Right to switch between Dark and Light (default). The choice persists after reboot.

Press Esc to open Settings. Up and Down select a row. Left and Right cycle options, and Enter advances or opens the selected row. Esc goes back. Preferences persist in internal flash, separate from the plain text.

- Choose New Century Schoolbook (serif) or Helvetica (sans serif), three sizes, two line spacings and two margins. A sample updates as you change the settings.
- Show or hide the live word count and choose 5, 10 or 30 minutes before sleep.
- Open Bluetooth keyboards to view up to six saved device addresses with advertised names when available. This is a read-only snapshot of bonds refreshed on BLE startup and connection. Other bonded HID devices may appear.

Settings remain available if the SD card fails. Editing is disabled until a usable card and draft are detected at startup.

## Build

Install Arduino CLI and run from this directory.

```sh
url=https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index --additional-urls "$url"
arduino-cli core install esp32:esp32@3.3.5 --additional-urls "$url"
arduino-cli lib install NimBLE-Arduino@2.6.1 U8g2@2.36.19
./build.sh
```

Uploading replaces installed firmware. Back up the factory image first. With the board in programming mode and the correct serial port selected, run

```sh
arduino-cli upload -b esp32:esp32:esp32s3:FlashSize=16M,PartitionScheme=huge_app,PSRAM=opi --input-dir build -p /dev/ttyACM0 Deck
```

## Simulation tests

Run `tests/run.sh` with a C++17 compiler supporting UndefinedBehaviorSanitizer. Set CXX to a compiler path if needed. No hardware or SD card is touched.

The deterministic stress test exercises 100,000 rounds of editing, line wrapping, menu navigation, battery readings and HID input. The in-memory card tests inject operation failures across six file sizes up to 64 KiB and simulate reopening the draft. They also check corrupted readback, isolated temporary files and all 256 possible single-byte values. The mock assumes each rename is atomic. Physical power loss during a FAT sector write, hardware timing and actual Bluetooth pairing need separate tests.

## Trust and recovery

BLE input requires an authenticated and encrypted connection. Keyboards limited to unauthenticated pairing may fail. Pair only your own keyboard. USB keyboards are trusted, and anyone with physical access can read the plain text on the card, including OLD.BAK. Keep independent backups. A failed save blocks sleep. If an input overflow appears, review the text for missed characters before continuing.

## Hardware verification still needed

Check display orientation, SD round trips after reset, pairing and reconnection, powered USB enumeration, missed keys during saves, sleep current and wake. No battery runtime or latency measurements yet.

## Vendored drivers

- [Waveshare ST7305 U8g2](https://github.com/waveshareteam/ESP32-S3-RLCD-4.2/tree/f7ba4c49773d4a285491916a797783b82cb8ef6f/examples/arduino/examples/10_U8G2_Test) under WAVESHARE-LICENSE
- [Espressif USB HID host](https://github.com/espressif/esp-usb/tree/0a9b6faa043c1112df9ae6ef72c7234c3ff9f932/host/class/hid/usb_host_hid) under ESP-USB-LICENSE

## Battery gauge and runtime

For a single conventional 4.2 V full-charge Li-ion cell, GPIO4 senses one third of battery voltage. The firmware uses calibrated millivolts, rejects the highest and lowest five of 21 readings and smooths the result every five seconds. The four voltage thresholds are 3.45, 3.65, 3.82 and 4.00 V with 25 mV hysteresis. An exclamation mark means low voltage. A question mark means the reading is outside the expected range. USB charging can raise voltage and heavy loads can depress it. This gauge cannot measure remaining capacity or detect charging reliably.

For planning only, assume a 3,000 mAh cell with 90% usable capacity, 65–100 mA cell current with a connected BLE keyboard, or 60–90 mA for the USB host board alone. These assumptions are informed by [Espressif's chip current tables](https://documentation.espressif.com/esp32_s3_datasheet_en.pdf#page=67). Board current has not been measured. Estimated continuous writing time is 27–42 hours for BLE or 30–45 hours with an independently powered USB keyboard. For a future shared-cell 5 V supply at 85% efficiency, add keyboard mA times 5 / (3.7 × 0.85) to board current. A 20 mA keyboard gives 22–29 hours, a 100 mA keyboard about 11–12 hours. Scale by actual cell mAh divided by 3,000. Sleep and scanning require separate measurements.

See the [Waveshare battery example](https://github.com/waveshareteam/ESP32-S3-RLCD-4.2/tree/main/examples/arduino/examples/03_ADC_Test) and [schematic](https://files.waveshare.com/wiki/ESP32-S3-RLCD-4.2/ESP32-S3-RLCD-4.2-schematic.pdf).
