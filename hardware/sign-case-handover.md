# RunLate LED sign: case design handover

Brief for designing a 3D-printable wall frame for an LED dot-matrix departure board
(Footscray station, Melbourne). The electronics are chosen but **not yet ordered**, so every
dimension marked _unverified_ must stay an adjustable setting until it is measured on the real
parts.

## Decisions (from the owner)

| Topic        | Decision                                                                                                      |
| ------------ | ------------------------------------------------------------------------------------------------------------- |
| Layout       | **2 × 2 grid** of P4 panels: 512 × 256 mm display, 128 × 64 pixels                                            |
| Panel size   | **P4** (256 × 128 mm per panel)                                                                               |
| Mounting     | **Hung on a wall**, plasterboard                                                                              |
| Build method | **3D printed** on a **180 × 180 mm bed** (Bambu A1 mini / Prusa Mini class), so the frame is split into parts |
| Filament     | **PLA**                                                                                                       |
| Front face   | **Open** (bare LEDs, no acrylic diffuser)                                                                     |
| Frame style  | **Thin, about 5 mm** border                                                                                   |
| Cable exit   | **Bottom edge**                                                                                               |

## What the sign is

- Four 64×32 RGB LED matrix panels in a 2 × 2 grid acting as one display, showing amber text
  on black, styled after Melbourne's platform departure screens.
- An ESP32-S3 controller board plugs directly into the back of the first panel and fetches
  departures over Wi-Fi. No other electronics inside the case.
- Power: two cables leave the bottom edge.
  - 5 V barrel cable from an external wall plugpack, for the panels.
  - USB-C cable from a phone charger, for the controller.
- Indoor use only.

## Bill of materials

| #   | Qty   | Part                                                                    | Source / listing                                                                                                                        | Key dimensions                                                                                                                          |
| --- | ----- | ----------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------- |
| 1   | 4     | P4 indoor RGB LED panel, 64×32 px, 4 mm pitch, HUB75, 1/16 scan         | AliExpress, "2 PCS P4 Indoor RGB LED Matrix 64x32 … 256MMx128MM HUB75" (2 packs of 2): https://www.aliexpress.com/item/32856339742.html | 256 × 128 mm face (from listing title). Thickness, mounting holes, connector positions and weight _unverified_                          |
| 2   | 1     | Adafruit Matrix Portal S3 (part 5778) or a clone with the same layout   | AliExpress, search `matrix portal s3`, e.g. https://www.aliexpress.com/item/1005010770718716.html                                       | 63.6 × 44.3 × 20.0 mm, 18.6 g (Adafruit spec). Plugs into the panel's HUB75 IN header and sticks out from the panel back by about 20 mm |
| 3   | 1     | 5 V DC plugpack, 4 A (or 8–10 A), 5.5 × 2.1 mm barrel plug, AU plug     | Not final, e.g. AliExpress 5V 4A https://www.aliexpress.com/item/1005008468648484.html                                                  | Stays outside the case; only its cable enters                                                                                           |
| 4   | 1     | Female DC barrel jack (5.5 × 2.1 mm) to 2-pin screw terminal adapter    | e.g. DFRobot FIT0151, or AliExpress pack                                                                                                | Small inline block, dimensions _unverified_ (typically about 35 × 15 × 15 mm). Sits inside the case near the bottom edge                |
| 5   | 0–2   | Lever connectors (Wago 221-415) to join several panel power leads       | Bunnings                                                                                                                                | Only needed if each panel has its own power lead. About 20 × 19 × 9 mm each (_unverified_)                                              |
| 6   | 1     | USB-C phone charger and cable for the controller                        | Already owned                                                                                                                           | Cable exits the bottom edge                                                                                                             |
| 7   | 4 + 3 | Panel power leads (red/black, 5 V) and three HUB75 16-pin ribbon cables | Normally included with the panels                                                                                                       | Ribbon cable length _unverified_ (often 20–30 cm)                                                                                       |

## Panel facts the design depends on

- Panels have **no bezel**: the outermost LEDs sit about 2 mm from the panel edge (half of the
  4 mm pitch). Any front lip wider than about 1 mm will cover the edge pixels. With the open
  front, the frame should **wrap the panel sides** rather than overlap the face.
- The panels must butt together with no gap. With no diffuser, any gap between panels
  shows as a dark line across the display.
- The back of each panel typically has:
  - two 2×8 HUB75 headers (IN and OUT, with an arrow showing data direction),
  - one 4-pin power socket (VH-type),
  - threaded M3 mounting posts or magnet holes.
    All positions and the post depth are _unverified_: make them adjustable settings.
- Data chains IN → OUT from panel to panel with ribbon cables. Leave cable clearance behind
  every panel.
- The controller (item 2) mounts on the **IN** header of the first panel in the chain. Put
  that panel in the **bottom row**, so the USB-C cable runs a short distance to the
  bottom-edge exit. The firmware can handle any chain order.

## Design requirements

1. **Structure:** a rear frame or rails, screwed into the panels' M3 posts, hold the 4 panels
   rigidly together in a 2 × 2 grid with no gaps. This is the part that carries the weight.
   A thin side frame wraps the outer edges.
2. **Frame:** about 5 mm border visible from the front, wrapping the outer edge of the
   grid only. No front lip over the LEDs (see panel facts). Outer size is roughly
   522 × 266 mm, plus fit tolerance.
3. **Depth:** panel thickness plus about 25 mm behind for the controller (20 mm), ribbon cables,
   power leads, the DC adapter and the lever connectors. Confirm once the parts are measured.
4. **Printing:**
   - Every part must fit a **180 × 180 mm** bed. Long straight parts can be laid diagonally
     (up to about 240 mm).
   - Joints between parts should be strong and line up exactly, e.g. dovetails or lap joints
     with M3 screws and heat-set inserts.
   - Design for PLA: no overhangs that need support where possible, and walls of at least 2 mm.
5. **Wall mounting:** two keyhole slots on the back, level with each other, for screws into
   plasterboard anchors. The keyholes go on the structural rear frame, not on the thin side
   frame. Estimated total weight is about 1.5–2 kg (panel weight _unverified_). The back
   should sit flat against the wall, with standoffs if cables need space.
6. **Cable exit:** a notch or slot in the **bottom edge** for both the 5 V barrel cable and the
   USB-C cable, with strain relief (a cable-tie anchor or clamp) inside the case.
7. **Access:** the controller's USB-C port should be reachable for re-flashing (lift the sign
   off the keyholes, or add a hatch). A pin-hole for the reset button is optional.
8. **Ventilation:** a few slots in the rear frame. Power draw at amber/low brightness is under
   about 20 W, so no fan is needed.
9. **Wi-Fi:** printed parts only near the controller, no metal. The controller's antenna
   is on the board.

## Before finalising the CAD

- [ ] Measure one real panel: thickness, mounting-post positions, depth and thread, connector
      positions, weight.
- [ ] Measure the ribbon cable length, the DC adapter block and the lever connectors.
- [ ] Confirm the controller's orientation once it is plugged into the panel (which edge the
      USB-C port faces).
- [ ] Test-print one joint and one corner piece to check tolerances before printing the rest.
