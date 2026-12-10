// =========================================================
// STAGE 4 (v10): CESSNA 172 ENCLOSURE (XIAO ESP32-S3 + LIPO)
// Changes vs v9 (v10):
//   - Battery lead slot is lower AND taller (z 1.0..4.9) so the leads can drop to the floor.
//   - Floor wire trench (1 mm deep, 10.8 mm wide) from the battery slot under the XIAO, plus a
//     solder pocket under the BAT pads (datasheet: pads 8.3-10.2 mm back from the USB edge,
//     4.4 mm off-centre), so wires + solder blobs don't lift the board off its rails.
//   - XIAO keepers: two small tongues from the nose wall hook over the board's front corners
//     (hold the front edge down, resist cable pull). Rear edge: dab of silicone / hot-melt.
//     Assembly: slip the front edge under the tongues with the rear raised, then lower it.
// Changes vs v8 (v9): XIAO numbers from the user's own measurements:
//   mouth 1.527 mm past PCB edge (datasheet says 1.80 incl. a 0.273 mm offset), USB-C bottom
//   1.4 mm above PCB bottom, PCB 1.25 mm thick. USB centre moved 4.1 -> 4.53 mm above floor.
// Changes vs v7 (v8, flush USB-C):
//   - The nose now has a FLAT VERTICAL FACE only 2 mm in front of the XIAO's USB-C mouth
//     (nose_face). No collar, no long tunnel: the 12 x 6.5 mm opening goes through the 2 mm
//     wall and the plug seats at the surface. The XIAO has not moved.
//   - Nose profile/plan shortened to match (body ends at y = nose_face = ~90.1 mm).
//   - The wall in front of the board is the cable-pull stop (0.4 mm gap); the old front
//     stop lugs and collar are removed.  usb_mouth = board edge + 1.527 mm (measured).
// Changes vs v6 (v7):
//   - Battery sits on double-sided tape: tape_t (default 1.5 mm) lifts the cell, so the
//     lips, bay height, lead slot and ghost cell all follow tape_t. Change tape_t only.
// Changes vs v5 (v6, less boxy fuselage):
//   - Bottom chines rounded (r=6 outside / r=4 inside) so the belly isn't a sharp box edge.
//   - Plan view tapers from y=68 into a rounded nose; rear vertical corners rounded (r=3).
//   - Side profile: convex corners rounded (r=2.5) except the roof line, which stays crisp
//     where the roof cap seats.  Roof-cap deck gets matching rounded rear corners.
//   - Wall stays >= ~1.8 mm everywhere; internals/pockets are unchanged.
// Changes vs v4 (v5):
//   - USB-C tunnel 14 x 8 -> 12 x 6.5 mm (set usb_plug_w / usb_plug_h to your cable).
//   - Battery lips: port side = hook (45 deg underside, tight to the cell top);
//     starboard side = flipped: flat underside + 45 deg ramp on top so the cell's
//     second edge presses in. Lips now sit ~0.1-0.3 mm above the cell, not 1.5 mm.
//   - Wings: real airfoil curve (round nose, flat bottom), leading edge kept nearly
//     straight on the tapered outer panel, rounded tip cap. Root is unchanged, so it
//     still matches the roof-cap carry-through exactly.
// Changes vs v3 (carried over from v4):
//   - Battery: strap slots removed. Two retaining lips per long wall (45 deg
//     underside = no supports) + closed wire slot at nose end. Use foam tape on floor.
//   - XIAO: sits on 2 side rails (1.5 mm) so battery solder joints/wires fit under it;
//     rear stop lugs (USB insertion force) + front stop lugs (cable pull force).
//   - USB-C: 14 x 8 mm tunnel + 3 mm protruding collar, prints flat on the bed.
//   - LCD window: 45 deg chamfer on outer edge (hides the ~2 mm crevice).
//   - Roof cap: 2 mm deck + airfoil carry-through that matches wing root exactly.
//     Screws go through the 2 mm deck only (M2.5x6 -> 4 mm thread engagement).
//   - Wings: flat bottom incl. tongue, print lying flat. Spar 12 x 4 mm (was 14).
// ASSUMPTIONS are marked [A#] and listed at the bottom of the file.
// =========================================================
$fn = 32;

// "preview" | "export_fuselage" | "export_roof_cap" | "export_wing_left" | "export_wing_right"
mode = "export_roof_cap";

