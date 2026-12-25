// Wire colour reader: case, second draft (2026-12-01, after the first print;
// the first draft as printed is case_draft1.scad).
//
// Body: 1200 mAh cell on the floor, Feather (display up) hung from the lid
// above it. Nose: the TCS34725 board under a V-groove with a slit 2 mm above
// the board, 0.5 wide, no baffle (test cap "2-5N"). Flip door hinged at the
// step between nose and body, so the tip side stays open for a wire that
// cannot be pulled far out of a bundle.
//
// Frame: X along the device, 0 at the tail (USB-C), nose at +X. Y across,
// 0 on the centre line. Z up, 0 at the back, display and groove face +Z.
//
// Parts and how they print (all matte black except the presser):
//   tub      back on the bed
//   lid      outer face on the bed
//   block    groove face on the bed, like the test caps
//   door     outer face on the bed
//   cap      x3, wide base on the bed
//   presser  TPU (68D), bar on the bed, wedge up; "pressers" is two the same
//
// Hardware: 4 x M2.5x6 (lid), 2 x M2.5x6 (block, from the back), 4 x M2
// (Feather to lid), 4 x 5x2.8 magnets (back, pressed in from outside),
// 4 x 5x1.75 magnets (latch), 32 mm of 1.75 filament (hinge pin).
// Every magnet pocket has a 2 mm hole behind it to push the magnet out again.

part = "assembly";  // assembly | open | tub | lid | block | door | cap | presser | pressers | plate | section | section_nose | section_y
$fn = 48;
eps = 0.01;

// ---------------------------------------------------------------- measured
// Feather 5691 from Adafruit's STEP, turned display-up: xf from the USB end,
// yf across with the JST on the low side, zf up from the display face of the PCB.
f_len = 50.8;  f_wid = 22.86;  f_pcb = 1.57;
f_holes_m25 = [[2.54, 2.54], [2.54, 20.32]];        // 2.5 mm holes, USB end
f_holes_m2  = [[48.26, 1.91], [48.26, 21.02]];      // 2.2 mm holes, far end
f_btn_x = 7.62;  f_btn_y = [4.45, 11.43, 18.41];    // D0/D1/D2, 1.9 proud
f_btn_h = 1.9;
f_rst = [44.45, 11.43];                             // reset, display face
f_tft = [10.74, 2.75, 42.40, 20.30];                // glass, 1.52 proud
// USB-C shell: the STEP's top at -0.57 is only the legs in the board; on the
// print the lid tab had room right down to the underside of the board.
f_usb_y = 11.43;  f_usb_w = 8.94;  f_usb_z0 = -4.77;  f_usb_z1 = -1.57;  f_usb_out = 1.21;
f_jst = [6.84, 0.41, 14.75, 8.01];  f_jst_z = -6.37;
win = [12.3, 3.3, 38.8, 19.75];                     // opening over the display (2.8 shorter at the reset end after print 1)
f_led_chg = [1.77, 17.40];  f_led_red = [1.65, 5.34];  f_led_z = -2.28;

bat = [61, 35, 4.85];     // the cell; 39 wide at the wire-exit corner (now turned to the nose end)
bat_bulge = 4;

// TCS34725 clone, board frame as in testblock.scad: x along the header row,
// header edge at -y, parts up, z = 0 at the component face.
sb_x = 20.3;  sb_y = 20.0;  sb_t = 1.65;
led_x = -2.5;  sen_x = 0.95;

// ---------------------------------------------------------------- body
wall = 1.6;
// Back magnets, pressed in from outside. Discs sold as "5x3" are 5.0 x 2.8, and
// the BarSense holder's coupon (pocket mouths on the bed, as here) settled the
// fit: 5.05 is very snug, 5.10 "just fine". Same 0.1 recess as there, so the
// case rests on plastic.
mag3_d = 5.10;  mag3_t = 2.8;  mag3_recess = 0.1;
floor_t = mag3_t + mag3_recess + 0.4;   // body floor: thick enough to hold them (the nose keeps its own thin floor)
lid_t = 1.5;
// Body thickness. Print 1 was 17.0: +1.5 for the Feather hanging 1.0 lower
// with 0.5 to spare between the battery plug and the cell, and the rest is
// the thicker floor.
T = 17.0 + 1.5 + (floor_t - 1.2);
in_x0 = wall;
in_x1 = 67.6;             // battery, then 4.6 for the sensor wires to climb
Xb = in_x1 + wall;        // front face of the body = start of the nose
in_hw = 21.0;             // inner half width
out_hw = in_hw + wall;
z_lid = T - lid_t;        // underside of the lid
gap_lid = 3.65;           // PCB display face to the lid (print 1 was 2.65 and needed 1.25 of washers)
pcb_top = z_lid - gap_lid;
fx0 = 1.65;               // Feather USB-end edge
fy0 = -f_wid / 2;
rebate = 0.7;             // lid sits this far into the top of the walls

