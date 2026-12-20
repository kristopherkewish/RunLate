// =====================================================================
//  RunLate LED sign - 3D-printable wall frame (parametric)
//  2 x 2 grid of P4 64x32 HUB75 panels, 512 x 256 mm display
//
//  Units: mm. Coordinates: X right, Y up, Z = depth from the LED face
//  (Z = 0 is the front face, +Z goes back toward the wall).
//  All X/Y positions are given AS SEEN FROM THE BACK (wall side), which is
//  how you will measure the panels. Seen from the front, X is mirrored.
//  Frame piece names (TL, TR, BL...) also refer to the back view.
//
//  Anything marked  // UNVERIFIED  must be measured on the real parts
//  before printing. Open the Customizer (Window > Customizer) to edit.
//
//  Structure (all PLA):
//    rails   - horizontal bars screwed into the panels' M3 posts
//    stiles  - vertical bars across the rails; splice rail segments,
//              tie the top and bottom panel rows together, and carry
//              the two keyholes. Their back face is the wall face.
//    frame   - 8 pieces of thin side frame (5 mm visible border) with an
//              inner ledge behind the panels; joined by splice plates
//              screwed in from the back. Left/right sides screw into the
//              rail ends.
//    plates  - 8 small splice plates for the frame joints.
//
//  Hardware: M3 heat-set inserts (dia 4.2 hole, ~5.7 long), M3 socket
//  cap screws (rails/stiles), M3 countersunk screws (plates, sides).
// =====================================================================

/* [What to show / export] */
// assembly, exploded, or one printable part (print-oriented)
part = "assembly"; // [assembly, exploded, rail, stile, frame, plate, all_frame_layout]
// Rail: panel-post row index (0 = bottom), segment index (0 = left)
rail_row = 0;
rail_seg = 0;
// Stile index (0 = left)
stile_idx = 0;
// Frame piece: TL T1 T2 TR BR B2 B1 BL
frame_piece = "TL"; // [TL, T1, T2, TR, BR, B2, B1, BL]
show_panels = true;
show_controller = true;
// Draw lit amber LEDs on the panel faces (for renders only)
show_leds = false;
led_text_1 = "FLINDERS ST";
led_text_2 = "3 MIN  PLAT 4";

/* [Panels] */
panel_w = 256;
panel_h = 128;
cols = 2;
rows = 2;
// Panel thickness, LED face to the top of the M3 posts  // UNVERIFIED
panel_t = 14;
// M3 post columns, X from panel centre (back view)    // UNVERIFIED
post_x = [-96, 96];
// M3 post rows, Y from panel centre                    // UNVERIFIED
post_y = [-40, 40];
// Usable thread depth in the posts (sets screw length)  // UNVERIFIED
post_thread_depth = 5;

/* [Depth behind panels] */
// Space behind the panel back for controller, cables, DC adapter
rear_depth = 25;

/* [Side frame] */
border = 5;          // visible border width
fit_tol = 0.5;       // clearance per side between panels and frame
ledge_w = 8;         // inner ledge behind the panel edge
ledge_gap = 0.5;     // gap between panel back and ledge
// Frame joints along top and bottom edges (X); sides are split at Y=0
frame_joint_x = [-131, 0, 131];
tongue_len = 20;     // ledge overlap past each wall joint
cut_gap = 0.15;      // clearance at each printed joint face

/* [Rear structure] */
rail_w = 16;
rail_t = 9;
// Stile X positions; rails are split under each stile
stile_x = [-160, 0, 160];
stile_w = 20;
stile_screw_off = 5.5;  // stile screw offset either side of a rail joint
stile_end_margin = 0;   // extra stile length beyond the outer rails

/* [Hardware] */
m3_clear = 3.4;
m3_head = 6.5;          // counterbore for M3 socket cap head
m3_csk = 6.4;           // countersink diameter for M3 flat head
insert_d = 4.2;         // M3 heat-set insert hole
insert_depth = 6;
clamp_t = 4;            // material left under a counterbore

/* [Splice plates] */
plate_len = 46;
plate_t = 3;
plate_w = 6.6;
plate_screw_off = 7;    // screw distance from each wall/ledge cut

/* [Wall mounting] */
keyhole_stiles = [0, 2];   // stile indexes that carry a keyhole
keyhole_y = 80;            // Y of the entry hole centre
keyhole_head = 9.5;        // entry hole / head channel (screw head dia + clearance)
keyhole_shank = 4.5;       // slot width (screw shank + clearance)
keyhole_len = 12;          // slot travel (sign drops this far onto the screw)
keyhole_skin = 3;          // material the head bears on
keyhole_channel = 4;       // head channel depth

