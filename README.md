# Writer Deck v3

Prototype for Waveshare ESP32-S3-RLCD-4.2, landscape 400 × 300. Confirm your board revision before flashing. The firmware uses the Waveshare ST7305 display driver and one-bit SDMMC on CLK 38, CMD 21 and D0 39.

## First session

1. Insert a backed-up FAT32 microSD card while powered off. The firmware never formats it. Reserve the DECK directory for this application.
2. Power up. With no saved keyboard, the deck starts Bluetooth by itself after six seconds (or as soon as you tap the right button) and stays open for pairing. Put the keyboard in pairing mode, type the six-digit code shown on the screen and press Enter. No other keyboard or computer is needed. Later boots reconnect only to saved keyboards. To add another, make sure none is connected and tap the right button (Pair). That allows pairing for 90 seconds. Pairing tries nearby keyboards in discovery order, so pair in a controlled space. The keyboard must support Bluetooth LE. Bluetooth Classic is unsupported.
3. Alternatively, disconnect the computer and run on battery. While no keyboard is connected, hold the right button for a second and release for USB host mode. Use a host adapter with independently powered downstream USB and isolation against backfeeding. Do not count on the board sourcing keyboard power. Reset to change modes or restore USB programming.
4. Type on a US-layout keyboard using Shift, Caps Lock, Tab, Enter, Backspace, Delete and all four arrow keys. The editor wraps words to fit the typeface and margins without inserting line breaks. Bluetooth keyboards are read using their own report description; USB keyboards must support standard eight-byte boot reports. Page Up and Page Down move to the previous or next paragraph; with Ctrl they go to the top or bottom of the text. Hold Backspace to keep erasing, or an arrow, Page Up or Page Down to keep moving. Other keys do not repeat. Hold Shift with an arrow, Page Up or Page Down to select. Ctrl+X cuts, Ctrl+C copies and Ctrl+V pastes, also into another text or a name. Typing, pasting, Backspace or Delete replaces or removes the selection. There is no undo. What you last cut or copied is kept in /DECK/CLIPBOARD on the card, so it is still there after switching off.
5. Ctrl+S saves, on any screen. The first time you press it in a text without a name, the deck asks for one. Autosave runs after 1.2 seconds idle or 10 seconds of continued typing. Wait for the dot at the bottom left to disappear before powering off. Turn the deck off with the power button when you finish. If it is left on, it saves and goes to sleep after the idle timeout (default ten minutes), and the screen says so. Turn it off and on with the power button to write again. The power button is wired only to the board's power chip, so the firmware cannot sense it and a single press cannot wake the deck. The left button also wakes it. The voltage converter, sound chips and card stay powered in sleep, so do not store the deck that way.

## Your texts

Press F2 to see every text in /DECK, with its opening words. Up, Down, Page Up and Page Down move through the list. Enter opens a text, R renames it, Backspace deletes it, and F2 or Esc goes back to writing. The first row starts a new text. The open text is saved before the list appears, and the deck starts with the last text you opened.

A text begins as DRAFT.TXT or TEXT001.TXT, and autosave uses that name until you choose another. Give it a name at the first Ctrl+S, or later with F2 and R. Leaving the name empty keeps the automatic one. A name can have up to 60 bytes and cannot contain \\ / : * ? " < > or |. The deck adds .txt and never replaces another text.

Before deleting, the deck asks. Enter deletes the text together with its backup, and Esc keeps it. This cannot be undone. If you delete the text you have open, you get an empty new one.

Texts copied to /DECK from a computer appear too if their names end in .txt. Folders are not shown. If the card does not have the last text you opened, the deck opens DRAFT.TXT.

## Saving and interrupted writes

Each text is one file in /DECK. It is plain UTF-8 text with consistent LF or Windows CRLF newlines, and any modern editor or word processor can open it. Existing ASCII texts are already valid UTF-8 and need no conversion. The limit for each text is 65,536 bytes after CRLF normalization. Accented letters and curly punctuation take two or three bytes each. The original newline convention and any UTF-8 byte order mark are retained. Mixed line endings, control characters, other encodings (such as UTF-16 or Windows ANSI) and oversized texts cannot be opened, and the file stays untouched. If the text the deck starts with has such a problem, editing is blocked until you fix it. Resave such a file as UTF-8 on a computer.

The fonts cover Latin letters with accents. The deck draws curly quotes, dashes and ellipses itself. Any other character, such as an emoji, appears as a small box but stays intact in the file. The cursor, Backspace and Delete treat an accented letter or joined emoji as one character.

The keyboard loop takes a snapshot. One background worker writes a temporary file and reads it back before the previous version becomes the backup. For a text called Story.txt these are Story.txt.TMP and Story.txt.BAK. For DRAFT.TXT they are NEW.TMP and OLD.BAK. Renaming a text renames them too. Each snapshot carries a revision, so typing while the card is busy leaves newer changes marked Unsaved. After an error the deck retries after 5, 10 and 20 seconds, then waits for Ctrl+S. Stay powered while a draft is unsaved.

