# 3D-printed enclosure

A two-part box for the **V2.1** board, with a side pocket for the ELRS receiver.
Printed, assembled and confirmed to fit.

![Printed enclosure](../../docs/images/opencrsf-enclosure.webp)

Outside size: 45.7 × 66.2 × 28.6 mm.

## Files

| File | Use |
|---|---|
| `opencrsf-enclosure.3mf` | Both parts, already oriented for printing |
| `base.stl`, `lid.stl` | Separate parts; turn `lid.stl` over (180°) before slicing |
| `base.step`, `lid.step` | Editable in CAD |

## Printing

| Setting | Value |
|---|---|
| Nozzle / layer height | 0.4 mm / 0.2 mm |
| Walls / infill | 3 / 20% |
| Supports | None |
| Filament | About 28 g |

PLA softens at about 55–60 °C. Use PETG if the box gets hot or stays in a hot car. The
regulator temperature inside the closed box has not been measured, so check it often
during the first use.

## Assembly

You need two M2×6 screws for the board and four M2×8 screws for the lid. They cut their own
thread in the plastic, so tighten them gently.

1. Screw the board into the base with the USB-C port at the front opening.
2. Place the receiver in the side pocket and lay its cable in the slot. No unsoldering is
   needed. Route the antenna out through the pocket opening.
3. Lower the lid straight down; it can jam if tilted. The two feet under it must rest on bare
   board, not on a part or a wire.
4. Screw the lid on. Plug the servos and the ESC in from above; the channel numbers are on
   the lid.

The flat bottom is meant for double-sided tape. Keep the antenna away from metal, the ESC and
the motor wires.

## Limits

- Receiver with its film: at most 7 mm thick
- USB-C plug body: at most 13 × 7.5 mm
- V1 boards are not supported
