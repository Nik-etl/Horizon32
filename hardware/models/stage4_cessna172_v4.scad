// v12.2
// "preview" | "export_fuselage" | "export_roof_cap" | "export_wing_left" | "export_wing_right"
// | "export_mpu_spacers" | "export_screw_plugs" | "export_fit_coupons"
mode = "export_fuselage";
$fn = (mode == "preview") ? 32 : 64;

// --- MASTER DIMENSIONS & TOLERANCES ---
wall = 2.0;
tol = 0.35;
body_tol = 0.25;       // was 0.15: printed pockets came out ~0.2-0.3 undersize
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
lcd_pcb_t = 1.6;                      // PCB thickness (assumed)
lcd_glass_proud = 3.5;                // glass front above the PCB front face (measured)
lcd_glass_w = 26.16;                  // from the LCD drawing
lcd_glass_h = 29.22;                  // from the drawing; its bottom 4.49 mm is the black non-display strip
lcd_glass_z0 = 11.80;                 // drawing: glass bottom 11.80 above PCB bottom = 16.29 (display) - 4.49 (strip). Top = 41.02 < PCB 41.24 < roof 41.6
glass_clear = 0.25;                   // window clearance per side
lcd_pcb_front_y = -wall + lcd_glass_proud;   // 1.5 -> glass front is flush with the outer rear face
lcd_pcb_back_y = lcd_pcb_front_y + lcd_pcb_t; // 3.1
lcd_chamfer = 0.0;                    // glass is flush now - no chamfer

// --- 2. LiPo (29 x 36 x 4.8) ---
lipo_w = 29.0;
lipo_l = 36.0;
lipo_h = 4.8;
lipo_tol = 0.4;
lipo_bay_y = 26.9;     // FIXED (was derived from the LCD): keeps the whole layout; wire gap behind the pins is now 2.8 mm bigger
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
bay_h = lip_flat_z + 1.6;   // ramp: 0.8 tip + 0.8 rise      // wall top = ramp finishes at 45 deg (8.3 mm with default tape)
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
landing = 2.5;                                 // flat wall-top landing before the windshield slope starts
usb_plug_w = 12.0;                             // [A3]
usb_plug_h = 6.5;
usb_protrude = 1.527;                          // mouth past PCB edge (measured; datasheet 1.80 less 0.273 offset)
usb_gap = 0.4;                                 // board edge -> inner nose wall
nose_face = xiao_y + xiao_l + usb_gap + wall;  // outer flat nose face, ~90.1
usb_conn_bottom = 1.4;                         // measured: USB-C bottom above PCB bottom
usb_conn_h = 3.16;                             // measured from the XIAO STEP model (shell bottom -> top)
pcb_t = 1.25;                                  // measured PCB thickness
keeper_gap = 0.30;                             // air between PCB top and keeper tongue (sag allowance)
usb_cz = xiao_z + usb_conn_bottom + usb_conn_h/2;   // = 4.48

// --- 4. MPU-6050 ---
mpu_l = 25.5;
mpu_w = 17.9;
mpu_hole_dx = 13.1;       // user-corrected
mpu_hole_dy = 20.5;
mpu_standoff_h = 1.5;       // half size (user)
mpu_center_y = 48.5;     // holes at y 38.25 / 58.75 - both clear of the spar slot (43.65..56.35)
spacer_d = 5.0;
mpu_tap_depth = 3.5;     // M2.5 x 6 only: 6 - 1.6 PCB - 1.5 spacer = 2.9 mm thread + 0.6 mm slack;
                         // >= 3.5 mm plastic left above the holes. (M2.5 x 4 would give only 0.9 mm - don't.)
