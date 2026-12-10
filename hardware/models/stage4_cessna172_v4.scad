// STAGE 4 v4: Cessna 172 electronics enclosure
// Coordinate system: X = wingspan, Y = rear to nose, Z = floor to roof.
// The roof is removable and the wings print separately without supports.
$fn = 48;

mode = "export_fuselage";

// Master envelope and fastener fit.
wall = 2.0;
tol = 0.35;
body_tol = 0.15;
m25_tap_d = 2.2;
m25_clear_d = 2.8;
inner_w = 32.0;
inner_h = 41.6;
outer_w = inner_w + 2 * wall;

// LCD.
lcd_pcb_w = 26.60;
lcd_pcb_l = 41.24;
lcd_total_t = 5.50;
lcd_pin_keepout = 11.0;
lcd_wire_gap = 10.0;
lcd_hole_dx = 21.20;
lcd_hole_z_off = 8.40;
lcd_active = 23.40;
lcd_active_z_off = 16.29;
lcd_pcb_back_y = 0.4 + lcd_total_t;

// LiPo and floor bay.
lipo_w = 29.0;
lipo_l = 36.0;
lipo_h = 4.8;
lipo_tol = 0.4;
lipo_foam_gap = 1.5;
lipo_bay_y = lcd_pcb_back_y + lcd_pin_keepout + lcd_wire_gap;
lipo_bay_l = lipo_l + 2 * lipo_tol;
lipo_bay_w = lipo_w + 2 * lipo_tol;

// XIAO.
xiao_w = 17.8;
xiao_l = 21.0;
xiao_h = 5.0;
xiao_y = lipo_bay_y + lipo_bay_l + 3.0;
// Round the calculated nose length to the intended 89 mm envelope. OpenSCAD
// can retain a tiny binary floating-point error in the preceding sums.
inner_l = max(89.0, xiao_y + xiao_l + 1.3);

// MPU-6050.
mpu_l = 25.5;
mpu_w = 17.9;
mpu_hole_dx = 12.1;
mpu_hole_dy = 20.5;
mpu_standoff_h = 3.0;
mpu_center_y = 45.0;

// Port controls. The component body sits in an outside cradle; only the
// actuator/knob and pin slots pass through the fuselage wall.
btn_w = 6.0;
btn_l = 6.0;
btn_body_h = 2.75;
btn_act_d = 3.5;
sw_l = 14.0;
sw_w = 7.5;
sw_h = 8.0;
sw_slot_l = 6.0;
sw_slot_w = 3.0;
sw_y_pos = 38.0;
btn_y_pos = 54.0;
ctrl_z_pos = 22.0;

// Wings.
wingspan = 150.0;
wing_half_span = (wingspan - outer_w) / 2;
wing_root_chord = 38.0;
wing_tip_chord = 24.0;
wing_t = 7.0;
wing_y = 26.0;
spar_w = 14.0;
spar_h = 4.0;
spar_insert = 15.0;

assert(inner_l + 0.001 >= 89.0);
assert(lipo_bay_y + lipo_bay_l < xiao_y);
assert(wing_half_span > spar_insert);

module usbc_pill_cutout(w = 10.0, h = 4.5, depth = 14.0) {
    r = h / 2;
    hull() {
        for (sx = [-1, 1])
            translate([sx * (w / 2 - r), 0, r])
                rotate([-90, 0, 0]) cylinder(r = r, h = depth);
    }
}

module rounded_rect_2d(w, l, r) {
    hull() {
        for (sx = [-1, 1], sy = [-1, 1])
            translate([sx * (w / 2 - r), sy * (l / 2 - r)]) circle(r = r);
    }
}

module rounded_battery_bay() {
    bay_h = 6.0;
    bay_r = 2.5;
    // The 32 mm fuselage leaves 1.1 mm side walls around the 29.8 mm cavity.
    // Deriving this value prevents the nominal wall thickness from being false.
    bay_wall = (inner_w - lipo_bay_w) / 2;
    outer_bay_w = lipo_bay_w + 2 * bay_wall;
    center_y = lipo_bay_y + lipo_bay_l / 2;

