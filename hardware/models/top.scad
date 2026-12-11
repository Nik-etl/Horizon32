// =========================================================
// STAGE 2 (UPDATED): TOP MPU-6050 MOUNT
// Matched to user's measured PCB: 25.5 x 17.9 mm
// =========================================================
$fn = 32;

// --- VIEW / EXPORT MODE ---
// "preview"          = Shows top plate + standoffs + ghost MPU PCB
// "export_top_mount" = Flipped flat for 3D printing (standoffs pointing up)
mode = "export_top_mount";

// --- MEASURED MPU-6050 DIMENSIONS ---
mpu_l = 25.5;           // Long side (along Y / fuselage length)
mpu_w = 17.9;           // Short side (along X / wingspan)
mpu_pcb_t = 1.6;        // PCB thickness (for preview only)
hole_off_long = 2.9;    // Offset from long side (25.5 mm edge) to hole center
hole_off_short = 2.5;   // Offset from short side (17.9 mm edge) to hole center
mpu_hole_d = 2.5;       // Measured PCB hole diameter (for preview only)

// Calculated center-to-center hole spacing
mpu_hole_dx = mpu_w - 2 * hole_off_long;   // 12.1 mm
mpu_hole_dy = mpu_l - 2 * hole_off_short;  // 20.5 mm

// --- HARDWARE & STANDOFF SETTINGS ---
m25_hole_d = 2.2;       // 2.2 mm for self-tapping M2.5; use 2.8 mm for through-bolt
standoff_od = 5.0;      // Slim boss to avoid hitting SMD components
mpu_standoff_h = 3.0;   // Standoff height (fits M2.5 x 4mm or 5mm screws)
wall = 2.0;             // Top plate thickness

// --- FUSELAGE ALIGNMENT (Matches Stage 2 Bottom Plate) ---
inner_w = 29.4;
lid_start_y = 7.4;      // Clears upright LCD at tail
inner_l = 92.3;
mpu_y = 33.9;           // Start of MPU along Y (away from nose antenna)

// =========================================================
// TOP MOUNT MODULE
// =========================================================
module top_mpu_mount() {
    // Flat roof plate
    translate([-inner_w/2, lid_start_y, 0])
        cube([inner_w, inner_l - lid_start_y, wall]);

    // 4x M2.5 Standoffs extending downward (-Z) from inner roof
    mpu_center_y = mpu_y + mpu_l/2;
    for (sx = [-1, 1], sy = [-1, 1]) {
        translate([
            sx * (mpu_hole_dx/2),
            mpu_center_y + sy * (mpu_hole_dy/2),
            -mpu_standoff_h
        ])
        difference() {
            cylinder(d = standoff_od, h = mpu_standoff_h + 0.1);
            translate([0, 0, -0.5])
                cylinder(d = m25_hole_d, h = mpu_standoff_h + 1.0);
        }
    }
}

// =========================================================
// GHOST MPU PCB (For Visual Alignment Check in Preview)
// =========================================================
module ghost_mpu_measured() {
    mpu_center_y = mpu_y + mpu_l/2;
    translate([0, mpu_center_y, -mpu_standoff_h - mpu_pcb_t])
    color("MediumSeaGreen", 0.65)
    difference() {
        translate([-mpu_w/2, -mpu_l/2, 0])
            cube([mpu_w, mpu_l, mpu_pcb_t]);
        for (sx = [-1, 1], sy = [-1, 1]) {
            translate([sx * (mpu_hole_dx/2), sy * (mpu_hole_dy/2), -0.5])
                cylinder(d = mpu_hole_d, h = mpu_pcb_t + 1);
        }
    }
}

// =========================================================
// RENDER
// =========================================================
echo(str("MPU Hole Spacing (X x Y): ", mpu_hole_dx, " x ", mpu_hole_dy, " mm"));

if (mode == "preview") {
    color("LightGray", 0.85) top_mpu_mount();
    ghost_mpu_measured();
} else if (mode == "export_top_mount") {
    // Flipped upside down so the flat roof sits on the print bed (Z = 0)
    translate([0, 0, wall])
        rotate([180, 0, 0])
            top_mpu_mount();
}