mpu_tap_d = 2.35;        // printed holes shrink; 2.2 was too tight     // blind tap hole into the roof cap. M2.5 x 8: 8 - 1.6 PCB - 3.0 spacer
                         // = 3.4 mm thread; >= 3.0 mm plastic left above the front pair.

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
cap_fit = 0.15;                // clearance per side between cap grooves and wall-top ridges (tune after a coupon print)
ridge_w = 0.8;  ridge_h = 0.9;  ridge_x0 = 16.2;     // ridge sits on the 2 mm wall (x 16..18), inside half
ridge_y0 = 3.0; ridge_y1 = 66.0;                     // side ridge extent
xridge_y0 = 67.2;                                    // cross ridge on the windshield landing (y 67.2 .. 68.0)
groove_depth = ridge_h + 0.25;                       // deck is 2.0, leaves 0.85
cb_d = 5.2;                    // screw head well / divot diameter (pan head ~4.6-5.0)
cb_depth = 1.0;                // divot depth in the 2 mm deck (y=10 pair)
head_h = 1.8;                  // screw head height (assumed)
plug_clear = 0.2;              // radial clearance of the flush plugs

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

// Circle with a 45 deg "roof" pointing down, cut off at the circle's bottom, so it never
// extends past the original cylinder (no new clash risk) and has no underside steeper than 45 deg
// except a ~2 mm flat at the very bottom.
module teardrop_2d(r) {
    intersection() {
        hull() {
            circle(r = r);
            polygon([[-r/sqrt(2), -r/sqrt(2)], [r/sqrt(2), -r/sqrt(2)], [0, -r*sqrt(2)]]);
        }
        square([2*r, 2*r], center = true);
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
           [x0 - side*lip_ov, lip_flat_z + 0.8],
           [x0 - side*(lip_ov - 0.8), bay_h],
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
        translate([sx > 0 ? 7.0 : -8.7, nose_face - wall - 1.4, xiao_z + pcb_t + keeper_gap])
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
        // 45 deg bed chamfer, tangent to the chine at its 45 deg point -> no steep overhang at the bed
        hw = outer_w/2 - chine_r*(2 - sqrt(2));   // 14.49 mm
        translate([-hw, -wall]) square([2*hw, 0.01]);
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
// Cavity may not rise above this line. Sloped part = inner face of the windshield wall (60 deg),
// continued down to z = 9; from there to the nose wall the ceiling is a short (~5 mm) flat bridge.
module printable_ceiling_2d() {   // (y, z) plane
    z_end = 9.0;
    y0 = inner_l - 22 + landing;  y1 = inner_l - 12 + landing;      // windshield top / base (y)
    z0 = inner_h;                 z1 = 24;                           // windshield top / base (z)
    dy = y1 - y0;  dz = z0 - z1;  L = sqrt(dy*dy + dz*dz);
    py = y0 - wall*dz/L;  pz = z0 - wall*dy/L;                       // inner face of the windshield wall
    y_end = py + (pz - z_end) * dy / dz;
    polygon([[-10, -10], [120, -10], [120, z_end], [y_end, z_end], [py, pz], [py, 70], [-10, 70]]);
}
module shell_inner() {
    intersection() {
        translate([-60, 0, 0]) rotate([90, 0, 90]) linear_extrude(height = 120) printable_ceiling_2d();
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
        [inner_l - 12 + landing, 24],    // base of windshield
        [inner_l - 22 + landing, inner_h], // top of windshield (flat landing y = 67 .. 69.5)
        [-wall, inner_h]
    ]);
}

module fuselage_inner_2d() {
    offset(r = -wall) fuselage_side_2d();
}

// =========================================================
// PORT CONTROLS (unchanged from v3)
// =========================================================
// 45 deg wedge under a wall-mounted housing (port wall, x = -inner_w/2), so it prints unsupported
module housing_wedge(y0, len, zb, xend) {
    translate([0, y0 + len, 0]) rotate([90, 0, 0]) linear_extrude(height = len)
        polygon([[-inner_w/2 - 0.5, zb + 0.01], [xend, zb + 0.01], [-inner_w/2 - 0.5, zb - (xend + inner_w/2 + 0.5)]]);
}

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
    // gussets (world coordinates)
    bl_ = btn_l + 2*body_tol + 2*cradle;  bw_ = btn_w + 2*body_tol + 2*cradle;
    sl_ = sw_l + 2*body_tol + 2*cradle;   sw_ = sw_w + 2*body_tol + 2*cradle;
    housing_wedge(btn_y_pos - bw_/2, bw_, ctrl_z_pos - bl_/2, -outer_w/2 + btn_body_h + 1.5);
    housing_wedge(sw_y_pos - sl_/2, sl_, ctrl_z_pos - sw_/2, -outer_w/2 + sw_h + 1.5);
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
    ww = lcd_glass_w + 2*glass_clear;
    z0 = lcd_glass_z0 - glass_clear;
    ch = lcd_chamfer;
    translate([-ww/2, -wall - 1, z0])
        cube([ww, wall + 2, inner_h]);
    if (ch > 0)
        hull() {
            translate([-(ww/2 + ch + 0.5), -wall - 0.5, z0 - ch - 0.5])
                cube([ww + 2*ch + 1.0, 0.01, inner_h + 10]);
            translate([-ww/2, -wall + ch, z0])
                cube([ww, 0.01, inner_h + 10]);
        }
    // relief in the wall's inner face for the solder joints standing 1.5 mm proud of the PCB (header pins)
    translate([-9.7, -0.6, -0.1]) cube([19.4, 0.7, 3.7]);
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
                translate([sx * (lcd_hole_dx/2), -0.1 + (lcd_pcb_back_y - 1.6 + 0.1), lcd_hole_z_off])
                    rotate([90, 0, 0])
                        linear_extrude(height = lcd_pcb_back_y - 1.6 + 0.1)
                            teardrop_2d(2.5);
            }

            rounded_battery_bay();
            for (sx = [-1, 1], dy = [-lip_dy, lip_dy])
                bay_lip(sx, bay_center_y + dy);

            xiao_pocket();
            port_controls_add();

            // registration ridges on the wall tops (cap grooves mate with these)
            for (sx = [-1, 1])
                translate([sx > 0 ? ridge_x0 : -(ridge_x0 + ridge_w), ridge_y0, inner_h - 0.1])
                    cube([ridge_w, ridge_y1 - ridge_y0, ridge_h + 0.1]);
            translate([-(inner_w/2 - 0.2), xridge_y0, inner_h - 0.1])
                cube([inner_w - 0.4, ridge_w, ridge_h + 0.1]);

            // Corner M2.5 bosses for roof cap
            for (sx = [-1, 1], sy = screw_ys) {
                translate([sx * screw_x, sy, inner_h - 8.0])
                    cylinder(d = 6.0, h = 8.0);
                // web fusing the boss into the side wall (y=60 bosses were floating in v3)
                translate([sx > 0 ? screw_x : -(inner_w/2 + 0.5), sy - 3.0, inner_h - 8.0])
                    cube([inner_w/2 + 0.5 - screw_x, 6.0, 8.0]);
                // 45 deg gusset under the boss/web
                translate([0, sy + 3.0, 0]) rotate([90, 0, 0]) linear_extrude(height = 6.0)
                    polygon(sx > 0
                        ? [[inner_w/2 + 0.5, inner_h - 8.0 + 0.01], [screw_x - 3.0, inner_h - 8.0 + 0.01], [inner_w/2 + 0.5, inner_h - 8.0 - (inner_w/2 + 0.5 - screw_x + 3.0)]]
                        : [[-inner_w/2 - 0.5, inner_h - 8.0 + 0.01], [-screw_x + 3.0, inner_h - 8.0 + 0.01], [-inner_w/2 - 0.5, inner_h - 8.0 - (inner_w/2 + 0.5 - screw_x + 3.0)]]);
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
            translate([sx * (lcd_hole_dx/2), -1.0, lcd_hole_z_off])      // blind: leaves 1.0 mm on the outside
                rotate([-90, 0, 0])
                    cylinder(d = m25_tap_d, h = lcd_pcb_front_y + 1.0 + 0.5);

        for (sx = [-1, 1], sy = screw_ys)
            translate([sx * screw_x, sy, inner_h - 5.6])      // deep enough for the recessed y=10 pair
                cylinder(d = m25_tap_d, h = 6.0);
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
    roof_end_y   = inner_l - 22 + landing;   // 69.5 = windshield top edge
    ws_shift     = wall * 10 / 17.6;         // keeps the cap's front face in the windshield's plane

    difference() {
        union() {
            hull() {
                for (sx = [-1, 1])
                    translate([sx*(outer_w/2 - 4), roof_start_y + 4, inner_h])
                        cylinder(r = 4, h = wall);
                translate([-outer_w/2, roof_end_y - 0.01, inner_h])
                    cube([outer_w, 0.01, 0.01]);
                translate([-outer_w/2, roof_end_y - ws_shift - 0.01, inner_h + wall - 0.01])
                    cube([outer_w, 0.01, 0.01]);
            }
            wing_carry_through();
        }

        // registration grooves (mate with the wall-top ridges)
        for (sx = [-1, 1])
            translate([(sx > 0 ? ridge_x0 : -(ridge_x0 + ridge_w)) - cap_fit, ridge_y0 - cap_fit, inner_h - 0.1])
                cube([ridge_w + 2*cap_fit, ridge_y1 - ridge_y0 + 2*cap_fit, groove_depth + 0.1]);
        translate([-(inner_w/2 - 0.2) - cap_fit, xridge_y0 - cap_fit, inner_h - 0.1])
            cube([inner_w - 0.4 + 2*cap_fit, ridge_w + 2*cap_fit, groove_depth + 0.1]);

        // Spar through-slot (also cuts 0.35 mm into the deck so the flat-bottom tongue fits)
        translate([-outer_w/2 - 1,
                   wing_y + spar_u0 - tol,
                   inner_h + wall - tol])
            cube([outer_w + 2, spar_w + 2*tol, spar_h + 2*tol]);

        // MPU tap holes (blind, from the deck underside up into the airfoil carry-through)
        for (sx = [-1, 1], sy = [-1, 1])
            translate([sx * (mpu_hole_dx/2),
                       mpu_center_y + sy * (mpu_hole_dy/2),
                       inner_h - 0.5])
                cylinder(d = mpu_tap_d, h = mpu_tap_depth + 0.5);

        // Screw clearance holes through the 2 mm deck
        for (sx = [-1, 1], sy = screw_ys)
            translate([sx * screw_x, sy, inner_h - 0.5])
                cylinder(d = m25_clear_d, h = wall + 1.0);

        // Counterbores (head wells) through the airfoil carry-through for the y=60 pair
        for (sx = [-1, 1])
            translate([sx * screw_x, 60, inner_h + wall])
                cylinder(d = cb_d, h = wing_t + 2);
        // Divots on the deck for the y=10 pair: head sits cb_depth below the top surface
        for (sx = [-1, 1])
            translate([sx * screw_x, 10, inner_h + wall - cb_depth])
                cylinder(d = cb_d, h = cb_depth + 1);
    }
}