/* [Cable exit, bottom edge] */
notch_x = -200;
notch_w = 24;
notch_h = 14;             // depth from the wall face into the frame
tie_block = [8, 6, 10];   // cable-tie anchors either side of the notch
tie_slot = [4.5, 2.2];

/* [Controller ghost - Matrix Portal S3] */
// Centre of the board as plugged in (back view)        // UNVERIFIED
ctrl_xy = [-210, -64];
ctrl_size = [63.6, 44.3, 20];

/* [Printer] */
bed = 180;

/* [Hidden] */
$fn = 40;
E = 0.01;
BIG = 2000;

// ---------------- derived ----------------
GW = cols * panel_w;
GH = rows * panel_h;
IW = GW + 2 * fit_tol;          // frame inner opening
IH = GH + 2 * fit_tol;
OW = IW + 2 * border;           // frame outer size
OH = IH + 2 * border;
H  = panel_t + rear_depth;      // overall depth, front face to wall
z_ledge = panel_t + ledge_gap;
z_rail0 = panel_t;
z_rail1 = panel_t + rail_t;
stile_d = H - z_rail1;

function panel_cx(c) = (c - (cols - 1) / 2) * panel_w;
function panel_cy(r) = (r - (rows - 1) / 2) * panel_h;

rail_ys  = [for (r = [0:rows-1]) for (py = post_y) panel_cy(r) + py];
posts_x  = [for (c = [0:cols-1]) for (px = post_x) panel_cx(c) + px];
rail_end = IW / 2 - ledge_w - 0.3;
rail_breaks = concat([-rail_end], stile_x, [rail_end]);
n_seg = len(rail_breaks) - 1;

stile_y0 = min(rail_ys) - rail_w / 2 - stile_end_margin;
stile_y1 = max(rail_ys) + rail_w / 2 + stile_end_margin;
stile_len = stile_y1 - stile_y0;

function is_stile(x) = len([for (s = stile_x) if (abs(s - x) < E) 1]) > 0;
function in_list(i, l) = len([for (v = l) if (v == i) 1]) > 0;

// ---------------- checks (see console) ----------------
module checks() {
    // bed fit
    for (s = [0:n_seg-1]) {
        L = rail_breaks[s+1] - rail_breaks[s];
        if (L > bed - 5 && (L + rail_w) / sqrt(2) > bed - 5)
            echo(str("WARNING: rail segment ", s, " is ", L, " mm and will not fit the bed"));
    }
    if ((stile_len + stile_w) / sqrt(2) > bed - 4)
        echo(str("WARNING: stiles are ", stile_len, " mm and will not fit the bed diagonally"));
    // posts must not sit under a stile / rail joint
    for (px = posts_x) for (sx = stile_x)
        if (abs(px - sx) < stile_w / 2 + m3_head / 2 + 1)
            echo(str("WARNING: post at X=", px, " clashes with stile at X=", sx));
    for (px = posts_x)
        if (abs(px) > rail_end - 6)
            echo(str("WARNING: post at X=", px, " is too close to the frame ledge"));
    // rails must miss the controller (it sticks out ", ctrl_size[2], " mm)
    for (ry = rail_ys)
        if (abs(ry - ctrl_xy[1]) < rail_w / 2 + ctrl_size[1] / 2)
            echo(str("WARNING: rail at Y=", ry, " clashes with the controller"));
    for (sx = stile_x)
        if (abs(sx - ctrl_xy[0]) < stile_w / 2 + ctrl_size[0] / 2 && ctrl_size[2] > rail_t)
            echo(str("WARNING: stile at X=", sx, " clashes with the controller"));
    if (ctrl_size[2] > rear_depth - 2)
        echo("WARNING: controller is deeper than rear_depth allows");
    // rails must miss the top/bottom ledges
    if (max(rail_ys) + rail_w / 2 > IH / 2 - ledge_w - 0.5)
        echo("WARNING: top rail runs into the frame ledge");
    // notch vs frame joints
    for (j = frame_joint_x)
        if (abs(notch_x - j) < notch_w / 2 + 2 || abs(notch_x - (j - tongue_len)) < notch_w / 2 + plate_len / 2)
            echo(str("WARNING: cable notch is too close to the frame joint at X=", j));
    echo(str("Frame outer size ", OW, " x ", OH, " x ", H, " mm"));
    echo(str("Rail-to-post screws: M3 x ", clamp_t + post_thread_depth, " (cap head)"));
    echo(str("Stile-to-rail screws: M3 x ", clamp_t + insert_depth - 1, " (cap head)"));
    echo(str("Side screws into rail ends: M3 x ", border + fit_tol + ledge_w + 0.3 + insert_depth - 1, " (countersunk)"));
}
checks();