mag3_at = [[7.0, 16.5], [7.0, -16.5], [60.0, 16.5], [60.0, -16.5]];   // all under the battery, clear of the columns
push_d = 2.0;             // push-out hole behind every magnet (1.0 until 2026-12-02: too small to get a pin in)
bat_y0 = -in_hw + 4.2;    // the cell sits toward +Y, its bulge toward -Y

// sensor wires: a slot in the front wall, open to the top so a wired-up
// sensor drops in; the lid's tongue closes it down to wire_top
wire_hw = 4.2;
wire_top = floor_t + 2.8;

// lid screws (M2.5x6 from the top) and the columns under them
col_top = T - 3.2;
lid_screws = [[5.0, 17.6], [64.9, 17.6], [64.9, -17.6], [5.0, -17.6]];
corbel_z = floor_t + bat[2] + 0.45;   // the tail column starts just over the battery

// ---------------------------------------------------------------- nose
n_hw = (sb_x + 0.4) / 2 + wall;      // 11.95
pk_hw = (sb_x + 0.4) / 2;            // pocket half width (device Y)
pk_len = sb_y + 0.4;                 // pocket length (device X)
rear = 6.3;                          // hinge, block screws and the wires' U-turn
Xc = Xb + rear + pk_len / 2;         // board centre = groove centre line
tip_t = 3.0;
tip_up = 1.9;                        // the tub's own wall above the split, at the very tip
NL = rear + pk_len + tip_t;          // nose length
za = 2.0;  slit = 0.5;  v_depth = 2.5;
n_floor = 1.2;                       // the nose's own floor
under_pcb = 3.55;                    // room under the board for the soldered wires (print 1: 2.05)
z_face = n_floor + under_pcb + sb_t; // board component face (6.4)
z_split = z_face;                    // tub walls stop here, the block sits on top
nz = z_face + za + v_depth;          // top of the nose (10.9)
rim_t = 0.8;  rim_h = 1.0;
blk_screws = [[Xb + 3.0, 7.4], [Xb + 3.0, -7.4]];
mag_latch_d = 5.1;  mag_door_d = 5.0;   // print 1: both 5.2. Print 2: 5.2 / 5.1, both still loose
mag_blk_t = 1.75;  mag_door_t = 1.75;   // latch pairs: 5x1.75 in the nose and in the door (door was 5x0.75)
mag_recess = 0.3;                      // each sits this far below its face, so they never click together
latch = [Xb + rear + pk_len / 2 + 5.8, 7.0];

// optics, copied from the test cap
ceil_z = 1.8;  pad_z = 1.45;  hdr_z = 2.2;  lip = 0.4;
ch_x0 = -3.8;  ch_x1 = 2.4;  ch_half = 1.9;

// ---------------------------------------------------------------- door
door_t = 5.2;
kn_r = 2.4;
Xh = Xb + 3.0;                       // hinge axis
Zh = nz + door_t / 2;
ear_y0 = n_hw + 0.35;  ear_w = 3.4;
// 1.75 filament pin: snug in the door's knuckle (the middle piece), free in
// the tub's ears. The knuckle only grips for 5 mm at each end; between those
// the bore is relieved, so a 2 mm drill can ease it from either side.
pin_snug = 2.05;  pin_free = 2.3;  pin_relief = 2.6;  snug_len = 5;
door_x1 = Xb + NL;
slot_w = 4.6;  slot_d = 2.2;         // presser slot, centred on the groove

// ---------------------------------------------------------------- helpers
module rrect(x0, x1, y0, y1, r) {
    hull() for (x = [x0 + r, x1 - r], y = [y0 + r, y1 - r]) translate([x, y]) circle(r);
}
module box(x0, x1, y0, y1, z0, z1) {
    translate([x0, y0, z0]) cube([x1 - x0, y1 - y0, z1 - z0]);
}
// a shape drawn in (x, z), cut right across the device
module xz_prism(pts) {
    translate([0, 40, 0]) rotate([90, 0, 0]) linear_extrude(80) polygon(pts);
}
// Feather coordinates to device coordinates
function fX(x) = fx0 + x;
function fY(y) = fy0 + y;
// 2D profile in (y, z) pushed along x, as in the test block
module along_x(x0, x1) {
    translate([x0, 0, 0]) rotate([90, 0, 90]) linear_extrude(x1 - x0) children();
}
// anything drawn in the sensor board's frame, placed in the nose
module in_board_frame() {
    translate([Xc, 0, z_face]) rotate([0, 0, -90]) children();
}
module nose_outline() {
    hull() {
        translate([Xb - 1, -n_hw]) square([1, 2 * n_hw]);
        for (s = [-1, 1]) translate([Xb + NL - 3, s * (n_hw - 3)]) circle(3);
    }
}

