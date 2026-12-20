# RunLate LED sign frame - print and assembly notes

Parametric source: `runlate_sign_case.scad` (OpenSCAD 2021+; open Window > Customizer).
STLs in `stl/` are already print-oriented (wall face down) for the default settings.

**Before printing, measure a real panel and update the UNVERIFIED settings**
(`panel_t`, `post_x`, `post_y`, `post_thread_depth`, `ctrl_xy`), then re-export.
Any clash or bed-fit problem prints a `WARNING` in the OpenSCAD console.

## Print list (PLA, 4 walls, 30 % infill recommended)

| File | Qty | Notes |
|---|---|---|
| rail_outer_x8.stl | 8 | |
| rail_inner_x8.stl | 8 | |
| stile_outer_keyhole_x2.stl | 2 | 224 mm long: lay diagonally on the bed |
| stile_middle_x1.stl | 1 | 224 mm long: lay diagonally |
| frame_TL / T1 / T2 / TR / BR / B2 / B1 / BL | 1 each | front face prints last (top) |
| splice_plate_x8.stl | 8 | countersinks face up |

Print one `frame_BL` and one `rail_outer` first to check fit and tolerances.

## Hardware

- M3 heat-set inserts (4.2 mm hole): 48
  - rails: 24 for the stile screws, plus 8 axial in the outer rail ends
  - frame ledges: 16 (2 per joint, 8 joints)
- M3 x 8-10 socket cap: rails into panel posts (16), stiles into rails (24)
- M3 x 6 countersunk: splice plates (16)
- M3 x 16-18 countersunk: side frame into rail ends (8)
- 2 screws + plasterboard anchors rated for 5 kg+, head under 9 mm diameter

## Assembly

1. Fit inserts: rail backs, rail outer ends, and the frame ledge backs.
2. Join the 8 frame pieces into a ring, face down on a flat table: each ledge tongue
   overlaps the next piece's wall; screw a splice plate across every joint from the back.
3. Lay the 4 panels face down, butted tight, IN headers per your chain order.
   The controller panel goes bottom-right as seen from the front (bottom-left while you work from the back).
   Frame piece names (TL, TR, ...) are as seen from the back.
4. Screw the rails onto the panel posts, then the stiles across the rails.
   The stiles splice the rail segments and tie the two panel rows together.
5. Plug in the controller, ribbons and power; run both cables to the bottom notch and
   tie them to the two anchors beside it.
6. Lower the frame ring over the grid (front faces flush on the table) and screw the
   8 side screws into the rail ends.
7. Wall: two screws level, 320 mm apart (default stile spacing), protruding about 4 mm.
   Hang by the keyholes and drop the sign 12 mm. Lift it off to reach the USB-C port.
