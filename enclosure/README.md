# Writer Deck enclosure draft

## FreeCAD workflow for future revisions

Follow the Rotary Lap V5 workflow. Work in the existing FreeCAD window and check the document path and unsaved edits before changing anything. Keep one working FCStd file in place. Use a Master Dimensions spreadsheet with editable green cells in column B, expressions for dependent geometry, native Assembly joints and an integrated exploded view. Save, reopen and verify the joints and exploded view.

## Current macro draft

The draft still contains two static solids. It has not yet been converted to the V5 workflow. Avoid running the generator over an edited file.

Open [WriterDeck-draft.FCStd](WriterDeck-draft.FCStd) in FreeCAD. The two parts are laid out separately. Reset Faceplate Placement to identity to see the assembled fit. [Deck.FCMacro](Deck.FCMacro) regenerates the file beside the macro, replacing the draft. Save manual edits under another name first. The older shell.py contains exploratory mesh helpers.

The rear shell replaces the stock rear acrylic. Insert the module from the front and drive four M2.5 screws from the rear into the existing spacers. The 100 × 77 × 30.8 mm assembly includes a 2 mm faceplate. Its tabs locate it only. Retention is undecided.

The [Waveshare V2 drawing](https://docs.waveshare.com/assets/images/ESP32-S3-RLCD-4.2-ProductSize-V2-7edeab2e39fce7e96486fa711ce15573.webp) gives 85.5 × 62.1 mm screw spacing, 3.5 mm side and 4.5 mm bottom offsets. See the [original handoff](../docs/shell-handoff.md) for caliper readings and other references.

## Before printing

- Verify the assumed 2 mm rear plate thickness, 6.3 mm screw head recesses, 3 mm through holes and screw engagement.
- Check whether removing the acrylic leaves the battery holder supported. Confirm clearance around the cell, spacers and flex.
- Measure USB-C, card and switch positions. The three access windows are placeholders.
- Check screen orientation and offset against the 85.8 × 64.6 mm opening. Verify tab clearance and choose a faceplate fastening method.

FreeCAD checked both parts as single valid solids with zero shared volume in assembly. Hardware fit remains untested.

## Caliper photos, December 29

| Measurement | Reading (mm) |
|---|---:|
| [Width](measurements/3691.jpg) | 92.66 |
| [Height](measurements/3692.jpg) | 69.94 |
| [Front to installed cell, excluding legs](measurements/3693.jpg) | 23.72 |
| [Front stack](measurements/3683.jpg) | 4.10 |
| [Inside gap at spacer](measurements/3684.jpg) | 7.06 |

Assuming the two jaw positions share the PCB rear surface, the spacer ends sit 11.16 mm behind the display face. With the face at Z = 28 mm, the post tops move from 15.90 to 16.84 mm. The 2.50 mm floor leaves 1.78 mm nominal clearance under the cell. The 94.4 × 71.8 mm cavity gives 0.87 mm per side and 0.93 mm above and below when centered.

The photos do not measure the rear acrylic directly. The provisional 2 mm screw bearing thickness is independent of the post height. Check the screw length against the spacer threads before tightening.