    assert(bay_wall >= 0.8);
    translate([0, center_y, 0])
        difference() {
            linear_extrude(height = bay_h)
                rounded_rect_2d(outer_bay_w, lipo_bay_l + 2 * bay_wall, bay_r + 1.0);
            translate([0, 0, -0.1])
                linear_extrude(height = bay_h + 0.5)
                    rounded_rect_2d(lipo_bay_w, lipo_bay_l, bay_r);
            // Front wire exit toward the XIAO.
            translate([0, lipo_bay_l / 2 - 0.5, 2.0])
                usbc_pill_cutout(w = 8.0, h = 4.5, depth = bay_wall + 2.0);
            // Two transverse slots cut only through the side walls.
            for (sy = [-8, 8])
                translate([-outer_bay_w / 2 - 1, sy - 2.5, 1.0])
                    cube([outer_bay_w + 2, 5.0, 2.0]);
        }
}

module fuselage_side_2d() {
    polygon([
        [-wall, -wall], [inner_l + 2, -wall], [inner_l + 8, 4],
        [inner_l + 9, 15], [inner_l + 4, 22], [inner_l - 12, 24],
        [inner_l - 22, inner_h], [-wall, inner_h]
    ]);
}

module fuselage_inner_2d() {
    offset(r = -wall) fuselage_side_2d();
}

module port_controls_add() {
    surface_x = -outer_w / 2;
    cradle = 1.5;
    // Retaining frames are on the inside face of the port wall. The outside
    // remains flush; the controls are inserted into the recessed openings.
    translate([surface_x + wall - 0.1, btn_y_pos - (btn_w / 2 + body_tol + cradle), ctrl_z_pos - (btn_l / 2 + body_tol + cradle)])
        difference() {
            cube([cradle + 0.2, btn_w + 2 * body_tol + 2 * cradle, btn_l + 2 * body_tol + 2 * cradle]);
            translate([-0.1, cradle, cradle])
                cube([cradle + 0.4, btn_w + 2 * body_tol, btn_l + 2 * body_tol]);
        }
    translate([surface_x + wall - 0.1, sw_y_pos - (sw_l / 2 + body_tol + cradle), ctrl_z_pos - (sw_w / 2 + body_tol + cradle)])
        difference() {
            cube([cradle + 0.2, sw_l + 2 * body_tol + 2 * cradle, sw_w + 2 * body_tol + 2 * cradle]);
            translate([-0.1, cradle, cradle])
                cube([cradle + 0.4, sw_l + 2 * body_tol, sw_w + 2 * body_tol]);
        }
}

module port_controls_cut() {
    surface_x = -outer_w / 2;
    // Recess pockets enter from the port side through the wall. Their depth
    // is limited to the wall plus clearance so the interior frame remains.
    translate([surface_x - 0.1, btn_y_pos - (btn_w / 2 + body_tol), ctrl_z_pos - (btn_l / 2 + body_tol)])
        cube([wall + 0.4, btn_w + 2 * body_tol, btn_l + 2 * body_tol]);
    translate([surface_x - 0.1, sw_y_pos - (sw_l / 2 + body_tol), ctrl_z_pos - (sw_w / 2 + body_tol)])
        cube([wall + 0.4, sw_l + 2 * body_tol, sw_w + 2 * body_tol]);
    // Actuator and knob clearances are centered in the recessed pockets.
    translate([surface_x - 0.2, btn_y_pos, ctrl_z_pos])
        rotate([0, 90, 0]) cylinder(d = btn_act_d + 2 * body_tol, h = wall + 0.6);
    for (dy = [-2.5, 2.5])
        translate([surface_x - 1, btn_y_pos + dy - 0.9, ctrl_z_pos - btn_l / 2 - body_tol])
            cube([wall + 2, 1.8, btn_l + 2 * body_tol]);

    translate([surface_x - 0.2, sw_y_pos - sw_slot_l / 2 - body_tol, ctrl_z_pos - sw_slot_w / 2 - body_tol])
        cube([wall + 0.6, sw_slot_l + 2 * body_tol, sw_slot_w + 2 * body_tol]);
    translate([surface_x - 1, sw_y_pos - 5.5, ctrl_z_pos + sw_w / 2 - 0.5])
        cube([wall + 2, 11.0, 1.5]);
}

