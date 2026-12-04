part = "preview";

size = [95, 70, 110];
foot_h = 2.5;
wall = 2;
edge_r = 9;
chamfer = 1.5;
back_chamfer = 0.6;
back_t = 2;
fit = 0.3;
back_fit = 0.3;
slide_fit = 0.5;
first_layer = 0.4;

opening_size = [74, 51];
opening_r = 7;
lip = 0.8;
panel_size = [80, 55.6];
panel_r = 9;
panel_t = 3;
collar_t = 1.6;
rib_bite = 0.2;

tft_pcb = [72.2, 52.7, 1.6];
tft_glass = [59.5, 42.7];
tft_glass_h = 4;
tft_active = [48.96, 36.72];
tft_active_offset = [2.5, 0];
tft_window_margin = [1.5, 0.75];
tft_glass_gap = 0.4;
tft_top_gap = 2;
tft_row_pitch = 48.26;
tft_data_pins = [7.4, 25.2];
tft_ctrl_pins = [16.5, 26.7];
tft_supply_pins = [3.8, 6.3];
tft_power_header = [-6.35, 11.4];
tft_analog_header = [16.5, 29.2];
tft_hook_y = 16;
pin_spacer = 2.5;
pin_length = 6;

esp_pcb = [57, 29, 1.6];
esp_antenna = 6;
esp_module = [25.5, 18, 3.2];
esp_row_pitch = 25.4;
esp_pin_count = 22;
esp_usb_size = [7.5, 9, 3.2];
esp_usb_pitch = 13;
esp_usb_overhang = 1;
esp_j1_offset = 13.95;
esp_data_pins = [3, 10];
esp_ctrl_pins = [11, 14, 15, 16, 17];
esp_supply_pins = [20, 21];
esp_i2s_pins = [5, 7];
usb_port = -1;
usb_plug = [14, 9];
usb_gap = 0.5;

amp_pcb = [18, 19, 1.6];
amp_pin_count = 7;
amp_pos = [30, 50];
amp_pad = 1.5;

spk_flange = [69.6, 30.9];
spk_ear_t = 2;
spk_depth = 16.3;
spk_box_length = 56;
spk_cone = [45, 22];
spk_gap = 4.5;
spk_holes = [62, 24];
spk_lift = 0.3;
boss_d = 6;
pilot = 2.1;
pilot_depth = 6;
clearance_hole = 2.8;

grille_slots = 6;
grille_slot = [46, 2.4];
grille_pitch = 4.4;

tray_t = 2;
tray_gap = 0.4;
ledge = [7, 6];
tray_screw_y = 45;
fence = [1.2, 1];
wire_hole = [20, 30, 10];

back_boss_inset = 5.3;
back_boss_y = 30;
back_boss_taper = 6;
back_screw_depth = 8;
vent_slots = 6;
vent_slot = [40, 2.4];
vent_pitch = 4;
vent_z = 12;

foot = [14, 10, 2.5];
foot_x = 10;
foot_y = [5, 55];

jumper_housing = 14;
jumper_reach = 70;

shell_color = "#efe4cc";
bezel_color = "#2a2a2a";
tray_color = "#d9cdb3";

$fs = 0.5;
$fa = 6;

back_y = size.y - back_t;
floor_top = foot_h + wall;
inner_top = size.z - wall;
tft_c = [size.x / 2, inner_top - tft_top_gap - tft_pcb.y / 2];
tft_front = wall + panel_t + tft_glass_gap + tft_glass_h;
spk_z = floor_top + spk_flange.y / 2 + spk_lift;
spk_y = wall + spk_gap;
tray_top = spk_z + spk_flange.y / 2 + tray_gap + tray_t;
esp_c = [size.x / 2 + esp_j1_offset + esp_row_pitch / 2,
    back_y - usb_gap - esp_usb_overhang - esp_pcb.x / 2,
    tray_top + esp_module.z + esp_pcb.z];
boss_pts = [for (x = [back_boss_inset, size.x - back_boss_inset], z = [foot_h + back_boss_inset, size.z - back_boss_inset]) [x, z]];