If an interrupted save left a temporary file, the deck asks about it each time that text opens until you answer. If the text the deck starts with is missing, its backup is restored when available. At the recovery prompt, Enter continues with the saved draft (blank on an interrupted first save). R loads the interrupted copy into the editor for autosave. Either answer first keeps the copy under the first available filename from REC001.TXT through REC999.TXT. An interrupted copy can be incomplete. Inspect it on a computer before choosing R if uncertain. If the copy cannot be kept, editing stays disabled. Copy the whole DECK directory before troubleshooting.

## Top buttons

Facing the screen with USB on your right, the three short lines at the top edge line up with the button centers in the [V2 drawing](https://docs.waveshare.com/ESP32-S3-RLCD-4.2).

While you write with a keyboard connected, the button names are hidden. They return in Settings and whenever no keyboard is connected.

- Left (KEY) opens Menu, goes Back or wakes the deck from sleep. Hold for 0.7 seconds while awake to toggle Shortcuts.
- Center (PWR) controls hardware power. Wait for the dot to disappear before powering off.
- Right (BOOT) is Pair while no keyboard is connected. Tap for Bluetooth or hold for a second for USB. Once a keyboard is connected it does nothing.

## Keyboard controls

The deck starts your last input mode after six seconds, or Bluetooth on a new deck. Press the right button to change it at any time while no keyboard is connected. USB serial stays connected while a computer is plugged in, so the board can be flashed at any time it is awake. USB host mode needs the same port, so it starts only with no computer attached. If one is attached, the deck uses Bluetooth instead. A serial status query during startup pauses automatic selection for that boot.

Serif and Light are the defaults. Saved preferences take priority. The writing screen shows only the text, the word count, a small F1 as a reminder of the shortcuts page, and the battery. A small dot beside the word count means the card does not hold your latest words yet. The cursor remains visible, and critical warnings and pairing prompts still appear. Esc, F1 and F2 temporarily open Settings, Shortcuts and your texts.

Press F1 from any screen or choose Settings > Shortcuts. F1 or Esc returns to the previous screen. Under Settings > Appearance, use Left or Right to switch between Dark and Light (default). The choice persists after reboot.

Typed quotes and hyphens stay exactly as typed. Hold Right Alt for the other characters:

| Right Alt with | Types |
|---|---|
| - | Em dash — (with Shift, en dash –) |
| . | Ellipsis … |
| ' | Apostrophe ’ |
| [ and ] | Double quotes “ ” (with Shift, single quotes ‘ ’) |
| A letter such as e | Acute accent, é (with Shift, É) |

Press Esc to open Settings. Up and Down select a row. Left and Right cycle options, and Enter advances or opens the selected row. Esc goes back. Preferences persist in internal flash, separate from the plain text.

- Choose New Century Schoolbook (serif) or Helvetica (sans serif), three sizes, two line spacings and two margins. A sample updates as you change the settings.
- Show or hide the live word count and choose 5, 10 or 30 minutes before sleep.
- Open Bluetooth keyboards to view up to six saved keyboards by name. This is a read-only snapshot of bonds refreshed on BLE startup and connection. Other bonded HID devices may appear.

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

Run `tests/run.sh` with a C++17 compiler supporting UndefinedBehaviorSanitizer. Set CXX to a compiler path if needed, and name suites to run only those, as in `tests/run.sh texts menu`. No hardware or SD card is touched.

The deterministic stress test exercises 100,000 rounds of editing, line wrapping, menu navigation, battery readings and HID input. The in-memory card tests inject operation failures across six file sizes up to 64 KiB and simulate reopening the draft. They also cover listing, opening, renaming and deleting texts with a failure at every step. They also check corrupted readback, isolated temporary files and all 256 possible single-byte values. The Unicode test round-trips every code point, rejects malformed UTF-8 and runs 3,000 random edits on mixed text. The mock assumes each rename is atomic. Physical power loss during a FAT sector write, hardware timing and actual Bluetooth pairing need separate tests.

## Trust and recovery

BLE input requires an authenticated and encrypted connection. Keyboards limited to unauthenticated pairing may fail. Pair only your own keyboard. USB keyboards are trusted, and anyone with physical access can read the plain text on the card, including the backups. Keep independent backups. A failed save blocks sleep and keeps the text in memory. If the card was pulled out, put the same card back and press Ctrl+S: each failed save remounts the card and tries again. If you put in a card that holds a different text under the same name, its text, backup and any interrupted copy are kept as RECnnn.TXT files before yours is saved there. If an input overflow appears, review the text for missed characters and press Esc to acknowledge.

## V2 measurements

The [original design review](docs/firmware-review.md) describes the previous revision. Run the suites with `tests/run.sh`. The iteration tests compare cached positions and word counts to full scans, check interrupted recovery after another save and exercise retry scheduling, clock wrap and low-voltage decisions.

For a repeatable hardware check, before keyboard selection with no card mounted, send ? over USB serial to pause automatic selection and then B to run the layout benchmark. On the ESP32-S3 with 8 MiB PSRAM, the median of three runs of B, each making 100 synthetic appends to 65,000 bytes was 775,621 microseconds with full scans and 14,340 microseconds with warmed checkpoints. All three position sums matched. This measures viewport lookup including append overhead. It excludes display transfer, keyboard latency and SD access. The separate native benchmark in tests/benchmark.cpp uses 1,000 lookups and fixed glyph widths.

## Hardware verification still needed

The panel redraws itself about 26 times a second, because black text looked gray at twice that rate. It signals each new pass on GPIO6. The deck waits for that signal, then sends only the changed lines in one go. A full screen takes about 6 ms, so it stays ahead of the pass and old and new text should not mix. Sending ? over USB serial prints the measured timing and the processor speed.

The processor runs at 240 MHz while you write and drops to 80 MHz after three seconds without a key. A key brings it straight back. In sleep the panel stays in its low-power mode, about one pass a second, so the message remains visible. Text looks gray there.

Check display orientation, SD round trips after reset, pairing and reconnection, powered USB enumeration, missed keys during saves, sleep current and wake. No measured battery runtime or end-to-end typing latency yet. The test board still reports an incorrect core dump image size at boot before it starts successfully.

## Unicode data

`Deck/unicode_data.h` is generated from the Unicode 17.0.0 database by `tools/unicode_tables.py`, under UNICODE-LICENSE. To check character boundaries against the official cases, compile `tests/graphemes.cpp` and feed it `GraphemeBreakTest.txt` on standard input. Before keyboard selection, sending T over USB serial runs a short text and font check on the board.

## Vendored drivers

- [Waveshare ST7305 U8g2](https://github.com/waveshareteam/ESP32-S3-RLCD-4.2/tree/f7ba4c49773d4a285491916a797783b82cb8ef6f/examples/arduino/examples/10_U8G2_Test) under WAVESHARE-LICENSE
- [Espressif USB HID host](https://github.com/espressif/esp-usb/tree/0a9b6faa043c1112df9ae6ef72c7234c3ff9f932/host/class/hid/usb_host_hid) under ESP-USB-LICENSE

## Battery gauge and runtime

For a single conventional 4.2 V full-charge Li-ion cell, GPIO4 senses one third of battery voltage. The firmware uses calibrated millivolts, rejects the highest and lowest five of 21 readings and smooths the result every five seconds. The four voltage thresholds are 3.45, 3.65, 3.82 and 4.00 V with 25 mV hysteresis. The battery outline empties in quarters, and an empty outline means low voltage. A single dot inside it means the reading is outside the expected range. The exact voltage appears only in the serial status line. USB charging can raise voltage and heavy loads can depress it. This gauge cannot measure remaining capacity or detect charging reliably.

The firmware uses the trimmed voltage before icon smoothing for a separate low-voltage policy. Three consecutive samples at or below 3.35 V request a save and show a warning. Three at or below 3.25 V request deep sleep when saved. Normal samples are five seconds apart. A startup sample at or below 3.25 V triggers two additional checks 250 ms apart before mounting the card. A reading of 3.50 V or more clears the warning and stop request. These are provisional software thresholds. They require hardware validation. [Deep sleep](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/sleep_modes.html) leaves circuitry powered. Unsaved changes block sleep even when the card fails. Connect power promptly to avoid losing RAM contents.

For planning only, assume a 2,600 mAh cell with 90% usable capacity, 65–100 mA cell current with a connected BLE keyboard, or 60–90 mA for the USB host board alone. These assumptions are informed by [Espressif's chip current tables](https://documentation.espressif.com/esp32_s3_datasheet_en.pdf#page=67). Board current has not been measured. Estimated continuous writing time is 23–36 hours for BLE or 26–39 hours with an independently powered USB keyboard. For a future shared-cell 5 V supply at 85% efficiency, add keyboard mA times 5 / (3.7 × 0.85) to board current. A 20 mA keyboard gives 19–25 hours, a 100 mA keyboard about 9–11 hours. Scale by actual cell mAh divided by 2,600. Sleep and scanning require separate measurements.

The voltage converter probably sets the sleep time. The board ties the PS/SYNC pin of its TPS63020 high, which disables power saving. The [datasheet](https://www.ti.com/lit/ds/symlink/tps63020.pdf) efficiency curves (figures 9 and 11) then suggest roughly 8 to 9 mA from the cell with almost no load, or about 10 days for the cell above. Firmware cannot change this. The two sound chips already start with their analog parts powered down, and putting the temperature sensor to sleep would save only about 0.05 mA. The power button disconnects the converter.

See the [Waveshare battery example](https://github.com/waveshareteam/ESP32-S3-RLCD-4.2/tree/main/examples/arduino/examples/03_ADC_Test) and [schematic](https://files.waveshare.com/wiki/ESP32-S3-RLCD-4.2/ESP32-S3-RLCD-4.2-schematic.pdf).