// ---------------- primitives ----------------
// M3 clearance hole along -Z from a face at z=zf, with counterbore depth cb
module cb_hole(x, y, zf, cb, thru = 40) {
    translate([x, y, zf - thru]) cylinder(d = m3_clear, h = thru + E);
    translate([x, y, zf - cb]) cylinder(d = m3_head, h = cb + 1);
}
module insert_hole(x, y, zf) {
    translate([x, y, zf - insert_depth]) cylinder(d = insert_d, h = insert_depth + 1);
}

// ---------------- rails ----------------
module rail(row_i, seg) {
    x0 = rail_breaks[seg];
    x1 = rail_breaks[seg + 1];
    ry = rail_ys[row_i];
    difference() {
        translate([x0, ry - rail_w / 2, z_rail0]) cube([x1 - x0, rail_w, rail_t]);
        // screws into the panel posts, heads from the back
        for (px = posts_x) if (px > x0 + 4 && px < x1 - 4)
            cb_hole(px, ry, z_rail1, rail_t - clamp_t);
        // inserts for the stile splice screws
        if (is_stile(x0)) insert_hole(x0 + stile_screw_off, ry, z_rail1);
        if (is_stile(x1)) insert_hole(x1 - stile_screw_off, ry, z_rail1);
        // axial inserts in the outer ends (side frame screws)
        zc = z_rail0 + rail_t / 2;
        if (seg == 0)
            translate([x0 - 1, ry, zc]) rotate([0, 90, 0]) cylinder(d = insert_d, h = insert_depth + 1);
        if (seg == n_seg - 1)
            translate([x1 - insert_depth, ry, zc]) rotate([0, 90, 0]) cylinder(d = insert_d, h = insert_depth + 1);
    }
}

// ---------------- stiles ----------------
module keyhole(x) {
    // entry hole at the bottom, slot runs up: hang the sign by dropping it down
    translate([0, 0, H - keyhole_skin - E]) linear_extrude(keyhole_skin + 1) {
        translate([x, keyhole_y]) circle(d = keyhole_head);
        hull() {
            translate([x, keyhole_y]) circle(d = keyhole_shank);
            translate([x, keyhole_y + keyhole_len]) circle(d = keyhole_shank);
        }
    }
    translate([0, 0, H - keyhole_skin - keyhole_channel]) linear_extrude(keyhole_channel + E) hull() {
        translate([x, keyhole_y]) circle(d = keyhole_head);
        translate([x, keyhole_y + keyhole_len]) circle(d = keyhole_head);
    }
}

module stile(i) {
    sx = stile_x[i];
    difference() {
        translate([sx - stile_w / 2, stile_y0, z_rail1]) cube([stile_w, stile_len, stile_d]);
        for (ry = rail_ys) for (d = [-1, 1]) {
            xx = sx + d * stile_screw_off;
            if (xx > -rail_end + 3 && xx < rail_end - 3)
                cb_hole(xx, ry, H, stile_d - clamp_t);
        }
        if (in_list(i, keyhole_stiles)) keyhole(sx);
    }
}

// ---------------- side frame ----------------
module frame_wall() {
    difference() {
        translate([-OW / 2, -OH / 2, 0]) cube([OW, OH, H]);
        translate([-IW / 2, -IH / 2, -1]) cube([IW, IH, H + 2]);
    }
}
module frame_ledge() {
    difference() {
        translate([-IW / 2 - E, -IH / 2 - E, z_ledge]) cube([IW + 2 * E, IH + 2 * E, H - z_ledge]);
        translate([-IW / 2 + ledge_w, -IH / 2 + ledge_w, 0]) cube([IW - 2 * ledge_w, IH - 2 * ledge_w, H + 2]);
    }
}

// piece -> [x range, y side]  (x range indexes into joint list padded with +/-BIG)
J = concat([-BIG], frame_joint_x, [BIG]);
function piece_spec(p) =
    p == "TL" ? [0, 1,  1] : p == "T1" ? [1, 2,  1] : p == "T2" ? [2, 3,  1] : p == "TR" ? [3, 4,  1] :
    p == "BL" ? [0, 1, -1] : p == "B1" ? [1, 2, -1] : p == "B2" ? [2, 3, -1] : [3, 4, -1];