function move(v) = [[1, 0, 0, v.x], [0, 1, 0, v.y], [0, 0, 1, v.z], [0, 0, 0, 1]];
function turn_x(a) = [[1, 0, 0, 0], [0, cos(a), -sin(a), 0], [0, sin(a), cos(a), 0], [0, 0, 0, 1]];
function turn_z(a) = [[cos(a), -sin(a), 0, 0], [sin(a), cos(a), 0, 0], [0, 0, 1, 0], [0, 0, 0, 1]];
function place(m, points) = [for (p = points) let(q = m * [p.x, p.y, p.z, 1]) [q.x, q.y, q.z]];
function farthest(a, b) = round(10 * max([for (p = a, q = b) norm(p - q)])) / 10;
function pin_row(range, y, z) = [for (x = [range[0] : 2.54 : range[1] + 0.01]) [x, y, z]];
function esp_pin(row, i) = [(i - (esp_pin_count - 1) / 2) * 2.54, row * esp_row_pitch / 2, esp_pcb.z / 2];
function esp_range(row, r) = [for (i = [r[0] : r[1]]) esp_pin(row, i)];
function esp_list(row, l) = [for (i = l) esp_pin(row, i)];

tft_m = [[1, 0, 0, tft_c.x], [0, 0, -1, tft_front], [0, 1, 0, tft_c.y], [0, 0, 0, 1]];
esp_m = move(esp_c) * [[0, 1, 0, 0], [1, 0, 0, 0], [0, 0, -1, 0], [0, 0, 0, 1]];
amp_m = move([amp_pos.x, amp_pos.y, tray_top + amp_pad + amp_pcb.z]) * turn_z(90) * turn_x(180);
usb = place(esp_m, [[esp_pcb.x / 2, usb_port * esp_usb_pitch / 2, esp_pcb.z + esp_usb_size.z / 2]])[0];

tft_row_y = tft_row_pitch / 2;
tft_data = pin_row(tft_data_pins, tft_row_y, -tft_pcb.z);
tft_ctrl = pin_row(tft_ctrl_pins, -tft_row_y, -tft_pcb.z);
tft_supply = pin_row(tft_supply_pins, -tft_row_y, -tft_pcb.z);
tft_bottom_pins = concat(pin_row(tft_power_header, -tft_row_y, -tft_pcb.z), pin_row(tft_analog_header, -tft_row_y, -tft_pcb.z));
tft_pins = concat(tft_bottom_pins, pin_row([-26.7, 29.2], tft_row_y, -tft_pcb.z));
tft_links = [[tft_data, esp_range(-1, esp_data_pins)], [tft_ctrl, esp_list(-1, esp_ctrl_pins)], [tft_supply, esp_list(-1, esp_supply_pins)]];
esp_pins = concat(esp_range(-1, [0, esp_pin_count - 1]), esp_range(1, [0, esp_pin_count - 1]));
amp_pins = pin_row([-1, 1] * (amp_pin_count - 1) * 1.27, amp_pcb.y / 2 - 1.5, 0);
amp_targets = concat(esp_range(1, esp_i2s_pins), esp_list(-1, esp_supply_pins), esp_list(1, [20, 21]));

j1_x = place(esp_m, [esp_pin(-1, 0)])[0].x;
housing_gap = min([for (p = concat(tft_ctrl, tft_supply)) abs(tft_c.x + p.x - j1_x)]) - 2.54;
bare_gap = min([for (p = tft_bottom_pins) abs(tft_c.x + p.x - j1_x)]) - 1.27 - 0.32;

echo(str("Outer size (mm): ", size.x, " W x ", size.z, " H x ", size.y, " D; active area is ",
    round(1000 * tft_active.x * tft_active.y / (size.x * size.z)) / 10, "% of the front"));
echo(str("Worst pin-to-pin distance (mm, limit ", jumper_reach, "): TFT data-S3 ",
    farthest(place(tft_m, tft_links[0][0]), place(esp_m, tft_links[0][1])),
    ", TFT ctrl-S3 ", farthest(place(tft_m, tft_links[1][0]), place(esp_m, tft_links[1][1])),
    ", TFT power-S3 ", farthest(place(tft_m, tft_links[2][0]), place(esp_m, tft_links[2][1])),
    ", amp-S3 ", farthest(place(amp_m, amp_pins), place(esp_m, amp_targets)),
    ", amp-TFT power ", farthest(place(amp_m, amp_pins), place(tft_m, pin_row(tft_power_header, -tft_row_y, -tft_pcb.z)))));