// --- MASTER DIMENSIONS & TOLERANCES ---
wall = 2.0;
tol = 0.35;
body_tol = 0.15;
m25_tap_d = 2.2;
m25_clear_d = 2.8;

inner_w = 32.0;
inner_h = 41.6;
outer_w = inner_w + 2*wall;

// --- 1. LCD (Pimoroni, upright) ---
lcd_pcb_w = 26.60;
lcd_pcb_l = 41.24;
lcd_total_t = 5.50;
lcd_pin_keepout = 11.0;
lcd_wire_gap = 10.0;
lcd_hole_dx = 21.20;
lcd_hole_z_off = 8.40;
lcd_active = 23.40;
lcd_active_z_off = 16.29;
lcd_pcb_back_y = 0.4 + lcd_total_t;   // 5.9
lcd_chamfer = 1.5;                    // [A1] window outer-edge chamfer

// --- 2. LiPo (29 x 36 x 4.8) ---
lipo_w = 29.0;
lipo_l = 36.0;
lipo_h = 4.8;
lipo_tol = 0.4;
lipo_bay_y = lcd_pcb_back_y + lcd_pin_keepout + lcd_wire_gap;   // 26.9
lipo_bay_l = lipo_l + 2*lipo_tol;                               // 36.8
lipo_bay_w = lipo_w + 2*lipo_tol;                               // 29.8
bay_wall = 1.5;
tape_t = 1.5;        // [A7] double-sided tape thickness under the cell (compresses a bit)
cell_top = tape_t + lipo_h;   // 6.3 mm with default tape
bay_r = 2.5;
bay_center_y = lipo_bay_y + lipo_bay_l/2;
bay_end_y = lipo_bay_y + lipo_bay_l + bay_wall;                 // 65.2
lip_ov = 1.2;        // lip overhang past bay wall (0.8 mm over the cell edge)
lip_z0 = cell_top - 0.1;       // hook lip underside at wall; rises 45 deg inward
lip_flat_z = cell_top + 0.4;   // ramp-lip flat underside (~0.4 mm air over the cell)
bay_h = lip_flat_z + 1.6;      // wall top = ramp finishes at 45 deg (8.3 mm with default tape)
lip_len = 8.0;
lip_dy = 8.0;        // lips at bay centre +/- this
slot_w = 10.0;       // [A2] lead slot, centred on nose end of bay
slot_z0 = 1.0;
slot_h = 3.9;            // z 1.0 .. 4.9, covers lead exit (cell mid = 3.9) down to the floor

// --- 3. XIAO ESP32-S3 ---
xiao_w = 17.8;
xiao_l = 21.0;
xiao_h = 5.0;
xiao_y = lipo_bay_y + lipo_bay_l + 3.0;       // 66.7
xiao_z = 1.5;                                  // board bottom height (rails)
xiao_rail_w = 2.6;
inner_l = xiao_y + xiao_l + 1.3;               // 89.0
usb_plug_w = 12.0;                             // [A3]
usb_plug_h = 6.5;
usb_protrude = 1.527;                          // mouth past PCB edge (measured; datasheet 1.80 less 0.273 offset)
usb_gap = 0.4;                                 // board edge -> inner nose wall
nose_face = xiao_y + xiao_l + usb_gap + wall;  // outer flat nose face, ~90.1
usb_conn_bottom = 1.4;                         // measured: USB-C bottom above PCB bottom
usb_conn_h = 3.26;                             // [A4] typical receptacle height (not measured!)
pcb_t = 1.25;                                  // measured PCB thickness
usb_cz = xiao_z + usb_conn_bottom + usb_conn_h/2;   // = 4.53

// --- 4. MPU-6050 ---
mpu_l = 25.5;
mpu_w = 17.9;
mpu_hole_dx = 12.1;
mpu_hole_dy = 20.5;
mpu_standoff_h = 3.0;
mpu_center_y = 45.0;

// --- 5. Button & slide switch (port wall) ---
btn_w = 6.0;  btn_l = 6.0;  btn_body_h = 2.75;
sw_l = 14.0;  sw_w = 7.5;   sw_h = 8.0;
sw_y_pos = 38.0;
btn_y_pos = 54.0;
ctrl_z_pos = 22.0;