// ---------------------------------------------------------------- tub
module body_solid() {
    hull() {
        translate([0, 0, 0.8]) linear_extrude(T - 0.8) rrect(0, Xb, -out_hw, out_hw, 4);
        linear_extrude(1) offset(delta = -0.8) rrect(0, Xb, -out_hw, out_hw, 4);
    }
}

module ear(s) {
    y0 = s > 0 ? ear_y0 : -ear_y0 - ear_w;
    translate([0, y0, 0]) {
        translate([Xh, 0, Zh]) rotate([-90, 0, 0]) cylinder(r = kn_r, h = ear_w);
        // web back to the wall and a 45 degree gusset under it
        rotate([90, 0, 0]) translate([0, 0, -ear_w]) linear_extrude(ear_w)
            polygon([[Xb - eps, Zh - kn_r - (Xh + kn_r - Xb)], [Xb - eps, Zh + kn_r],
                     [Xh, Zh + kn_r], [Xh + kn_r * 0.7, Zh - kn_r * 0.7]]);
    }
}

module tub() {
    difference() {
        union() {
            difference() {
                body_solid();
                translate([0, 0, floor_t]) linear_extrude(T) rrect(in_x0, in_x1, -in_hw, in_hw, 1.5);
            }
            // nose: floor, side walls with the outer rim, tip wall with the hook
            intersection() {
                linear_extrude(nz + 1) nose_outline();
                difference() {
                    union() {
                        box(Xb - 1, Xb + NL, -n_hw, n_hw, 0, z_split);
                        for (s = [-1, 1])
                            box(Xb, Xb + NL, s > 0 ? n_hw - rim_t : -n_hw, s > 0 ? n_hw : -n_hw + rim_t,
                                0, z_split + rim_h);
                        box(Xb + NL - tip_up, Xb + NL, -n_hw, n_hw, 0, nz);
                    }
                    box(Xb - 1, Xb + rear + pk_len, -pk_hw, pk_hw, n_floor, nz + 1);
                    // slot the block's tongue hooks into
                    box(Xb + NL - tip_up - eps, Xb + NL - tip_up + 0.6, -9.3, 9.3, z_split - eps, z_split + 1.3);
                }
            }
            for (s = [-1, 1]) ear(s);

            // ---- inside the body
            // lid screw columns, one per corner: two from the floor ahead of
            // the battery, two corbelled over the battery at the tail
            for (s = [-1, 1]) box(62.9, in_x1 + eps, s > 0 ? 14.4 : -in_hw - eps, s > 0 ? in_hw + eps : -14.4,
                                  floor_t - eps, col_top);
            for (s = [0, 1]) mirror([0, s, 0]) intersection() {
                box(in_x0 - eps, 8.2, 14.4, in_hw + eps, corbel_z, col_top);
                union() {
                    along_x(in_x0 - eps, 8.2) polygon([[in_hw + eps, corbel_z], [in_hw + eps, col_top],
                                                       [in_hw - (col_top - corbel_z), col_top]]);
                    translate([0, in_hw + eps, 0]) rotate([90, 0, 0]) linear_extrude(7)
                        polygon([[in_x0 - eps, corbel_z], [in_x0 - eps, col_top],
                                 [in_x0 + (col_top - corbel_z), col_top]]);
                }
            }
            // battery end stops, either side of the wire path
            for (s = [-1, 1]) box(63.2, 64.4, s > 0 ? 6 : -12, s > 0 ? 12 : -6, floor_t - eps, floor_t + 3.8);

            // ---- inside the nose
            // two stubs that stop the board sliding back; open between them
            // from floor to top, so the wires drop in (print 1 had a bridge here)
            for (s = [-1, 1]) box(Xb + rear - 1.2, Xb + rear, s > 0 ? wire_hw : -pk_hw - eps,
                                  s > 0 ? pk_hw + eps : -wire_hw, n_floor - eps, z_split);
            for (p = blk_screws) translate([p[0], p[1], n_floor - eps]) cylinder(d = 6.4, h = z_split - n_floor);
            // ledges the board rests on (nothing under the header row)
            for (s = [-1, 1]) box(Xb + rear + 5, Xb + rear + pk_len + eps, s > 0 ? pk_hw - 1.2 : -pk_hw - eps,
                                  s > 0 ? pk_hw + eps : -pk_hw + 1.2, n_floor - eps, z_face - sb_t);
            box(Xb + rear + pk_len - 1.2, Xb + rear + pk_len + eps, -pk_hw, pk_hw, n_floor - eps, z_face - sb_t);
        }

        // ---- cuts
        // lid rebate
        translate([0, 0, z_lid]) linear_extrude(T) rrect(in_x0 - rebate, in_x1 + rebate, -in_hw - rebate, in_hw + rebate, 3.1);
        // USB-C: notch open to the top so the Feather can drop in on the lid
        box(-1, in_x0 + 1, -4.8, 4.8, pcb_top + f_usb_z0 - 0.2, T + 1);
        // sensor wires: slot in the front wall, open to the top
        box(in_x1 - 1, Xb + 1, -wire_hw, wire_hw, floor_t, T + 1);
        // 5x3 magnets pressed in from outside, a lead-in for the first
        // layer's flare, and a hole to push each one back out from inside
        for (p = mag3_at) translate([p[0], p[1], 0]) {
            translate([0, 0, -eps]) cylinder(d = mag3_d, h = mag3_t + mag3_recess + eps);
            translate([0, 0, -eps]) cylinder(d1 = mag3_d + 0.5, d2 = mag3_d, h = 0.25);
            cylinder(d = push_d, h = floor_t + 1);
        }
        // lid screw pilots
        for (p = lid_screws) translate([p[0], p[1], col_top - 6.5]) cylinder(d = 2.1, h = 8);
        // block screws from the back: head recess, then clearance
        for (p = blk_screws) {
            // the recess is deep enough that an M2.5x6 still reaches 3 mm into the block
            translate([p[0], p[1], -1]) cylinder(d = 5.2, h = 1 + z_split - 3.0);
            translate([p[0], p[1], -1]) cylinder(d = 2.8, h = nz);
        }
        // hinge pin
        translate([Xh, -30, Zh]) rotate([-90, 0, 0]) cylinder(d = pin_free, h = 60);
        for (s = [-1, 1]) translate([Xh, s * (ear_y0 + ear_w + eps), Zh]) rotate([s * 90, 0, 0])
            cylinder(d1 = pin_free + 1.0, d2 = pin_free, h = 0.6);   // lead-in at each outer end
        // wedge under the tip, and a small lead-in on top
        xz_prism([[Xb + NL - 2, -eps], [Xb + NL + eps, -eps], [Xb + NL + eps, 2]]);
        xz_prism([[Xb + NL - 1, nz + eps], [Xb + NL + eps, nz + eps], [Xb + NL + eps, nz - 1]]);
    }
}