echo(str("S3 J1 side gap to TFT bottom-row housings: ", round(100 * housing_gap) / 100,
    " mm, to bare TFT pins: ", round(100 * bare_gap) / 100, " mm"));
echo(str("S3 tray top z ", tray_top, ", USB centre ", usb, ", TFT centre z ", tft_c.y));

module xz() {
    mirror([0, 1, 0]) rotate([90, 0, 0]) children();
}

module rounded_rect(size, r, grow = 0) {
    offset(r + grow) offset(delta = -r) square(size, center = true);
}

module slot2d(length, w) {
    hull() for (s = [-1, 1]) translate([s * (length - w) / 2, 0]) circle(d = w);
}

module profile(grow = 0) {
    translate([0, foot_h]) offset(r = edge_r + grow) offset(delta = -edge_r) square([size.x, size.z - foot_h]);
}

module inner_profile(grow = 0) {
    offset(delta = -wall + grow) profile();
}

module rib(p, dir, gap = fit) {
    side = [-dir.y, dir.x] * 0.6;
    polygon([p - dir * 0.1 + side, p - dir * 0.1 - side, p + dir * (gap + rib_bite)]);
}

module body() {
    hull() xz() {
        linear_extrude(0.01) offset(delta = -chamfer) profile();
        translate([0, 0, chamfer]) linear_extrude(size.y - chamfer - back_chamfer) profile();
        translate([0, 0, size.y - 0.01]) linear_extrude(0.01) offset(delta = -back_chamfer) profile();
    }
}

module cavity() {
    xz() translate([0, 0, wall]) linear_extrude(size.y) inner_profile();
}

module front_opening() {
    xz() translate([tft_c.x, tft_c.y]) hull() {
        translate([0, 0, -0.01]) linear_extrude(0.01) rounded_rect(opening_size, opening_r, lip);
        linear_extrude(wall + 1) rounded_rect(opening_size, opening_r);
    }
}

module collar() {
    xz() translate([tft_c.x, tft_c.y, wall - 0.01]) linear_extrude(panel_t + 0.01) {
        difference() {
            rounded_rect(panel_size, panel_r, fit + collar_t);
            rounded_rect(panel_size, panel_r, fit);
        }
        for (x = [-30, 0, 30]) rib([x, -(panel_size.y / 2 + fit)], [0, 1]);
        for (y = [-15, 15], s = [-1, 1]) rib([s * (panel_size.x / 2 + fit), y], [-s, 0]);
    }
}

module grille() {
    xz() for (i = [0 : grille_slots - 1]) translate([size.x / 2, spk_z + (i - (grille_slots - 1) / 2) * grille_pitch, -1])
        linear_extrude(wall + 2) slot2d(grille_slot.x, grille_slot.y);
}

function spk_hole_pts() = [for (sx = [-1, 1], sz = [-1, 1]) [size.x / 2 + sx * spk_holes.x / 2, spk_z + sz * spk_holes.y / 2]];

module spk_bosses() {
    for (p = spk_hole_pts()) translate([p.x, wall - 0.01, p.y]) rotate([-90, 0, 0]) cylinder(d = boss_d, h = spk_gap + 0.01);
}

module spk_pilots() {
    for (p = spk_hole_pts()) translate([p.x, wall + spk_gap - pilot_depth, p.y]) rotate([-90, 0, 0]) cylinder(d = pilot, h = pilot_depth + 1);
}

module ledges() {
    for (s = [0, 1]) translate([s * size.x, 0, 0]) mirror([s, 0, 0])
        translate([wall - 0.5, wall - 0.01, tray_top - tray_t - ledge.y]) cube([ledge.x + 0.5, back_y - wall, ledge.y]);
}

module ledge_pilots() {
    for (x = [wall + ledge.x / 2, size.x - wall - ledge.x / 2])
        translate([x, tray_screw_y, tray_top - tray_t - ledge.y + 0.5]) cylinder(d = pilot, h = ledge.y);
}