module main_fuselage() {
    difference() {
        union() {
            difference() {
                translate([-outer_w / 2, 0, 0])
                    rotate([90, 0, 90]) linear_extrude(height = outer_w) fuselage_side_2d();
                translate([-inner_w / 2, 0, 0])
                    rotate([90, 0, 90]) linear_extrude(height = inner_w)
                        union() {
                            fuselage_inner_2d();
                            translate([0, inner_h - 10]) square([inner_l - 22, 15]);
                        }
            }

            for (sx = [-1, 1]) {
                translate([sx * (lcd_pcb_w / 2 + tol + 1.0) - 1.0, 0, 0])
                    cube([2.0, lcd_pcb_back_y + 1.5, inner_h - 1]);
                translate([sx * lcd_hole_dx / 2, 0, lcd_hole_z_off])
                    rotate([-90, 0, 0]) cylinder(d = 5.0, h = lcd_pcb_back_y - 1.6);
            }
            rounded_battery_bay();
            for (sx = [-1, 1])
                translate([sx * (xiao_w / 2 + tol + 1.0) - 1.0, xiao_y, 0])
                    cube([2.0, xiao_l, 3.0]);
            port_controls_add();
            for (sx = [-1, 1], sy = [10, inner_l - 26])
                translate([sx * (inner_w / 2 - 3.0), sy, inner_h - 8.0])
                    cylinder(d = 6.0, h = 8.0);
        }

        // LCD window retains a top and bottom bezel instead of opening the
        // complete rear wall to the roof.
        translate([-(lcd_active / 2 + tol), -wall - 1, lcd_active_z_off - tol])
            cube([lcd_active + 2 * tol, wall + 2, lcd_active + 2 * tol]);
        translate([0, inner_l - 1, 0.6]) usbc_pill_cutout();
        port_controls_cut();
        for (sx = [-1, 1])
            translate([sx * lcd_hole_dx / 2, -0.5, lcd_hole_z_off])
                rotate([-90, 0, 0]) cylinder(d = m25_tap_d, h = lcd_pcb_back_y);
        for (sx = [-1, 1], sy = [10, inner_l - 26])
            translate([sx * (inner_w / 2 - 3.0), sy, inner_h - 4.5])
                cylinder(d = m25_tap_d, h = 5.0);
    }
}

module roof_cap() {
    roof_start_y = -wall - 3.3;
    roof_end_y = inner_l - 22;
    wing_box_h = wing_t + 1.5;
    difference() {
        union() {
            hull() {
                translate([-outer_w / 2, roof_start_y, inner_h]) cube([outer_w, 1.0, wall]);
                translate([-outer_w / 2, wing_y, inner_h]) cube([outer_w, wing_root_chord, wall + wing_box_h]);
                translate([-outer_w / 2, roof_end_y - 1.0, inner_h]) cube([outer_w, 1.0, wall]);
            }
            for (sx = [-1, 1], sy = [-1, 1])
                translate([sx * mpu_hole_dx / 2, mpu_center_y + sy * mpu_hole_dy / 2, inner_h - mpu_standoff_h])
                    cylinder(d = 5.0, h = mpu_standoff_h + 0.1);
        }
        translate([-outer_w / 2 - 1, wing_y + (wing_root_chord - spar_w) / 2 - tol,
                   inner_h + wall + (wing_box_h - spar_h) / 2 - tol])
            cube([outer_w + 2, spar_w + 2 * tol, spar_h + 2 * tol]);
        for (sx = [-1, 1], sy = [-1, 1])
            translate([sx * mpu_hole_dx / 2, mpu_center_y + sy * mpu_hole_dy / 2,
                       inner_h - mpu_standoff_h - 0.5])
                cylinder(d = m25_tap_d, h = mpu_standoff_h + 1.0);
        for (sx = [-1, 1], sy = [10, inner_l - 26])
            translate([sx * (inner_w / 2 - 3.0), sy, inner_h - 0.5])
                cylinder(d = m25_clear_d, h = wall + wing_box_h + 2);
    }
}

