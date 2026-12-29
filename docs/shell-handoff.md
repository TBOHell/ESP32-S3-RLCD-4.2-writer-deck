# Writer Deck v3 • enclosure handoff

> December 29 update — Josiah requested a FreeCAD draft replacing the rear acrylic with the enclosure. See the [current design](../enclosure/README.md). The notes below describe the earlier session.

Continue the design conversation first. Josiah explicitly asked to talk through the design before building anything. Wait for his go-ahead before generating geometry, modifying firmware, building a browser designer or printing. No aesthetic, stand, fastening or CAD choice is settled.

## Goal

Make a shell for the Waveshare ESP32-S3-RLCD-4.2 V2 without factory cover, including the battery. The keyboard stays separate. BYOK (Bring Your Own Keyboard) inspired this project. Aim for a writing display that can sit comfortably behind a favorite keyboard. The user prefers one persistent terminal running Codex, accessible from a laptop browser or phone. No remote terminal was set up here.

## Dimensions in mm

| Feature | Evidence |
|---|---|
| Width × height | Caliper photos read approximately 92.66 × 69.94. Manufacturer rear plate 92.50 × 70.10. Check maximum across all layers. |
| Depth | Photo appears to read 23.72 from front through installed cylindrical cell, excluding legs. Verify before sizing. |
| Front stack | Photo appears to read 4.10. V2 drawing gives 4.35 for LCD and acrylic. Confirm jaw contact points. |
| Front outline and active area | Drawing gives 92.50 × 69.10 and 84.80 × 63.60. Active area starts 1.50 from left and 2.00 from top in drawing orientation. Check orientation before placing bezel. |
| Rear plate and fasteners | V2 stack 14.10 excluding protruding cell and legs. Four M2.5 locations on 85.50 × 62.10 centers. Verify offsets and thread engagement. |

See [Waveshare documentation](https://docs.waveshare.com/ESP32-S3-RLCD-4.2) and [V2 dimension drawing](https://docs.waveshare.com/assets/images/ESP32-S3-RLCD-4.2-ProductSize-V2-7edeab2e39fce7e96486fa711ce15573.webp). Leave clearance for LCD, flex, spacers and battery. Avoid clamping the glass or cell. Photos show two black stand legs, rear plate, battery holder, three edge switches and USB-C. Preserve microSD access, cable clearance, button travel and battery service. Verify cutout locations against actual hardware. Original photos remain in the earlier chat.

## Next conversation

Start by asking whether the deck should stand on its own every time or use a removable mount for adjustable height. Discuss retaining the existing legs, folding support or a detachable stand. Compare the keyboard's rear height against the lowest line of text. Then discuss visual style, controls and how the case opens. Magnetic mounting, matte graphite, warm ivory and printed button caps are ideas only.

- [BYOK](https://byok.io/device) and [25 setups](https://byok.io/25-setups). Compare low desk stand, ring stand and elevated arm. BYOK is 164 × 79 × 15, much wider and thinner than this hardware.
- [Micro Journal Rev 5](https://www.pascalforget.com/micro-journal/) for compact proportions and color.
- [Zerowriter](https://zerowriter.ink/products/zerowriter-ink) for serviceability and [Freewrite Alpha](https://astrohaus.com/alpha/) for visual simplicity.

## Workspace

Original checkout ~/writer-deck at dabca87 on main, 16 commits ahead of local origin/main at handoff. [GitHub repo](https://github.com/TBOHell/ESP32-S3-RLCD-4.2-writer-deck). Read README.md for firmware controls. Untracked enclosure/shell.py contains preliminary assumptions and mesh helpers only. No shell, STL or browser designer exists. No push performed.