module back_bosses() {
    c = [edge_r, foot_h + edge_r];
    for (p = boss_pts) let(dir = [sign(p.x - size.x / 2), sign(p.y - (size.z + foot_h) / 2)])
        hull() {
            translate([p.x, back_boss_y, p.y]) rotate([-90, 0, 0]) cylinder(d = boss_d, h = back_y - back_boss_y);
            translate([p.x + dir.x * 2, back_boss_y - back_boss_taper, p.y + dir.y * 2]) cube(0.01, center = true);
        }
}

module back_pilots() {
    for (p = boss_pts) translate([p.x, back_y - back_screw_depth, p.y]) rotate([-90, 0, 0]) cylinder(d = pilot, h = back_screw_depth + 1);
}

module feet() {
    for (x = [foot_x, size.x - foot_x - foot.x], y = foot_y) translate([x, y, 0]) hull() {
        translate([0, foot.z, 0]) cube([foot.x, foot.y - foot.z, 0.01]);
        translate([0, 0, foot.z]) cube([foot.x, foot.y, 0.5]);
    }
}

module shell() {
    difference() {
        union() {
            intersection() {
                body();
                union() {
                    difference() {
                        body();
                        cavity();
                    }
                    collar();
                    spk_bosses();
                    ledges();
                    back_bosses();
                }
            }
            feet();
        }
        front_opening();
        grille();
        spk_pilots();
        ledge_pilots();
        back_pilots();
    }
}

module hook(catch_z, t = 1, w = 6, catch = 0.9, pocket = 2) {
    top = catch_z + 0.4 + catch;
    translate([0, w / 2, 0]) rotate([90, 0, 0]) linear_extrude(w)
        polygon([[0, -pocket - 0.1], [t, -pocket - 0.1], [t, top], [0, top], [-catch, catch_z + 0.4], [-catch, catch_z], [0, catch_z]]);
}

module tft_mount(pockets, snug = 0.2, post = 4.5, guide_t = 1.2) {
    h = tft_glass_gap + tft_glass_h;
    sz = [tft_pcb.x, tft_pcb.y];
    for (a = [0, 180]) rotate([0, 0, a]) for (y = [-tft_hook_y, tft_hook_y]) translate([sz.x / 2 + snug, y, 0])
        if (pockets) translate([-1, -4, -2]) cube([3, 8, 2.01]);
        else hook(h + tft_pcb.z + 0.1);
    if (!pockets) for (sx = [-1, 1], sy = [-1, 1]) scale([sx, sy, 1]) {
        translate([sz.x / 2 - post, sz.y / 2 - post, 0]) cube([post, post, h]);
        translate([sz.x / 2 + snug, sz.y / 2 - 6, 0]) cube([guide_t, 6 + snug + guide_t, h + tft_pcb.z + 0.5]);
        translate([sz.x / 2 - 6, sz.y / 2 + snug, 0]) cube([6 + snug + guide_t, guide_t, h + tft_pcb.z + 0.5]);
    }
}

module bezel() {
    xz() translate([tft_c.x, tft_c.y, wall]) {
        difference() {
            linear_extrude(panel_t) rounded_rect(panel_size, panel_r);
            translate(tft_active_offset) hull() {
                translate([0, 0, -0.01]) linear_extrude(0.01) rounded_rect(tft_active + 2 * tft_window_margin, 1, panel_t);
                linear_extrude(panel_t + 0.01) rounded_rect(tft_active + 2 * tft_window_margin, 1);
            }
            translate([0, 0, panel_t]) tft_mount(true);
        }
        translate([0, 0, panel_t]) tft_mount(false);
    }
}

module back_plate() {
    difference() {
        xz() translate([0, 0, back_y]) hull() {
            linear_extrude(back_t - first_layer) inner_profile(-back_fit);
            linear_extrude(back_t) inner_profile(-back_fit - first_layer);
        }
        for (p = boss_pts) translate([p.x, back_y - 1, p.y]) rotate([-90, 0, 0]) cylinder(d = clearance_hole, h = back_t + 2);
        xz() translate([0, 0, back_y - 1]) linear_extrude(back_t + 2) {
            for (i = [0 : vent_slots - 1]) translate([size.x / 2, vent_z + foot_h + i * vent_pitch]) slot2d(vent_slot.x, vent_slot.y);
            translate([usb.x, usb.z]) rounded_rect(usb_plug, 3);
        }
    }
}