// --- 6. Wings ---
wingspan = 150.0;
wing_half_span = (wingspan - outer_w) / 2;   // 57
wing_root_chord = 38.0;
wing_tip_chord = 24.0;
wing_t = 7.0;
wing_y = 26.0;
spar_w = 12.0;       // chordwise (was 14, see notes)
spar_h = 4.0;
spar_insert = 15.0;
spar_u0 = 18.0;      // spar start measured from trailing edge

// --- 7. Roof cap screws (x = +/- screw_x) ---
screw_x = inner_w/2 - 3.0;     // 13
screw_ys = [10, 60];           // y=60 pair sits in counterbores in the airfoil carry-through

// =========================================================
// HELPERS
// =========================================================
module usbc_pill_cutout(w = 10.0, h = 4.5, depth = 14.0) {
    r = h / 2;
    hull() {
        for (sx = [-1, 1])
            translate([sx * (w/2 - r), 0, r])
                rotate([-90, 0, 0])
                    cylinder(r = r, h = depth);
    }
}

module rounded_rect_2d(w, l, r) {
    hull() {
        for (sx = [-1, 1], sy = [-1, 1])
            translate([sx * (w/2 - r), sy * (l/2 - r)])
                circle(r = r);
    }
}

// NACA-00xx style thickness curve on top, flat bottom (prints flat). 2D x runs
// TE (x=0) -> nose (x=chord); 2D y is height. A 0.6 mm trailing edge keeps it printable.
function af_s(u) = 5*(0.2969*sqrt(u) - 0.1260*u - 0.3516*u*u + 0.2843*u*u*u - 0.1036*u*u*u*u) / 0.489;
module airfoil_2d(chord, thickness) {
    n = 28;
    te = 0.6;
    polygon(concat(
        [[chord, 0]],
        [for (i = [0:n]) let(u = (i/n) * (i/n))   // cosine-ish spacing: dense near the nose
            [chord*(1 - u), thickness*af_s(u) + te*u]],
        [[0, 0]]
    ));
}

// =========================================================
// BATTERY BAY (4 rounded walls, 2 lips per long wall, closed wire slot at nose end)
// =========================================================
module rounded_battery_bay() {
    translate([0, bay_center_y, 0])
    difference() {
        linear_extrude(height = bay_h)
            rounded_rect_2d(inner_w + 0.2, lipo_bay_l + 2*bay_wall, bay_r + 1.0);
        translate([0, 0, -0.1])
            linear_extrude(height = bay_h + 0.5)
                rounded_rect_2d(lipo_bay_w, lipo_bay_l, bay_r);
        // closed wire slot through nose-end wall (+Y)
        translate([-slot_w/2, lipo_bay_l/2 - 0.5, slot_z0])
            cube([slot_w, bay_wall + 1.0, slot_h]);
    }
}

module bay_lip(side, yc) {
    x0 = side * lipo_bay_w/2;
    // side = -1 (port): HOOK. 45 deg underside (prints without supports), tip close to cell top.
    // side = +1 (starboard): FLIPPED. Flat underside + 45 deg ramp on top so the cell edge
    //                        can be pressed down past it after hooking the port side first.
    pts = (side < 0)
        ? [[x0 + side*0.3, lip_z0],
           [x0,            lip_z0],
           [x0 - side*lip_ov, lip_z0 + lip_ov],
           [x0 - side*lip_ov, bay_h],
           [x0 + side*0.3, bay_h]]
        : [[x0 + side*0.3, lip_flat_z],
           [x0 - side*lip_ov, lip_flat_z],
           [x0 - side*lip_ov, lip_flat_z + 0.6],
           [x0 - side*(lip_ov - 1.0), bay_h],
           [x0 + side*0.3, bay_h]];
    translate([0, yc + lip_len/2, 0])
        rotate([90, 0, 0])
            linear_extrude(height = lip_len)
                polygon(pts);
}