// ---------------------------------------------------------------- lid
module lid() {
    c = 0.12;
    difference() {
        union() {
            translate([0, 0, z_lid]) linear_extrude(lid_t)
                rrect(in_x0 - rebate + c, in_x1 + rebate - c, -in_hw - rebate + c, in_hw + rebate - c, 3.0);
            // posts the Feather screws to
            for (h = concat(f_holes_m25, f_holes_m2))
                translate([fX(h[0]), fY(h[1]), pcb_top]) cylinder(d = post_d, h = gap_lid + eps);
            // pads over the columns
            intersection() {
                union() for (p = lid_screws) translate([p[0], p[1], col_top]) cylinder(d = 6.4, h = z_lid - col_top + eps);
                linear_extrude(T) rrect(in_x0 + 0.15, in_x1 - 0.15, -in_hw + 0.15, in_hw - 0.15, 1.35);
            }
            // tab that closes the USB notch above the connector: flat, the full
            // wall thickness, down to just above the connector's shell
            box(0, in_x0 - rebate + c + eps, -4.65, 4.65, pcb_top + f_usb_z1 + 0.1, T);
            // tongue that closes the wire slot in the front wall, wider on the inside
            box(in_x1 - 1.6, Xb, -wire_hw + 0.15, wire_hw - 0.15, wire_top, T);
            box(in_x1 - 1.6, in_x1 - 0.12, -wire_hw - 2.2, wire_hw + 2.2, wire_top, z_lid + eps);
            // wall round the display window, down toward the glass
            translate([0, 0, z_lid - bezel_h]) linear_extrude(bezel_h + eps) difference() {
                offset(1.0) rrect(fX(win[0]), fX(win[2]), fY(win[1]), fY(win[3]), 0.8);
                rrect(fX(win[0]), fX(win[2]), fY(win[1]), fY(win[3]), 0.8);
            }
        }
        // display window, opened out toward the top
        hull() {
            translate([0, 0, z_lid - bezel_h - 1]) linear_extrude(bezel_h + 1)
                rrect(fX(win[0]), fX(win[2]), fY(win[1]), fY(win[3]), 0.8);
            translate([0, 0, T]) linear_extrude(1)
                offset(0.6) rrect(fX(win[0]), fX(win[2]), fY(win[1]), fY(win[3]), 0.8);
        }
        // button caps
        for (y = f_btn_y) translate([0, 0, z_lid - 1]) linear_extrude(lid_t + 2)
            rrect(fX(5.4) - cap_gap, fX(10.4) + cap_gap, fY(y) - cap_hw - cap_gap, fY(y) + cap_hw + cap_gap, 1.0);
        // reset, through a paperclip hole
        translate([fX(f_rst[0]), fY(f_rst[1]), z_lid - 1]) cylinder(d = 1.6, h = lid_t + 2);
        // Feather screw pilots (M2 self-tapping), blind. Print 2: the two at the
        // USB end were hard to start and split their 4 mm posts.
        for (h = f_holes_m25)
            translate([fX(h[0]), fY(h[1]), pcb_top - eps]) cylinder(d = pilot_usb, h = gap_lid + lid_t - 0.6);
        for (h = f_holes_m2)
            translate([fX(h[0]), fY(h[1]), pcb_top - eps]) cylinder(d = pilot_far, h = gap_lid + lid_t - 0.6);
        // lid screws: pan head sunk flush
        for (p = lid_screws) {
            translate([p[0], p[1], col_top - 1]) cylinder(d = 2.8, h = 5);
            translate([p[0], p[1], T - 1.9]) cylinder(d = 5.2, h = 3);
        }
    }
}

