# Writer Deck enclosure draft

Open [WriterDeck-draft.FCStd](WriterDeck-draft.FCStd) in FreeCAD. The two parts are laid out separately. Reset Faceplate Placement to identity to see the assembled fit. [Deck.FCMacro](Deck.FCMacro) regenerates the file beside the macro, replacing the draft. Save manual edits under another name first. The older shell.py contains exploratory mesh helpers.

The rear shell replaces the stock rear acrylic. Insert the module from the front and drive four M2.5 screws from the rear into the existing spacers. The 100 × 77 × 30.8 mm assembly includes a 2 mm faceplate. Its tabs locate it only. Retention is undecided.

The [Waveshare V2 drawing](https://docs.waveshare.com/assets/images/ESP32-S3-RLCD-4.2-ProductSize-V2-7edeab2e39fce7e96486fa711ce15573.webp) gives 85.5 × 62.1 mm screw spacing, 3.5 mm side and 4.5 mm bottom offsets. See the [original handoff](../docs/shell-handoff.md) for caliper readings and other references.

## Before printing

- Verify the assumed 2 mm rear plate thickness, 6.3 mm screw head recesses, 3 mm through holes and screw engagement.
- Check whether removing the acrylic leaves the battery holder supported. Confirm clearance around the cell, spacers and flex.
- Measure USB-C, card and switch positions. The three access windows are placeholders.
- Check screen orientation and offset against the 85.8 × 64.6 mm opening. Verify tab clearance and choose a faceplate fastening method.

FreeCAD checked both parts as single valid solids with zero shared volume in assembly. Hardware fit remains untested.