// =========================================================
// XIAO POCKET: guides, rails, rear stops (front stop = nose wall)
// =========================================================
module xiao_pocket() {
    for (sx = [-1, 1]) {
        // side guides (taller than rails, hold board sideways)
        translate([sx * (xiao_w/2 + tol + 1.0) - 1.0, xiao_y, -0.1])
            cube([2.0, xiao_l, xiao_z + 2.0 + 0.1]);
        // rails (board rests here; centre stays open for solder joints + wires)
        translate([sx > 0 ? xiao_w/2 + tol - xiao_rail_w : -(xiao_w/2 + tol), xiao_y, -0.1])
            cube([xiao_rail_w, xiao_l, xiao_z + 0.1]);
        // front keeper tongue: hooks over the board's front corner (clear of BOOT/RESET and USB)
        translate([sx > 0 ? 7.0 : -8.7, nose_face - wall - 1.4, xiao_z + pcb_t + 0.15])
            cube([1.7, 1.6, 1.2]);
        // rear stop lugs: take USB insertion force, leave centre gap for battery wires
        translate([sx > 0 ? 5.5 : -9.25, bay_end_y - 0.1, -0.1])
            cube([3.75, (xiao_y - 0.3) - (bay_end_y - 0.1), 3.6]);
    }
}

module usb_tunnel_cut() {
    translate([0, xiao_y + xiao_l + 0.3, usb_cz - usb_plug_h/2])
        usbc_pill_cutout(w = usb_plug_w, h = usb_plug_h, depth = 6);
}

// =========================================================
// FUSELAGE SHAPING (rounded chines, tapered plan, softened side corners)
// =========================================================
chine_r   = 6.0;     // outer belly radius
taper_y   = 72.0;    // plan taper starts here (end of the roof cap)
nose_cx   = 8.0;     // nose circle centres (x = +/- this)
nose_r    = 6.0;
nose_cy   = nose_face - nose_r;
rear_r    = 3.0;     // rear vertical corner radius
side_r    = 2.5;     // side-profile corner softening

module section_outer_2d() {          // X-Z cross-section (extruded along Y)
    hull() {
        for (sx = [-1, 1]) translate([sx*(outer_w/2 - chine_r), -wall + chine_r]) circle(r = chine_r);
        translate([-outer_w/2, 4]) square([outer_w, 60]);
    }
}
module section_inner_2d() {
    ir = chine_r - wall;
    hull() {
        for (sx = [-1, 1]) translate([sx*(inner_w/2 - ir), ir]) circle(r = ir);
        translate([-inner_w/2, 4]) square([inner_w, 60]);
    }
}
module plan_outer_2d() {             // X-Y plan view
    hull() {
        for (sx = [-1, 1]) translate([sx*(outer_w/2 - rear_r), -wall + rear_r]) circle(r = rear_r);
        translate([-outer_w/2, 30]) square([outer_w, taper_y - 30]);
        for (sx = [-1, 1]) translate([sx*nose_cx, nose_cy]) circle(r = nose_r);
    }
}
module plan_inner_2d() { offset(r = -wall) plan_outer_2d(); }

module extrude_section(h = 140) {    // X-Z shape -> solid running along Y
    translate([0, 115, 0]) rotate([90, 0, 0]) linear_extrude(height = h) children();
}
module extrude_plan() {              // X-Y shape -> solid running along Z
    translate([0, 0, -5]) linear_extrude(height = 70) children();
}

module fuselage_side_smooth_2d() {
    union() {
        offset(r = side_r) offset(delta = -side_r) fuselage_side_2d();
        // keep the roof line crisp where the cap seats
        intersection() {
            fuselage_side_2d();
            translate([-wall - 1, 28]) square([wall + 1 + taper_y, 40]);
        }
    }
}

module shell_outer() {
    intersection() {
        translate([-outer_w/2, 0, 0]) rotate([90, 0, 90])
            linear_extrude(height = outer_w) fuselage_side_smooth_2d();
        extrude_section() section_outer_2d();
        extrude_plan() plan_outer_2d();
    }
}
module shell_inner() {
    intersection() {
        translate([-inner_w/2, 0, 0]) rotate([90, 0, 90])
            linear_extrude(height = inner_w)
                union() {
                    fuselage_inner_2d();
                    translate([0, inner_h - 10]) square([inner_l - 22, 15]);
                }
        extrude_section() section_inner_2d();
        extrude_plan() plan_inner_2d();
    }
}

// =========================================================
// FUSELAGE PROFILE
// =========================================================
module fuselage_side_2d() {
    polygon([
        [-wall, -wall],
        [nose_face - 1.5, -wall],        // small chin chamfer
        [nose_face, -0.5],
        [nose_face, 11],                 // flat vertical nose face (USB-C goes through here)
        [nose_face - 3.0, 17.5],         // upper cowling
        [inner_l - 12, 24],              // base of windshield
        [inner_l - 22, inner_h],         // top of windshield
        [-wall, inner_h]
    ]);
}