// ---------------------------------------------------------------- button cap
// Sits on a button; its wide base is trapped under the lid. Local frame:
// origin at the button centre on the PCB's display face. The base stops short
// of the display glass (xf 10.74), whatever height that really is.
post_d = 5.0;      // posts the Feather screws to (print 2: 4.0, and two split)
pilot_usb = 1.8;   // USB-end pilots (print 2: 1.7, too tight)
pilot_far = 1.7;
cap_hw = 2.6;      // half width across the row: the buttons are 7 mm apart
cap_gap = 0.2;     // hole clearance per side (print 1: 0.25, a little loose)
cap_proud = 1.55;  // above the lid (print 1: 0.8, and it sat 1.25 low on the washers)
bezel_h = 1.1;     // wall round the display window, below the lid
// The two USB-end posts stand just beside the outer buttons, so the base has
// a bite out of both corners on that side: one cap fits all three places.
module cap() {
    translate([0, 0, f_btn_h]) {
        linear_extrude(gap_lid - 0.15 - f_btn_h) difference() {
            rrect(4.8 - f_btn_x, 10.6 - f_btn_x, -cap_hw, cap_hw, 0.8);
            for (i = [0, 1])
                translate([f_holes_m25[i][0] - f_btn_x, f_holes_m25[i][1] - f_btn_y[i * 2]])
                    circle(d = post_d + 0.6, $fn = 48);
        }
        linear_extrude(T + cap_proud - (pcb_top + f_btn_h))
            rrect(5.4 - f_btn_x, 10.4 - f_btn_x, -cap_hw, cap_hw, 1.0);
    }
}

// ---------------------------------------------------------------- nose block
module window_profile() {
    zt = za + slit / 2 - lip;
    hb = min(ch_half, max(slit / 2, slit / 2 + zt - pad_z));
    z1 = zt - (hb - slit / 2);
    top = za + v_depth + 1;
    polygon([[-hb, pad_z - 0.02], [hb, pad_z - 0.02], [hb, z1], [slit / 2, zt],
             [slit / 2, top], [-slit / 2, top], [-slit / 2, zt], [-hb, z1]]);
}