// region box with optional offsets at the cut lines
module region(xa, xb, ys, dx, dy) {
    // dx: shift applied to the X cuts (ledge = -tongue_len), dy: shift of the Y=0 cut
    // owner of each joint is the +X (or +Y) side; the tongue reaches back by tongue_len
    x0 = (xa <= -BIG + 1) ? -BIG : xa + dx + cut_gap;
    x1 = (xb >= BIG - 1) ? BIG : xb + dx - cut_gap;
    ycut = dy;
    y0 = ys > 0 ? ycut + cut_gap : -BIG;
    y1 = ys > 0 ? BIG : ycut - cut_gap;
    translate([x0, y0, -10]) cube([x1 - x0, y1 - y0, H + 20]);
}

module plate_recess_x(j) { // splice plate across a top/bottom joint at X=j
    xm = j - tongue_len / 2;
    for (ys = [-1, 1]) {
        yc = ys * (IH / 2 - ledge_w / 2);
        translate([xm - plate_len / 2 - 0.2, yc - (plate_w + 0.4) / 2, H - plate_t])
            cube([plate_len + 0.4, plate_w + 0.4, plate_t + 1]);
        for (x = [j - tongue_len - plate_screw_off, j + plate_screw_off])
            translate([x, yc, H - plate_t - insert_depth]) cylinder(d = insert_d, h = insert_depth + 1);
    }
}
module plate_recess_y() { // splice plates across the side joints at Y=0
    ym = -tongue_len / 2;
    for (xs = [-1, 1]) {
        xc = xs * (IW / 2 - ledge_w / 2);
        translate([xc - (plate_w + 0.4) / 2, ym - plate_len / 2 - 0.2, H - plate_t])
            cube([plate_w + 0.4, plate_len + 0.4, plate_t + 1]);
        for (y = [-tongue_len - plate_screw_off, plate_screw_off])
            translate([xc, y, H - plate_t - insert_depth]) cylinder(d = insert_d, h = insert_depth + 1);
    }
}

module side_screw_holes() { // through left/right wall + ledge into rail ends
    zc = z_rail0 + rail_t / 2;
    for (xs = [-1, 1]) for (ry = rail_ys) {
        translate([xs * OW / 2, ry, zc]) rotate([0, xs * -90, 0]) {
            translate([0, 0, -1]) cylinder(d = m3_clear, h = border + fit_tol + ledge_w + 2);
            translate([0, 0, -1]) cylinder(d1 = m3_csk + 2, d2 = m3_clear - 0.2, h = (m3_csk + 2 - m3_clear) / 2 + 0.1);
        }
    }
}

module cable_notch() {
    translate([notch_x - notch_w / 2, -OH / 2 - 1, H - notch_h]) cube([notch_w, border + fit_tol + ledge_w + 2, notch_h + 1]);
}

module tie_blocks() {
    yb = -IH / 2 + ledge_w;
    for (d = [-1, 1]) {
        bx = notch_x + d * (notch_w / 2 + 3 + tie_block[0] / 2);
        difference() {
            translate([bx - tie_block[0] / 2, yb - E, H - tie_block[2]]) cube([tie_block[0], tie_block[1], tie_block[2]]);
            translate([bx - tie_slot[0] / 2, yb + tie_block[1] / 2 - tie_slot[1] / 2, H - tie_block[2] - 1])
                cube([tie_slot[0], tie_slot[1], tie_block[2] + 2]);
        }
    }
}

module frame_body() {
    difference() {
        union() { frame_wall(); frame_ledge(); tie_blocks(); }
        for (j = frame_joint_x) plate_recess_x(j);
        plate_recess_y();
        side_screw_holes();
        cable_notch();
    }
}

// Wall and ledge are split at different lines so each joint has a tongue.
module frame_piece(p) {
    s = piece_spec(p);
    xa = J[s[0]]; xb = J[s[1]]; ys = s[2];
    union() {
        // outer wall (everything outside the inner opening)
        intersection() {
            difference() { frame_body(); translate([-IW / 2, -IH / 2, -1]) cube([IW, IH, H + 2]); }
            region(xa, xb, ys, 0, 0);
        }
        // ledge + tie blocks (everything inside the inner opening)
        intersection() {
            intersection() { frame_body(); translate([-IW / 2, -IH / 2, -1]) cube([IW, IH, H + 2]); }
            region(xa, xb, ys, -tongue_len, -tongue_len);
        }
    }
}

module plate() {
    difference() {
        translate([-plate_len / 2, -plate_w / 2, 0]) cube([plate_len, plate_w, plate_t]);
        for (x = [-1, 1]) translate([x * (tongue_len / 2 + plate_screw_off), 0, 0]) {
            translate([0, 0, -1]) cylinder(d = m3_clear, h = plate_t + 2);
            // countersink on top (wall side), printed face up
            translate([0, 0, plate_t - (m3_csk - m3_clear) / 2]) cylinder(d1 = m3_clear, d2 = m3_csk, h = (m3_csk - m3_clear) / 2 + E);
        }
    }
}