module fuselage_inner_2d() {
    offset(r = -wall) fuselage_side_2d();
}

// =========================================================
// PORT CONTROLS (unchanged from v3)
// =========================================================
module port_controls_add() {
    floor_t = 1.5;
    cradle = 2.0;
    translate([-outer_w/2, 0, ctrl_z_pos])
    rotate([90, 0, 90]) {
        bw = btn_w + 2*body_tol + 2*cradle;
        bl = btn_l + 2*body_tol + 2*cradle;
        translate([btn_y_pos - bw/2, -bl/2, 0])
            cube([bw, bl, btn_body_h + floor_t]);

        sl = sw_l + 2*body_tol + 2*cradle;
        sw = sw_w + 2*body_tol + 2*cradle;
        translate([sw_y_pos - sl/2, -sw/2, 0])
            cube([sl, sw, sw_h + floor_t]);
    }
}

module port_controls_cut() {
    floor_t = 1.5;
    translate([-outer_w/2, 0, ctrl_z_pos])
    rotate([90, 0, 90]) {
        translate([btn_y_pos - (btn_w/2 + body_tol), -(btn_l/2 + body_tol), -1.0])
            cube([btn_w + 2*body_tol, btn_l + 2*body_tol, btn_body_h + 1.0]);
        for (sx = [-1, 1])
            translate([btn_y_pos + sx*2.5 - 0.9, -(btn_l/2 + body_tol), btn_body_h - 0.1])
                cube([1.8, btn_l + 2*body_tol, floor_t + 1.0]);

        translate([sw_y_pos - (sw_l/2 + body_tol), -(sw_w/2 + body_tol), -1.0])
            cube([sw_l + 2*body_tol, sw_w + 2*body_tol, sw_h + 1.0]);
        translate([sw_y_pos - 5.5, -1.5, sw_h - 0.1])
            cube([11.0, 3.0, floor_t + 1.0]);
    }
}

// =========================================================
// LCD WINDOW with 45 deg outer chamfer on sides + bottom (top is covered by roof deck)
// =========================================================
module lcd_window_cut() {
    ww = lcd_active + 2*tol;
    z0 = lcd_active_z_off - tol;
    ch = lcd_chamfer;
    // straight part
    translate([-ww/2, -wall - 1, z0])
        cube([ww, wall + 2, inner_h]);
    // chamfer (45 deg): wide at outer face (y=-wall), narrow at y=-wall+ch
    hull() {
        translate([-(ww/2 + ch + 0.5), -wall - 0.5, z0 - ch - 0.5])
            cube([ww + 2*ch + 1.0, 0.01, inner_h + 10]);
        translate([-ww/2, -wall + ch, z0])
            cube([ww, 0.01, inner_h + 10]);
    }
}

// =========================================================
// MAIN FUSELAGE
// =========================================================
module main_fuselage() {
    difference() {
        union() {
            // Hollow shell (rounded / tapered)
            difference() {
                shell_outer();
                shell_inner();
            }

            // LCD guide channels (fused to side walls) + standoffs
            for (sx = [-1, 1]) {
                translate([sx > 0 ? lcd_pcb_w/2 + tol : -(inner_w/2 + 0.1), -0.1, 0])
                    cube([inner_w/2 + 0.1 - (lcd_pcb_w/2 + tol), lcd_pcb_back_y + 1.6, inner_h - 1]);
                translate([sx * (lcd_hole_dx/2), -0.1, lcd_hole_z_off])
                    rotate([-90, 0, 0])
                        cylinder(d = 5.0, h = lcd_pcb_back_y - 1.6 + 0.1);
            }

            rounded_battery_bay();
            for (sx = [-1, 1], dy = [-lip_dy, lip_dy])
                bay_lip(sx, bay_center_y + dy);

            xiao_pocket();
            port_controls_add();

            // Corner M2.5 bosses for roof cap
            for (sx = [-1, 1], sy = screw_ys) {
                translate([sx * screw_x, sy, inner_h - 8.0])
                    cylinder(d = 6.0, h = 8.0);
                // web fusing the boss into the side wall (y=60 bosses were floating in v3)
                translate([sx > 0 ? screw_x : -(inner_w/2 + 0.5), sy - 3.0, inner_h - 8.0])
                    cube([inner_w/2 + 0.5 - screw_x, 6.0, 8.0]);
            }
        }

        // --- cutouts ---
        lcd_window_cut();
        usb_tunnel_cut();
        port_controls_cut();

        // wire trench from battery slot to the BAT pads + solder pocket under the pads
        translate([-5.4, bay_end_y - 0.1, -1.0])
            cube([10.8, (xiao_y + xiao_l - 11.7) - (bay_end_y - 0.1), 1.1]);
        translate([-6.0, xiao_y + xiao_l - 11.7, -1.0])
            cube([12.0, 5.0, 1.1]);

        for (sx = [-1, 1])
            translate([sx * (lcd_hole_dx/2), -0.5, lcd_hole_z_off])
                rotate([-90, 0, 0])
                    cylinder(d = m25_tap_d, h = lcd_pcb_back_y);

        for (sx = [-1, 1], sy = screw_ys)
            translate([sx * screw_x, sy, inner_h - 4.5])
                cylinder(d = m25_tap_d, h = 5.0);
    }
}

