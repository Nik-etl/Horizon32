// =========================================================
// STAGE 2B (UPDATED): PUSH BUTTON & SLIDE SWITCH MODULES
// Z = 0 is the OUTER surface of the fuselage wall
// +Z goes INTO the interior of the plane
// =========================================================
$fn = 32;

// --- VIEW / EXPORT MODE ---
// "preview"           = Shows test plate + ghost switch & button
// "export_test_plate" = Flat test plate (prints outer face down, no supports)
mode = "export_test_plate";

// --- WALLS & TOLERANCES ---
wall = 2.0;          // Normal fuselage wall thickness
local_wall = 1.0;    // Thinned wall behind switches so actuators protrude cleanly
tol = 0.35;          // 3D print clearance per side
cradle_wall = 2.0;   // Thickness of internal retaining pockets

// --- 1. PUSH BUTTON (6x6 mm Tactile Switch) ---
btn_w = 6.0;
btn_l = 6.0;
btn_body_h = 2.75;
btn_act_d = 3.5;
btn_act_h = 2.25;    // Protrudes 1.25 mm past local_wall
btn_leg_h = 3.5;

// --- 2. SLIDE SWITCH (14.0 x 7.5 x 8.0 mm, 3x3 mm knob) ---
sw_l = 14.0;         // Long axis (direction of slide)
sw_w = 7.5;          // Short axis
sw_h = 8.0;          // Body height (11.0 mm total with 3.0 mm knob)
sw_edge_short = 4.0; // Distance from short ends to knob travel edges
sw_knob_w = 3.0;     // Knob width (perpendicular to slide)
sw_knob_h = 3.0;     // Protrudes 2.0 mm past local_wall
sw_pin_h = 5.0;

// Calculated slot dimensions
sw_slot_l = sw_l - 2 * sw_edge_short; // 6.0 mm total sweep
sw_slot_w = sw_knob_w;                // 3.0 mm knob width

// =========================================================
// REUSABLE CUTOUT MODULES (Subtract from fuselage wall)
// =========================================================
module button_cutout() {
    // Round through-hole for 3.5 mm actuator
    translate([0, 0, -0.5])
        cylinder(d = btn_act_d + 2*tol, h = local_wall + 1.0);

    // Interior recess to thin wall from 2.0 mm down to 1.0 mm
    translate([-(btn_w/2 + tol), -(btn_l/2 + tol), local_wall])
        cube([btn_w + 2*tol, btn_l + 2*tol, wall]);
}

module switch_cutout() {
    cut_l = sw_slot_l + 2*tol; // 6.7 mm
    cut_w = sw_slot_w + 2*tol; // 3.7 mm

    // Through-slot for the 3x3 mm sliding knob
    translate([-cut_l/2, -cut_w/2, -0.5])
        cube([cut_l, cut_w, local_wall + 1.0]);

    // Interior recess to thin wall from 2.0 mm down to 1.0 mm
    translate([-(sw_l/2 + tol), -(sw_w/2 + tol), local_wall])
        cube([sw_l + 2*tol, sw_w + 2*tol, wall]);
}

// =========================================================
// REUSABLE INTERNAL CRADLES (Add to inside of fuselage wall)
// =========================================================
module button_cradle() {
    outer_w = btn_w + 2*tol + 2*cradle_wall;
    outer_l = btn_l + 2*tol + 2*cradle_wall;
    pocket_h = btn_body_h + 1.0;

    difference() {
        translate([-outer_w/2, -outer_l/2, local_wall])
            cube([outer_w, outer_l, pocket_h]);
        translate([-(btn_w/2 + tol), -(btn_l/2 + tol), local_wall - 0.1])
            cube([btn_w + 2*tol, btn_l + 2*tol, pocket_h + 1.0]);
        // Leg clearance notches
        translate([-outer_w/2 - 0.5, -2.5, local_wall + 1.5])
            cube([outer_w + 1.0, 5.0, pocket_h]);
    }
}

module switch_cradle() {
    outer_l = sw_l + 2*tol + 2*cradle_wall;
    outer_w = sw_w + 2*tol + 2*cradle_wall;

    difference() {
        translate([-outer_l/2, -outer_w/2, local_wall])
            cube([outer_l, outer_w, sw_h]);
        translate([-(sw_l/2 + tol), -(sw_w/2 + tol), local_wall - 0.1])
            cube([sw_l + 2*tol, sw_w + 2*tol, sw_h + 1.0]);
    }
}

// =========================================================
// GHOST COMPONENTS (For Visual Preview)
// =========================================================
module ghost_button() {
    color("DarkSlateGray", 0.8)
        translate([-btn_w/2, -btn_l/2, local_wall])
            cube([btn_w, btn_l, btn_body_h]);
    color("Crimson", 0.9)
        translate([0, 0, local_wall - btn_act_h])
            cylinder(d = btn_act_d, h = btn_act_h);
    color("Silver", 0.5)
        translate([-btn_w/2, -btn_l/2, local_wall + btn_body_h])
            cube([btn_w, btn_l, btn_leg_h]);
}

module ghost_switch() {
    color("DimGray", 0.8)
        translate([-sw_l/2, -sw_w/2, local_wall])
            cube([sw_l, sw_w, sw_h]);
    // 3x3 mm knob shown across its full 6.0 mm travel span
    color("Orange", 0.9)
        translate([-sw_slot_l/2, -sw_slot_w/2, local_wall - sw_knob_h])
            cube([sw_slot_l, sw_slot_w, sw_knob_h]);
    // Pins keep-out
    color("Silver", 0.5)
        translate([-(sw_l - 4)/2, -1.0, local_wall + sw_h])
            cube([sw_l - 4, 2.0, sw_pin_h]);
}

// =========================================================
// STANDALONE TEST PLATE
// =========================================================
module test_plate() {
    difference() {
        union() {
            translate([-20, -10, 0]) cube([40, 20, wall]);
            translate([-12, 0, 0]) button_cradle();
            translate([7, 0, 0])   switch_cradle();
        }
        translate([-12, 0, 0]) button_cutout();
        translate([7, 0, 0])   switch_cutout();
    }
}

// =========================================================
// RENDER
// =========================================================
echo(str("Switch Cutout Slot (L x W): ", sw_slot_l + 2*tol, " x ", sw_slot_w + 2*tol, " mm"));

if (mode == "preview") {
    color("LightGray", 0.85) test_plate();
    translate([-12, 0, 0]) ghost_button();
    translate([7, 0, 0])   ghost_switch();
} else if (mode == "export_test_plate") {
    test_plate();
}