module block() {
    rear_gap = 0.4;
    difference() {
        intersection() {
            linear_extrude(nz + 1) nose_outline();
            union() {
                box(Xb + rear_gap, Xb + NL - tip_up - 0.1, -n_hw, n_hw, z_split, nz);
                box(Xb + NL - tip_up - 0.1 - eps, Xb + NL - tip_up + 0.4, -9.0, 9.0, z_split, z_split + 1.05);
            }
        }
        // rebate that drops over the tub's rim
        for (s = [-1, 1]) box(Xb - 1, Xb + NL + 1, s > 0 ? n_hw - rim_t - 0.15 : -n_hw - 1,
                              s > 0 ? n_hw + 1 : -n_hw + rim_t + 0.15, z_split - 1, z_split + rim_h + 0.1);
        // easy rotation into place under the hinge
        xz_prism([[Xb + rear_gap - eps, nz - 1], [Xb + rear_gap - eps, nz + eps], [Xb + rear_gap + 1, nz + eps]]);
        in_board_frame() {
            // room over the parts, less a block left standing around the LED and sensor
            difference() {
                translate([-pk_hw, -pk_len / 2, -eps]) cube([2 * pk_hw, pk_len, ceil_z]);
                translate([ch_x0 - 2, -2.2, pad_z]) cube([ch_x1 - ch_x0 + 3.4, 4.4, 1]);
            }
            translate([-pk_hw, -pk_len / 2, -eps]) cube([2 * pk_hw, 3.6, hdr_z]);
            // V-groove right across, then the slit and its window
            along_x(-n_hw - 1, n_hw + 1)
                polygon([[0, za], [v_depth + 1, za + v_depth + 1], [-(v_depth + 1), za + v_depth + 1]]);
            along_x(ch_x0, ch_x1) window_profile();
        }
        // latch magnets
        for (s = [-1, 1]) translate([latch[0], s * latch[1], 0]) {
            translate([0, 0, nz - mag_blk_t - mag_recess]) cylinder(d = mag_latch_d, h = 3);
            translate([0, 0, z_split - 1]) cylinder(d = push_d, h = nz);   // push-out, from the sensor side
        }
        // screws from the back
        for (p = blk_screws) translate([p[0], p[1], z_split - eps]) cylinder(d = 2.1, h = 3.5);
    }
}

// ---------------------------------------------------------------- door
module door(open = 0) {
    translate([Xh, 0, Zh]) rotate([0, -open, 0]) translate([-Xh, 0, -Zh])
    difference() {
        union() {
            intersection() {
                linear_extrude(nz + door_t + 1) nose_outline();
                box(Xh, door_x1, -n_hw, n_hw, nz, nz + door_t);
            }
            // knuckle, with its top run out flat at 45 degrees so it prints face down
            hull() {
                translate([Xh, -(ear_y0 - 0.2), Zh]) rotate([-90, 0, 0]) cylinder(r = kn_r, h = 2 * (ear_y0 - 0.2));
                box(Xh - 0.75, Xh, -(ear_y0 - 0.2), ear_y0 - 0.2, nz + door_t - 0.05, nz + door_t);
            }
            box(Xh - eps, Xh + kn_r, -(ear_y0 - 0.2), ear_y0 - 0.2, nz + 0.2, nz + door_t);
        }
        translate([Xh, -30, Zh]) rotate([-90, 0, 0]) cylinder(d = pin_snug, h = 60);
        translate([Xh, -(ear_y0 - 0.2 - snug_len), Zh]) rotate([-90, 0, 0])
            cylinder(d = pin_relief, h = 2 * (ear_y0 - 0.2 - snug_len));
        // presser slot over the groove
        box(Xc - slot_w / 2, Xc + slot_w / 2, -30, 30, nz - eps, nz + slot_d);
        for (s = [-1, 1]) translate([latch[0], s * latch[1], nz - 1]) {
            cylinder(d = mag_door_d, h = 1 + mag_door_t + mag_recess);
            cylinder(d = push_d, h = door_t + 2);   // push-out, from the outer face
        }
        // thumbnail catch at the tip
        xz_prism([[door_x1 - 1.6, nz - eps], [door_x1 + eps, nz - eps], [door_x1 + eps, nz + 1.6]]);
    }
}