module tray() {
    module outline() {
        difference() {
            translate([wall + slide_fit, wall + slide_fit]) offset(r = 2) offset(delta = -2)
                square([size.x - 2 * (wall + slide_fit), back_y - wall - 2 * slide_fit + 0.2]);
            translate([usb.x, back_y]) square([usb_plug.x + 1, 2 * (esp_usb_size.x - 3.5)], center = true);
            translate([wire_hole.x, wire_hole.y]) circle(d = wire_hole.z);
            for (x = [wall + ledge.x / 2, size.x - wall - ledge.x / 2]) translate([x, tray_screw_y]) circle(d = clearance_hole);
        }
    }
    translate([0, 0, tray_top - tray_t]) {
        linear_extrude(tray_t) outline();
        translate([0, 0, tray_t - 0.01]) linear_extrude(fence.y + 0.01) intersection() {
            outline();
            union() {
            m = [esp_c.x, esp_c.y - esp_pcb.x / 2 - esp_antenna + esp_module.x / 2];
            difference() {
                translate(m) square([esp_module.y + 2 * (fit + fence.x), esp_module.x + 2 * fit + 2 * fence.x], center = true);
                translate(m) square([esp_module.y + 2 * fit, esp_module.x + 2 * fit], center = true);
                translate([m.x, 0]) square([esp_module.y + 2 * fit, 2 * (m.y + 1)], center = true);
            }
            translate(amp_pos) difference() {
                square([amp_pcb.y + 2 * (fit + fence.x), amp_pcb.x + 2 * (fit + fence.x)], center = true);
                square([amp_pcb.y + 2 * fit, amp_pcb.x + 2 * fit], center = true);
                translate([amp_pcb.y / 2, 0]) square([6, amp_pcb.x - 4], center = true);
            }
            }
        }
    }
}

module pins(points) {
    color("#151515") for (p = points) translate(p + [-0.32, -0.32, -pin_spacer - pin_length]) cube([0.64, 0.64, pin_spacer + pin_length]);
    color("#202020") for (p = points) translate(p + [-1.27, -1.27, -pin_spacer]) cube([2.54, 2.54, pin_spacer]);
}

module tft_board() {
    color("#1f5aa6") translate([-tft_pcb.x / 2, -tft_pcb.y / 2, -tft_pcb.z]) cube(tft_pcb);
    color("#cfcfcf") translate([-tft_glass.x / 2, -tft_glass.y / 2, 0]) cube([tft_glass.x, tft_glass.y, tft_glass_h]);
    color("#c8a24a") translate([tft_glass.x / 2 - 1, -8, -0.5]) cube([4, 16, 0.4]);
    pins(concat(tft_pins, tft_data, tft_ctrl, tft_supply));
}

module esp_board() {
    color("#1e1e1e") translate([-esp_pcb.x / 2, -esp_pcb.y / 2, 0]) cube(esp_pcb);
    color("#b5b5b5") translate([-esp_pcb.x / 2 - esp_antenna, -esp_module.y / 2, esp_pcb.z]) cube(esp_module);
    color("#c8c8c8") for (s = [-1, 1]) translate([esp_pcb.x / 2 + esp_usb_overhang - esp_usb_size.x, s * esp_usb_pitch / 2 - esp_usb_size.y / 2, esp_pcb.z])
        cube(esp_usb_size);
    pins(esp_pins);
}

module amp_board() {
    color("#5b2a86") translate([-amp_pcb.x / 2, -amp_pcb.y / 2, 0]) cube(amp_pcb);
    pins(amp_pins);
}

