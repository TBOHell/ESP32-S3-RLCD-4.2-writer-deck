# Writer Deck enclosure draft

## FreeCAD workflow for future revisions

Follow the Rotary Lap V5 workflow. Work in the existing FreeCAD window and check the document path and unsaved edits before changing anything. Keep one working FCStd file in place. Use a Master Dimensions spreadsheet with editable green cells in column B, expressions for dependent geometry, native Assembly joints and an integrated exploded view. Save, reopen and verify the joints and exploded view.

## Working assembly

Open [WriterDeck.FCStd](WriterDeck.FCStd) from Desktop → Writer Deck → Enclosure. Double-click **Master Dimensions**. Edit green values in column B with units, using an expression such as `=-2.35 mm` for negative offsets. Blue cells calculate mounting height, faceplate position and battery clearance. Save the working model in place.

Expand **Assembly → Exploded Views** and double-click **Exploded view - faceplate** to lift the faceplate 32 mm. The grounded rear shell and fixed joint represent the assembled position. The joint does not provide physical retention.

After reopening in FreeCAD 1.1.4, the assembly solved, both solids were valid, shared volume was zero and the exploded motion was 32 mm. A temporary width edit to 102 mm changed both parts. The saved width remains 100 mm.

The original WriterDeck-draft.FCStd and Deck.FCMacro are historical. BuildReference.FCMacro recreates the initial parametric design under a separate name for reference only. It does not capture later manual edits.

The rear shell replaces the stock rear acrylic. Insert the module from the front and drive four M2.5 screws from the rear into the existing spacers. The 100 × 77 mm assembly (30.8 mm maximum depth) includes a 2 mm faceplate. Its tabs locate it only. Retention is undecided.

The [Waveshare V2 drawing](https://docs.waveshare.com/assets/images/ESP32-S3-RLCD-4.2-ProductSize-V2-7edeab2e39fce7e96486fa711ce15573.webp) gives 85.5 × 62.1 mm screw spacing, 3.5 mm side and 4.5 mm bottom offsets. See the [original handoff](../docs/shell-handoff.md) for caliper readings and other references.

## Rounded battery hump

The main body measures 18.9 mm through the bezel. The rounded compartment extends 11.9 mm beyond the flat back. Its 7.5 mm shoulder radius blends into a 2.5 mm rear wall. The rear shell volume fell from 41.18 to 33.82 cm³ (18%). Actual print material depends on slicing.

Master Dimensions rows 31–38 control the back step, estimated holder size and position, pocket allowance, side wall, rear battery clearance and tab fit. Rows 39–42 show the resulting depths and pocket dimensions. The hidden **Fit references** group contains a 65 × Ø18.5 mm cell and a rounded 79 × 21.6 mm holder envelope. They overlap intentionally and are excluded from the two-part assembly. Their placement assumes the battery sits opposite the switches, 18.4 mm below center. Verify against the bare board.

The saved assembly was reopened and solved. Both solids passed validity checks with zero shared volume. The faceplate exploded 32 mm. Minimum modeled clearances were 1.78 mm to the cell and 0.70 mm to the estimated holder. The lower screw recess leaves about 0.91 mm of material to the pocket. Check this thin area and the actual screw heads on a test print. Check rear header clearance before committing to the shallow back.

BatteryHump.FCMacro records the one-time change from the previous flat model. Use Master Dimensions for edits to the current file.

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
| [Rear plate height](measurements/3695.jpg) | 70.06 |
| [Earlier side view height](measurements/3692.jpg) | 69.94 |
| [Front to installed cell, excluding legs](measurements/3693.jpg) | 23.72 |
| [Front stack](measurements/3683.jpg) | 4.10 |
| [Inside gap at spacer](measurements/3684.jpg) | 7.06 |

Assuming the two jaw positions share the PCB rear surface, the spacer ends sit 11.16 mm behind the display face. With the face at Z = 28 mm, the post tops move from 15.90 to 16.84 mm. The 2.50 mm floor leaves 1.78 mm nominal clearance under the cell. The 94.4 × 71.8 mm cavity gives 0.87 mm per side and 0.87 mm above and below at the measured rear plate height when centered. The rear plate will be removed. Its thickness is still unknown.

The photos do not measure the rear acrylic directly. The provisional 2 mm screw bearing thickness is independent of the post height. Check the screw length against the spacer threads before tightening.