// =========================================================
// FLUSH PLUG for the y=60 screw wells: top follows the airfoil exactly (intersect with the carry-through).
// Print upright, flat bottom down. Glue / light press fit. Sits above the screw head.
// =========================================================
module screw_plug(sx = 1) {
    intersection() {
        translate([sx * screw_x, 60, inner_h + wall + head_h + 0.3])
            cylinder(d = cb_d - plug_clear, h = wing_t + 2);
        wing_carry_through();
    }
}

// =========================================================
// MPU SPACER: plain tube, M2.5 clearance hole (print 4 + spares, standing upright)
// =========================================================
module mpu_spacer() {
    difference() {
        cylinder(d = spacer_d, h = mpu_standoff_h);
        translate([0, 0, -0.1])
            cylinder(d = m25_clear_d, h = mpu_standoff_h + 0.2);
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
        color("DarkSlateGray", 0.5) translate([-lcd_pcb_w/2, 6.10, 0]) cube([lcd_pcb_w, lcd_pcb_l - 6.10, lcd_pcb_t]);
        color("DarkSlateGray", 0.5) translate([-10.6, 0, 0]) cube([21.2, 6.11, lcd_pcb_t]);   // lower tab
        color("Cyan", 0.6) translate([-lcd_glass_w/2, lcd_glass_z0, lcd_pcb_t]) cube([lcd_glass_w, lcd_glass_h, lcd_glass_proud]);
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
    color("LightSteelBlue", 0.85)
        for (sx = [-1, 1], sy = [-1, 1])
            translate([sx * (mpu_hole_dx/2), mpu_center_y + sy * (mpu_hole_dy/2), inner_h - mpu_standoff_h])
                mpu_spacer();
    color("White", 0.9) for (sx = [-1, 1]) screw_plug(sx);
    ghost_electronics();
} else if (mode == "export_fuselage") {
    translate([0, 0, wall])        // belly at z = 0
        main_fuselage();
} else if (mode == "export_roof_cap") {
    // deck-down: flat deck underside on the bed, airfoil carry-through up. No supports.
    translate([0, 0, -inner_h])
        roof_cap();
} else if (mode == "export_fit_coupons") {
    // slice of the fuselage (y 50..72, z >= 30) and the matching slice of the cap, side by side
    translate([0, 0, -30]) intersection() { main_fuselage(); translate([-20, 50, 30]) cube([40, 22, 20]); }
    translate([45, 0, -inner_h])
        intersection() { roof_cap(); translate([-20, 50, inner_h - 1]) cube([40, 22, 20]); }
} else if (mode == "export_screw_plugs") {
    for (i = [0:1])
        translate([i * 8, 0, -(inner_h + wall + head_h + 0.3)])
            screw_plug(1);
} else if (mode == "export_mpu_spacers") {
    // 4 + 2 spares
    for (i = [0:5])
        translate([(i % 3) * 9, floor(i / 3) * 9, 0])
            mpu_spacer();
} else if (mode == "export_wing_right") {
    translate([-outer_w/2, -wing_y, -(inner_h + wall)])
        single_wing(1);
} else if (mode == "export_wing_left") {
    translate([outer_w/2, -wing_y, -(inner_h + wall)])
        single_wing(-1);
}

// =========================================================
// ASSUMPTIONS
// [A1] LCD glass flush with the outer rear face; LCD screws are M2.5 x 4 (NOT 6: a 6 mm screw would poke out of the rear).
// [A2] LiPo leads leave the nose-end edge, centred, within a 10 mm wide slot; lead length >= 25 mm.
// [A3] USB cable plug overmould <= 12 x 6.5 mm (measure yours; typical 10-12 x 5-7).
// [A4] RESOLVED: USB-C bottom 1.4 mm above PCB bottom, shell height 3.16 mm, centred on the PCB
//      (8.96 mm wide, 4.42 mm from each board edge) - all from the XIAO STEP model.
// [A5] XIAO battery pads sit in the open centre (13 mm wide) between the rails - verify with the real board.
// [A7] Double-sided tape 1.5 mm under the LiPo (set tape_t; lips/bay/slot follow).
// [A6] 36 mm LiPo length includes any protection board / tape at the lead end.
// =========================================================

// =========================================================
// PRINT NOTES (v12)  - all parts are intended to print WITHOUT supports.
// Fuselage: belly down. Remaining overhangs all bridge or are tiny: 10 mm lead-slot roof,
//   USB opening roof (rounded), switch/button pocket roofs (14.3 mm bridge), ~5 mm flat nose
//   ceiling at z = 9, 1.2-1.6 mm tongues/lips, ~2 mm flat under each LCD standoff.
// Roof cap: deck-down. Only the 12.7 mm spar-slot roof bridges.
// MPU spacers (1.5 mm): upright. Assembly: M2.5 x 6 screw from below through MPU hole + spacer into the
//   roof cap (2.9 mm thread). Do NOT use M2.5 x 4 (0.9 mm thread).
// Wings: flat, no support.
// =========================================================