module airfoil_2d(chord, thickness) {
    hull() {
        translate([chord - thickness / 2, thickness / 2]) circle(d = thickness);
        translate([chord * 0.65, thickness * 0.55]) circle(d = thickness * 0.9);
        translate([1.0, 0.8]) circle(r = 0.8);
    }
}

module single_wing(side = 1) {
    wing_z_base = inner_h + wall;
    mirror([side == -1 ? 1 : 0, 0, 0]) {
        translate([outer_w / 2, wing_y, wing_z_base]) {
            rotate([90, 0, 90]) linear_extrude(height = wing_half_span * 0.5)
                airfoil_2d(wing_root_chord, wing_t);
            hull() {
                translate([wing_half_span * 0.5, 0, 0])
                    rotate([90, 0, 90]) linear_extrude(height = 0.1)
                        airfoil_2d(wing_root_chord, wing_t);
                translate([wing_half_span, (wing_root_chord - wing_tip_chord) * 0.6, 0.5])
                    rotate([90, 0, 90]) linear_extrude(height = 0.1)
                        airfoil_2d(wing_tip_chord, wing_t * 0.7);
            }
            translate([-spar_insert, (wing_root_chord - spar_w) / 2, (wing_t + 1.5 - spar_h) / 2])
                cube([spar_insert + 2.0, spar_w, spar_h]);
        }
    }
}

module ghost_electronics() {
    translate([0, lcd_pcb_back_y, 0]) rotate([90, 0, 0]) {
        color("DarkSlateGray", 0.5) translate([-lcd_pcb_w / 2, 0, 0]) cube([lcd_pcb_w, lcd_pcb_l, 1.6]);
        color("Cyan", 0.6) translate([-lcd_active / 2, lcd_active_z_off, lcd_total_t]) cube([lcd_active, lcd_active, 0.5]);
        color("Gold", 0.8) translate([-8.89, 0.23, -lcd_pin_keepout]) cube([17.78, 2.54, lcd_pin_keepout]);
    }
    color("Orange", 0.6) translate([-lipo_w / 2, lipo_bay_y + lipo_tol, 0.2]) cube([lipo_w, lipo_l, lipo_h]);
    color("SteelBlue", 0.8) translate([-xiao_w / 2, xiao_y, 0.2]) cube([xiao_w, xiao_l, xiao_h]);
    color("MediumSeaGreen", 0.7) translate([-mpu_w / 2, mpu_center_y - mpu_l / 2, inner_h - mpu_standoff_h - 1.6]) cube([mpu_w, mpu_l, 1.6]);
    // Controls are inserted from the port side and extend into +X.
    color("DimGray", 0.8) translate([-outer_w / 2, sw_y_pos - sw_l / 2, ctrl_z_pos - sw_w / 2]) cube([sw_h, sw_l, sw_w]);
    color("Orange", 0.9) translate([-outer_w / 2 - 0.4, sw_y_pos - sw_slot_l / 2, ctrl_z_pos - sw_slot_w / 2]) cube([1.0, sw_slot_l, sw_slot_w]);
    color("DarkSlateGray", 0.8) translate([-outer_w / 2, btn_y_pos - btn_w / 2, ctrl_z_pos - btn_l / 2]) cube([btn_body_h, btn_w, btn_l]);
    color("Crimson", 0.9) translate([-outer_w / 2 - 1.25, btn_y_pos, ctrl_z_pos]) rotate([0, 90, 0]) cylinder(d = btn_act_d, h = 1.25);
}

if (mode == "preview") {
    color("WhiteSmoke", 0.85) main_fuselage();
    color("LightSteelBlue", 0.85) roof_cap();
    color("White", 0.9) single_wing(1);
    color("White", 0.9) single_wing(-1);
    ghost_electronics();
} else if (mode == "export_fuselage") {
    main_fuselage();
} else if (mode == "export_roof_cap") {
    translate([0, 0, inner_h + wall + wing_t + 1.5]) rotate([180, 0, 0]) roof_cap();
} else if (mode == "export_wing_right") {
    rotate([0, -90, 0]) translate([-outer_w / 2, -wing_y, -(inner_h + wall)]) single_wing(1);
} else if (mode == "export_wing_left") {
    rotate([0, 90, 0]) translate([outer_w / 2, -wing_y, -(inner_h + wall)]) single_wing(-1);
}