// =========================================================
// ROOF CAP: 2 mm deck + airfoil carry-through (matches wing root exactly)
// =========================================================
module wing_carry_through() {
    translate([-outer_w/2, wing_y, inner_h + wall])
        rotate([90, 0, 90])
            linear_extrude(height = outer_w)
                airfoil_2d(wing_root_chord, wing_t);
}

module roof_cap() {
    roof_start_y = -wall - 3.3;      // 3.3 mm rear sunhood overhang
    roof_end_y   = inner_l - 22;     // 67

    difference() {
        union() {
            hull() {
                for (sx = [-1, 1])
                    translate([sx*(outer_w/2 - 4), roof_start_y + 4, inner_h])
                        cylinder(r = 4, h = wall);
                translate([-outer_w/2, roof_end_y - 0.01, inner_h])
                    cube([outer_w, 0.01, wall]);
            }
            wing_carry_through();

            // MPU standoffs under deck
            for (sx = [-1, 1], sy = [-1, 1])
                translate([sx * (mpu_hole_dx/2),
                           mpu_center_y + sy * (mpu_hole_dy/2),
                           inner_h - mpu_standoff_h])
                    cylinder(d = 5.0, h = mpu_standoff_h + 0.1);
        }

        // Spar through-slot (also cuts 0.35 mm into the deck so the flat-bottom tongue fits)
        translate([-outer_w/2 - 1,
                   wing_y + spar_u0 - tol,
                   inner_h + wall - tol])
            cube([outer_w + 2, spar_w + 2*tol, spar_h + 2*tol]);

        // MPU tap holes
        for (sx = [-1, 1], sy = [-1, 1])
            translate([sx * (mpu_hole_dx/2),
                       mpu_center_y + sy * (mpu_hole_dy/2),
                       inner_h - mpu_standoff_h - 0.5])
                cylinder(d = m25_tap_d, h = mpu_standoff_h + 1.0);

        // Screw clearance holes through the 2 mm deck
        for (sx = [-1, 1], sy = screw_ys)
            translate([sx * screw_x, sy, inner_h - 0.5])
                cylinder(d = m25_clear_d, h = wall + 1.0);

        // Counterbores (head wells) through the airfoil carry-through for the y=60 pair
        for (sx = [-1, 1])
            translate([sx * screw_x, 60, inner_h + wall])
                cylinder(d = 5.0, h = wing_t + 2);
    }
}