// ---------------------------------------------------------------- presser (TPU)
// A bar that presses into the door's slot, with a wedge that hangs down into
// the groove and holds the wire in a cup. Profile in (x, z) with z = 0 at the
// door's underside, extruded across the door.
//
// Sized for 68D ("TPU for AMS"). Print 1 was a thin fin (one 0.42 line): far
// too soft for network-cable wires, and it fell out of the slot. Draft 2 made
// the fin longer and thicker. Draft 3 (2026-12-02) drops the fin:
// seen from the end it is the rectangular bar with a triangle on it, and in
// place of the triangle's point a cup of 0.5 radius that sits on the wire.
// The cup's floor is 1.45 below the door face: a 1.0 mm wire (top at 1.29) is
// squeezed 0.16, a 0.9 mm wire (top at 1.41) 0.04. Solid 68D hardly gives, so
// a fatter wire holds the door open rather than bending the presser.
// The wedge stops short of the slit at both ends, so the sensor never sees it.
// Prints bar on the bed, wedge pointing up.
wedge_h = 1.7;                      // triangle height below the door face
wedge_tip = 1.3;                    // width left at the tip; the groove is 1.6 wide there
cup_r = 0.5;
cup_depth = 0.25;
slit_y = [-2.4, 3.8];               // where the slit runs across the door
fingers = [[-n_hw + 0.2, slit_y[0] - 0.5], [slit_y[1] + 0.5, n_hw - 0.2]];
rib_r = 0.3;                        // crush ribs: 0.2 of squeeze each side
rib_y = [-10.5, -6, 6, 10.5];
bar_hw = slot_w / 2 - 0.1;

module presser_bar_profile() {
    translate([-bar_hw, 0]) square([2 * bar_hw, slot_d]);
}
module presser_wedge_profile() {
    difference() {
        polygon([[-bar_hw, 0.1], [-bar_hw, 0], [-wedge_tip / 2, -wedge_h],
                 [wedge_tip / 2, -wedge_h], [bar_hw, 0], [bar_hw, 0.1]]);
        translate([0, -wedge_h - (cup_r - cup_depth)]) circle(r = cup_r, $fn = 48);
    }
}
module across_door(y0, y1) {
    translate([Xc, y1, nz]) rotate([90, 0, 0]) linear_extrude(y1 - y0) children();
}
module presser() {
    across_door(-n_hw + 0.2, n_hw - 0.2) presser_bar_profile();
    for (f = fingers) across_door(f[0], f[1]) presser_wedge_profile();
    for (y = rib_y, sx = [-1, 1])
        translate([Xc + sx * (slot_w / 2 - 0.1), y, nz + 0.6]) cylinder(r = rib_r, h = slot_d - 0.6, $fn = 16);
}

// ---------------------------------------------------------------- ghosts
module feather_ghost() {
    translate([fx0, fy0, pcb_top]) {
        color("darkgreen") translate([0, 0, -f_pcb]) cube([f_len, f_wid, f_pcb]);
        color("black") translate([f_tft[0], f_tft[1], 0]) cube([f_tft[2] - f_tft[0], f_tft[3] - f_tft[1], 1.52]);
        color("silver") for (y = f_btn_y) translate([f_btn_x - 1.9, y - 1.4, 0]) cube([3.8, 2.8, 1.4]);
        color("silver") translate([-f_usb_out, f_usb_y - f_usb_w / 2, f_usb_z0]) cube([7.9, f_usb_w, f_usb_z1 - f_usb_z0]);
        color("ivory") translate([f_jst[0], f_jst[1], f_jst_z]) cube([f_jst[2] - f_jst[0], f_jst[3] - f_jst[1], -f_jst_z - f_pcb]);
        color("ivory") translate([f_jst[0] + 1, -4.14, f_jst_z + 0.5]) cube([6, 5, 3.6]);   // the battery plug
        color("dimgray") translate([30.62, 3.73, -f_pcb - 2.55]) cube([20, 15.4, 2.55]);
        color("dimgray") translate([21.43, 8.49, -f_pcb - 4.3]) cube([2.9, 6, 4.3]);
    }
}
module battery_ghost() {
    color("lightsteelblue") {
        box(1.9, 1.9 + bat[0], bat_y0, bat_y0 + bat[1], floor_t, floor_t + bat[2]);
        box(1.9 + bat[0] - 11, 1.9 + bat[0], bat_y0 - bat_bulge, bat_y0 + 0.1, floor_t, floor_t + bat[2]);
    }
}
module sensor_ghost() {
    in_board_frame() {
        color("purple") translate([-sb_x / 2, -sb_y / 2, -sb_t]) cube([sb_x, sb_y, sb_t]);
        color("gold") translate([led_x - 0.8, -1.6, 0]) cube([1.6, 3.2, 1.1]);
        color("dimgray") translate([sen_x - 1.05, -1.2, 0]) cube([2.1, 2.4, 0.66]);
    }
}
module caps_placed() {
    for (y = f_btn_y) translate([fX(f_btn_x), fY(y), pcb_top]) cap();
}
module everything(open = 0) {
    color("dimgray") tub();
    color("gray") lid();
    color("silver") block();
    color("slategray") door(open);
    color("orange") translate([Xh, 0, Zh]) rotate([0, -open, 0]) translate([-Xh, 0, -Zh]) presser();
    color("white") caps_placed();
    feather_ghost();
    battery_ghost();
    sensor_ghost();
}