module speaker() {
    color("#1b1b1b") {
        difference() {
            translate([-spk_flange.x / 2, -spk_flange.y / 2, -spk_ear_t]) cube([spk_flange.x, spk_flange.y, spk_ear_t]);
            for (sx = [-1, 1], sy = [-1, 1]) translate([sx * spk_holes.x / 2, sy * spk_holes.y / 2, -5]) cylinder(d = 3, h = 10);
        }
        translate([-spk_box_length / 2, -spk_flange.y / 2, -spk_depth]) cube([spk_box_length, spk_flange.y, spk_depth]);
    }
    color("#0a0a0a") scale([spk_cone.x / spk_cone.y, 1, 1]) cylinder(d = spk_cone.y, h = 0.3);
}

module usb_cable() {
    color("#3a3a3a") translate([usb.x, 0, usb.z]) {
        translate([-6, back_y - usb_gap - 0.5, -3.25]) cube([12, 22, 6.5]);
        translate([0, back_y + 20, 0]) rotate([-90, 0, 0]) cylinder(d = 4, h = 25);
    }
}

module parts() {
    multmatrix(tft_m) tft_board();
    translate([size.x / 2, spk_y, spk_z]) rotate([90, 0, 0]) speaker();
    multmatrix(esp_m) esp_board();
    multmatrix(amp_m) amp_board();
}

module zone(points, z) {
    hull() for (p = points) translate(p + [-1.3, -1.3, z]) cube([2.6, 2.6, jumper_housing]);
}

module jumper_zones() {
    multmatrix(tft_m) for (l = tft_links) zone(l[0], -tft_pcb.z - pin_spacer - jumper_housing);
    multmatrix(esp_m) let(z = -pin_spacer - jumper_housing) {
        zone(esp_range(-1, esp_data_pins), z);
        zone(esp_list(-1, esp_ctrl_pins), z);
        zone(esp_list(-1, esp_supply_pins), z);
        zone(esp_range(1, esp_i2s_pins), z);
    }
    multmatrix(amp_m) zone(amp_pins, -pin_spacer - jumper_housing);
}

module screen() {
    multmatrix(tft_m) translate([tft_active_offset.x, tft_active_offset.y, tft_glass_h + 0.01]) {
        f = "Helvetica";
        color("#101a33") cube([tft_active.x, tft_active.y, 0.05], center = true);
        color("white") translate([-22, 13, 0]) linear_extrude(0.1) text("80s Hits", size = 3.4, font = str(f, ":style=Bold"));
        color("white") translate([22, 13, 0]) linear_extrude(0.1) text("10:24", size = 3.4, font = f, halign = "right");
        translate([-12, -3, 0]) {
            color("#5b2a86") cube([20, 20, 0.1], center = true);
            color("#ff5fa2") translate([0, -2, 0]) cube([20, 8, 0.12], center = true);
            color("#ffd166") translate([0, -2.5, 0.05]) intersection() {
                cylinder(d = 10, h = 0.12);
                translate([-6, 0, 0]) cube([12, 6, 0.12]);
            }
            color("#1b4f8a") translate([0, -7.5, 0.1]) cube([20, 5, 0.12], center = true);
            color("#111") for (x = [-6, 6]) translate([x, -2, 0.15]) {
                cube([0.8, 11, 0.1], center = true);
                for (a = [0 : 60 : 300]) rotate([0, 0, a]) translate([1.5, 5.5, 0]) cube([3, 0.6, 0.1], center = true);
            }
        }
        color("white") translate([1, 1, 0]) linear_extrude(0.1) text("Take On Me", size = 2.9, font = str(f, ":style=Bold"));
        color("#b9c4dd") translate([1, -5, 0]) linear_extrude(0.1) text("a-ha", size = 2.6, font = f);
    }
}

if (part == "shell") rotate([90, 0, 0]) shell();
else if (part == "bezel") rotate([90, 0, 0]) translate([0, -wall, 0]) bezel();
else if (part == "back") translate([0, 0, size.y]) rotate([-90, 0, 0]) back_plate();
else if (part == "tray") translate([0, 0, tray_t - tray_top]) tray();
else if (part == "inside") {
    %shell();
    color(bezel_color) bezel();
    color(tray_color, 0.55) tray();
    parts();
    usb_cable();
    color("gold", 0.4) jumper_zones();
} else if (part == "preview") {
    color(shell_color) shell();
    color(bezel_color) bezel();
    color(shell_color) back_plate();
    parts();
    screen();
}