// =========================================================
// WINGS (flat-bottomed incl. tongue -> print lying flat on the bottom face)
// =========================================================
module single_wing(side = 1) {
    wing_z_base = inner_h + wall;
    tip_off = (wing_root_chord - wing_tip_chord) * 0.7;  // leading edge stays nearly straight
    cap_chord = wing_tip_chord * 0.7;
    cap_t = wing_t * 0.7 * 0.5;
    mirror([side == -1 ? 1 : 0, 0, 0]) {
        translate([outer_w/2, wing_y, wing_z_base]) {
            // constant-chord inner panel
            rotate([90, 0, 90])
                linear_extrude(height = wing_half_span * 0.5)
                    airfoil_2d(wing_root_chord, wing_t);

            // tapered outer panel
            hull() {
                translate([wing_half_span * 0.5, 0, 0])
                    rotate([90, 0, 90])
                        linear_extrude(height = 0.1)
                            airfoil_2d(wing_root_chord, wing_t);
                translate([wing_half_span - 4.0, tip_off, 0])
                    rotate([90, 0, 90])
                        linear_extrude(height = 0.1)
                            airfoil_2d(wing_tip_chord, wing_t * 0.7);
            }

            // rounded tip cap
            hull() {
                translate([wing_half_span - 4.0, tip_off, 0])
                    rotate([90, 0, 90])
                        linear_extrude(height = 0.1)
                            airfoil_2d(wing_tip_chord, wing_t * 0.7);
                translate([wing_half_span - 0.1, tip_off + (wing_tip_chord - cap_chord) * 0.6, 0])
                    rotate([90, 0, 90])
                        linear_extrude(height = 0.1)
                            airfoil_2d(cap_chord, cap_t);
            }

            // spar tongue, bottom flush with wing bottom
            translate([-spar_insert, spar_u0, 0])
                cube([spar_insert + 2.0, spar_w, spar_h]);
        }
    }
}

// =========================================================
// GHOST ELECTRONICS (preview only)
// =========================================================
module ghost_electronics() {
    translate([0, lcd_pcb_back_y, 0]) rotate([90, 0, 0]) {
        color("DarkSlateGray", 0.5) translate([-lcd_pcb_w/2, 0, 0]) cube([lcd_pcb_w, lcd_pcb_l, 1.6]);
        color("Cyan", 0.6) translate([-lcd_active/2, lcd_active_z_off, lcd_total_t]) cube([lcd_active, lcd_active, 0.5]);
        color("Gold", 0.8) translate([-8.89, 0.23, -lcd_pin_keepout]) cube([17.78, 2.54, lcd_pin_keepout]);
    }
    color("Orange", 0.6)
        translate([-lipo_w/2, lipo_bay_y + lipo_tol, tape_t])
            cube([lipo_w, lipo_l, lipo_h]);
    color("SteelBlue", 0.8)
        translate([-xiao_w/2, xiao_y, xiao_z])
            cube([xiao_w, xiao_l, xiao_h]);
    color("MediumSeaGreen", 0.7)
        translate([-mpu_w/2, mpu_center_y - mpu_l/2, inner_h - mpu_standoff_h - 1.6])
            cube([mpu_w, mpu_l, 1.6]);
}

// =========================================================
// RENDER
// =========================================================
if (mode == "preview") {
    color("WhiteSmoke", 0.85) main_fuselage();
    color("LightSteelBlue", 0.85) roof_cap();
    color("White", 0.9) single_wing(1);
    color("White", 0.9) single_wing(-1);
    ghost_electronics();
} else if (mode == "export_fuselage") {
    main_fuselage();
} else if (mode == "export_roof_cap") {
    // right-side up: MPU standoff tips on the bed, curved roof/airfoil faces up (no support
    // on the visible surfaces). Only the 3 mm gap under the deck needs support.
    translate([0, 0, -(inner_h - mpu_standoff_h)])
        roof_cap();
} else if (mode == "export_wing_right") {
    translate([-outer_w/2, -wing_y, -(inner_h + wall)])
        single_wing(1);
} else if (mode == "export_wing_left") {
    translate([outer_w/2, -wing_y, -(inner_h + wall)])
        single_wing(-1);
}

// =========================================================
// ASSUMPTIONS
// [A1] LCD chamfer 1.5 mm on sides/bottom of the rear window.
// [A2] LiPo leads leave the nose-end edge, centred, within a 10 mm wide slot; lead length >= 25 mm.
// [A3] USB cable plug overmould <= 12 x 6.5 mm (measure yours; typical 10-12 x 5-7).
// [A4] USB-C bottom is 1.4 mm above the PCB bottom (measured); receptacle height 3.26 mm is a typical-part ASSUMPTION - verify.
// [A5] XIAO battery pads sit in the open centre (13 mm wide) between the rails - verify with the real board.
// [A7] Double-sided tape 1.5 mm under the LiPo (set tape_t; lips/bay/slot follow).
// [A6] 36 mm LiPo length includes any protection board / tape at the lead end.
// =========================================================