// ---------------------------------------------------------------- output
if (part == "assembly") everything(0);
else if (part == "open") everything(92);
else if (part == "tub") tub();
else if (part == "lid") translate([0, 0, T]) rotate([180, 0, 0]) lid();
else if (part == "block") translate([0, 0, nz]) rotate([180, 0, 0]) block();
else if (part == "door") translate([0, 0, nz + door_t]) rotate([180, 0, 0]) door();
else if (part == "cap") translate([0, 0, -f_btn_h]) cap();
else if (part == "presser") rotate([180, 0, 0]) translate([-Xc, 0, -nz - slot_d]) presser();   // bar on the bed
else if (part == "pressers") {   // two the same: one to fit, one spare
    rotate([180, 0, 0]) translate([-Xc, 0, -nz - slot_d]) presser();
    translate([12, 0, 0]) rotate([180, 0, 0]) translate([-Xc, 0, -nz - slot_d]) presser();
}
else if (part == "plate") {
    // every rigid part, each the way up it prints
    tub();
    translate([0, 50, T]) rotate([180, 0, 0]) lid();
    translate([0, -out_hw - 18, nz]) rotate([180, 0, 0]) block();
    translate([-35, -out_hw - 18, nz + door_t]) rotate([180, 0, 0]) door();
    for (i = [0 : 2]) translate([4 + i * 10, -out_hw - 18, -f_btn_h]) cap();
}
else if (part == "section") difference() {        // along the device, on the centre line
    everything(0);
    translate([-50, -100, -50]) cube([300, 100, 100]);
}
else if (part == "section_nose") difference() {   // same, door open, off centre through a block screw
    everything(92);
    translate([-50, -100 + 7.4, -50]) cube([300, 100, 100]);
}
else if (part == "section_y") difference() {      // across the body at the buttons
    everything(0);
    translate([fX(f_btn_x), -50, -50]) cube([300, 100, 100]);
}

// ---------------------------------------------------------------- clash checks
// openscad -D 'part="clash"' -D 'a="tub"' -D 'b="lid"' -o x.stl : empty means no overlap
a = "tub";  b = "lid";
module named(n) {
    if (n == "tub") tub();
    else if (n == "lid") lid();
    else if (n == "block") block();
    else if (n == "door") door(0);
    else if (n == "door_open") door(92);
    else if (n == "presser") presser();
    else if (n == "presser_at")     // swung with the door, to check the wedge leaves the groove cleanly
        translate([Xh, 0, Zh]) rotate([0, -door_angle, 0]) translate([-Xh, 0, -Zh]) presser();
    else if (n == "door_at") door(door_angle);
    else if (n == "caps") caps_placed();
    else if (n == "feather") feather_ghost();
    else if (n == "battery") battery_ghost();
    else if (n == "sensor") sensor_ghost();
}
if (part == "clash") intersection() { named(a); named(b); }

// ---------------------------------------------------------------- 2D sections, one colour per part
// part = "cut_y": slice along the device at each y in cuts, stacked
// part = "cut_x": slice across at each x in cuts, side by side (back of the case to the left)
cuts = [0];
door_angle = 0;
module slice(mode, c) {
    if (mode == "cut_y") projection(cut = true) rotate([-90, 0, 0]) translate([0, -c, 0]) children();
    else projection(cut = true) rotate([0, 90, 0]) translate([-c, 0, 0]) children();
}
module door_and_presser() {
    door(door_angle);
}
module all_sliced(mode, c) {
    names  = ["tub", "lid", "block", "caps", "feather", "battery", "sensor"];
    colors = ["#404040", "#2f6fb0", "#c06020", "#30a050", "#d0b000", "#80a0d0", "#9030a0"];
    for (i = [0 : len(names) - 1]) color(colors[i]) slice(mode, c) named(names[i]);
    color("#b02020") slice(mode, c) door(door_angle);
    color("#ff9020") slice(mode, c)
        translate([Xh, 0, Zh]) rotate([0, -door_angle, 0]) translate([-Xh, 0, -Zh]) presser();
}
if (part == "cut_y") for (i = [0 : len(cuts) - 1]) translate([0, -i * 30, 0]) all_sliced(part, cuts[i]);
if (part == "cut_x") for (i = [0 : len(cuts) - 1]) translate([-i * 24, 0, 0]) all_sliced(part, cuts[i]);
