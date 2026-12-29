# Writer Deck firmware review

Reviewed [e3d2323](https://github.com/TBOHell/ESP32-S3-RLCD-4.2-writer-deck/tree/e3d2323) on December 29, 2026. This is a design proposal. The firmware and installed device are unchanged.

**Keep the existing editor and drivers. Rewrite the parts that decide when a draft is safe, when the device can sleep, and when the screen needs updating.** The first release should protect recoverable text after an interrupted save. The second should make typing predictable while the SD card is busy.

## 1. Protect the newest recoverable text

**High priority · Reproduced in the simulated card** · [storage.h, lines 4–45](https://github.com/TBOHell/ESP32-S3-RLCD-4.2-writer-deck/blob/e3d2323/Deck/storage.h#L4-L45)

I started with a saved draft containing “old text”, edited it to “new text”, then made the final rename fail after readback verification. This is the sequence the current code produced.

| Point in time | DRAFT.TXT | OLD.BAK | NEW.TMP |
|---|---|---|---|
| Final rename fails | Missing | old text | new text |
| Restart | old text | Missing | new text |
| Type ! and save | old text! | old text | Missing |

The last confirmed save survived. The writer had no opportunity to recover the newer version before the next save replaced it. The existing recovery test explicitly expects this behavior. See [recovery.cpp](https://github.com/TBOHell/ESP32-S3-RLCD-4.2-writer-deck/blob/e3d2323/tests/recovery.cpp).

**Smallest safe change.** Inspect all three files before renaming or opening any for writing. If NEW.TMP differs from the last saved draft, pause autosave and offer a recovery screen with a short preview, byte count and clear choices. Default to keeping both. A printable temporary file can still be truncated, so never assume it is complete. Preserve the unchosen version under an unused filename before enabling edits. If there is no room, leave the files untouched and explain how to copy them off the card.

Distinguish missing media, read failure, unsupported text, excessive size and recovery required. Today the main screen asks for a FAT32 card even when an existing file is the problem. I confirmed that a two-line ASCII file with Windows CRLF endings fails to load. Accept CRLF, normalize in memory and preserve the original newline style when saving. Keep the current 64 KiB limit explicit and avoid silently dropping unsupported characters.

**Release test.** Interrupt every save step, restart, make one edit, save and restart again. Verify the last confirmed draft and any distinct recovery candidate remain available until an explicit choice. Include a full card, an unreadable file, a first-ever save and a second failed recovery attempt.

## 2. Give one component responsibility for saving and sleeping

**High priority · Code review** · [Deck.ino, lines 76–116](https://github.com/TBOHell/ESP32-S3-RLCD-4.2-writer-deck/blob/e3d2323/Deck/Deck.ino#L76-L116) and [policy.h](https://github.com/TBOHell/ESP32-S3-RLCD-4.2-writer-deck/blob/e3d2323/Deck/policy.h)

A failed save keeps the draft dirty, blocks sleep and can trigger another write roughly every five seconds indefinitely. The voltage gauge only affects the display. There is also a window for new input after the final queue check while the card is unmounted and the sleep screen is drawn.

Keep one owner of the editable document. Track an edit revision and the last verified save revision. Derive “unsaved” from their difference. Replace the chained assignment to failed and dirty with a save result that records what happened and which revision it covers.

| Event | Proposed action |
|---|---|
| Ordinary sleep request | Finish accepted keystrokes, save, then stop input and check for late keys before unmounting. Cancel sleep if more input arrived. |
| Card write fails | Preserve RAM text, show the cause, back off automatic retries and keep Ctrl+S available. |
| Sustained low voltage | Warn early and checkpoint while power is still stable. Use a faster decision signal than the smoothed icon. |
| Critical voltage and failed card | Stop repeated SD writes. If an approved internal recovery copy is available, verify it before sleep. Otherwise warn that unsaved RAM will be lost. |

An internal backup is a separate product decision. It changes where private drafts live, how they are erased and what happens when the card is removed. Keep SD-only storage as the default. Deep sleep loses ordinary RAM and still draws power. Validate thresholds, recovery hysteresis and wake behavior on the actual board before enabling automatic low-voltage sleep.

## 3. Keep typing responsive

**Measure before adding concurrency** · [layout.h](https://github.com/TBOHell/ESP32-S3-RLCD-4.2-writer-deck/blob/e3d2323/Deck/layout.h), [ui.h, lines 76–139](https://github.com/TBOHell/ESP32-S3-RLCD-4.2-writer-deck/blob/e3d2323/Deck/ui.h#L76-L139), [storage.h](https://github.com/TBOHell/ESP32-S3-RLCD-4.2-writer-deck/blob/e3d2323/Deck/storage.h)

A normal redraw near the end of a long draft walks the text from the beginning to locate the visible lines, then scans it again to count words even when the count is hidden. A battery reading can cause the same work. A full 64 KiB save writes 64 KiB and reads it all back in 128 chunks before the main loop processes more keys. That is 128 KiB of file payload plus filesystem operations. This is a code-derived workload, not a measured delay.

1. Skip hidden word counts. Cache the count by document revision and update it after a typing pause. Skip redraws when no visible field changes.
2. Remember the first visible line and nearby line starts. Invalidate from the edited paragraph onward, and rebuild on typeface, size or margin changes. Keep the simple full scan as a test oracle.
3. Measure time from key receipt to completed display transfer, maximum queue depth, dropped keys and save duration on 1, 16 and 64 KiB drafts. Include slow cards and both keyboard modes. A proposed target is 95% of key updates within 50 ms with zero dropped keys during saves.
4. Only if saves cause stalls, use one storage worker with an immutable snapshot and one pending save request. Never mark newer edits saved when an older snapshot completes. Keep readback verification.

## 4. Simplify keyboard and menu behavior

**Medium priority** · [input.h](https://github.com/TBOHell/ESP32-S3-RLCD-4.2-writer-deck/blob/e3d2323/Deck/input.h), [menu.h](https://github.com/TBOHell/ESP32-S3-RLCD-4.2-writer-deck/blob/e3d2323/Deck/menu.h), [reports.h](https://github.com/TBOHell/ESP32-S3-RLCD-4.2-writer-deck/blob/e3d2323/Deck/reports.h)

Translate USB and BLE reports into named actions once. Use named screens instead of numeric page values, and generate F1 help from the same shortcut definitions that handle input. Replace the hard-coded nine-row menu arithmetic with the actual item count. Check queue and task creation before switching the screen into a connected mode.

Separate reconnecting from pairing. Prefer the last authenticated keyboard, make adding a new keyboard explicit, and slow scanning after repeated failures. Keep authenticated encryption required. Provide a physical way to retry or select another keyboard when none is connected. A persistent queue overflow flag currently masks later status messages. Make the warning acknowledgeable and record a count for diagnosis.

## What I would keep

The one-file workflow, plain text on removable storage, bounded document size, existing display driver, Arduino toolchain, physical controls, F1 help and F2 writing view all fit the project. Keep the current string buffer until measurements show insertion cost matters. Avoid a framework migration or extra background tasks in the first pass.

## Evidence and limits

All eight [host test suites](https://github.com/TBOHell/ESP32-S3-RLCD-4.2-writer-deck/blob/e3d2323/tests/run.sh) passed under UndefinedBehaviorSanitizer, including 100,000 seeded randomized rounds. I also ran the separate recovery sequence above and a CRLF import check. The mock treats renames as indivisible and flush and close as no-ops. It cannot establish physical power-loss durability. The current stress test exercises functions in isolation, so add a simulated clock and scripted events around the real save and sleep decisions.

Before relying on the device for irreplaceable work, use a spare card and disposable drafts for interrupted writes. Measure active, disconnected, scanning and sleeping current at the battery. Verify what happens when a keyboard reconnects during a save and when power returns after a low-voltage stop. This review did not measure hardware latency, battery life or actual power-loss recovery.