// ---------------- ghosts ----------------
module panels_ghost() {
    for (c = [0:cols-1]) for (r = [0:rows-1])
        translate([panel_cx(c), panel_cy(r), 0]) {
            color([0.08, 0.08, 0.08]) translate([-panel_w / 2 + 0.2, -panel_h / 2 + 0.2, 0]) cube([panel_w - 0.4, panel_h - 0.4, panel_t - 3]);
            color([0.25, 0.25, 0.25]) translate([-panel_w / 2 + 3, -panel_h / 2 + 3, panel_t - 3]) cube([panel_w - 6, panel_h - 6, 3]);
            color("gold") for (px = post_x, py = post_y) translate([px, py, panel_t - 3]) cylinder(d = 6, h = 3);
        }
}
module controller_ghost() {
    color([0.1, 0.35, 0.8, 0.8]) translate([ctrl_xy[0] - ctrl_size[0] / 2, ctrl_xy[1] - ctrl_size[1] / 2, panel_t]) cube(ctrl_size);
}

module leds_ghost() {
    pitch = 4;
    // black panel face
    color([0.02, 0.02, 0.02]) translate([-GW/2, -GH/2, -0.15]) cube([GW, GH, 0.1]);
    // dark LED grid
    color([0.2, 0.2, 0.2]) translate([0, 0, -0.45]) linear_extrude(0.3)
        for (i = [0:GW/pitch-1], j = [0:GH/pitch-1])
            translate([-GW/2 + pitch*(i+0.5), -GH/2 + pitch*(j+0.5)]) square(2.2, center = true);
    // lit amber pixels: text clipped to the dot grid, mirrored so it reads from the front
    color([1.0, 0.62, 0.05]) translate([0, 0, -0.9]) linear_extrude(0.4) intersection() {
        for (i = [0:GW/pitch-1], j = [0:GH/pitch-1])
            translate([-GW/2 + pitch*(i+0.5), -GH/2 + pitch*(j+0.5)]) square(2.6, center = true);
        mirror([1, 0, 0]) {
            translate([0, 52]) text(led_text_1, size = 56, font = "Liberation Sans:style=Bold", halign = "center", valign = "center");
            translate([0, -60]) text(led_text_2, size = 48, font = "Liberation Sans:style=Bold", halign = "center", valign = "center");
        }
    }
}

// ---------------- assembly ----------------
PIECES = ["TL", "T1", "T2", "TR", "BR", "B2", "B1", "BL"];
module assembly(ex = 0) {
    if (show_panels) translate([0, 0, -ex * 2]) panels_ghost();
    if (show_controller) controller_ghost();
    if (show_leds) translate([0, 0, -ex * 2]) leds_ghost();
    color("SandyBrown") translate([0, 0, ex + 0.02]) for (r = [0:len(rail_ys)-1]) for (s = [0:n_seg-1]) rail(r, s);
    // +0.05 / +0.02 offsets only avoid preview z-fighting
    color("Peru") translate([0, 0, ex * 2.5 + 0.05]) for (i = [0:len(stile_x)-1]) stile(i);
    color("LightGray") for (p = PIECES) {
        s = piece_spec(p);
        xm = (max(J[s[0]], -OW / 2) + min(J[s[1]], OW / 2)) / 2;
        translate(ex > 0 ? [xm * 0.08, s[2] * 30, ex * 4] : [0, 0, 0]) frame_piece(p);
    }
}

// print orientation: back (wall) face down on the bed
module back_down(cx, cy) { translate([0, 0, H]) rotate([180, 0, 0]) translate([-cx, -cy, 0]) children(); }

if (part == "assembly") assembly(0);
else if (part == "exploded") assembly(30);
else if (part == "rail") {
    x0 = rail_breaks[rail_seg]; x1 = rail_breaks[rail_seg + 1];
    translate([0, 0, -(H - z_rail1)]) back_down((x0 + x1) / 2, rail_ys[rail_row]) rail(rail_row, rail_seg);
}
else if (part == "stile") back_down(stile_x[stile_idx], (stile_y0 + stile_y1) / 2) stile(stile_idx);
else if (part == "frame") {
    s = piece_spec(frame_piece);
    xm = (max(J[s[0]], -OW / 2) + min(J[s[1]], OW / 2)) / 2;
    ym = s[2] * OH / 4;
    back_down(xm, ym) frame_piece(frame_piece);
}
else if (part == "plate") plate();
else if (part == "all_frame_layout") for (p = PIECES) frame_piece(p);
