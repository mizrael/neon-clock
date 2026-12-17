# Enclosure: cream retro mini TV

This is the neonclock-24 case. `enclosure/neonclock-40/` is reserved for the 4" model (measurements only, no design yet).

The model is `enclosure/neonclock-24/enclosure.scad`, outer size 95 W × 110 H × 70 D mm. Set `part` to `shell`, `bezel`, `back` or `tray` to export a printable part, or to `preview` or `inside` to render the assembly. The STLs in `enclosure/neonclock-24/stl/` are already in print orientation.

## Printing (Bambu Studio, no supports)
| Part | Colour | Orientation |
|---|---|---|
| shell | cream | Front face down. The front edge has a 1.5 mm 45° chamfer. Bosses, ledges and the collar all grow straight up from the front wall. The feet have 45° faces toward the bed. |
| bezel | dark | Face down. The TFT hooks and corner posts point up. |
| back | cream | Outer face down. 0.4 mm first-layer chamfer. |
| tray | any | Flat. Fences are 1 mm tall. |

The dark bezel is a separate part, so you can print it black, or paint it, without a colour swap. Use a brim on the shell if your bed tends to lift corners.

## Screws (M2.5 self-tapping, 2.1 mm pilots)
- Speaker: 4 × M2.5×8 through the ear holes into the front bosses.
- Tray: 2 × M2.5×6 into the side ledges.
- Back plate: 4 × M2.5×8 into the corner bosses.

## Assembly
1. Snap the TFT onto the bezel, glass toward the bezel. Seen from the front, its flex cable is on the **right**.
2. From inside the shell, push the bezel forward until it sits against the front lip. Crush ribs hold it.
3. Screw the speaker to the four front bosses, cone toward the grille. Leave its wires long enough to pass up through the tray's wire hole.
4. Stick the S3 to the tray upside-down, pins up, with foam tape on the module can. The can sits between the fences, the antenna toward the front, and the USB end at the rear notch. Tape the amp, pins up, into its pocket.
5. Plug the jumpers onto the S3 and amp, and feed the speaker wires through the hole. Slide the tray in on the ledges until it touches the front wall, then screw it down.
6. Wire the TFT. The data row is on top: D0–D7 to GPIO 4–7 and 15–18. The control and power row is at the bottom: A0–A4 to WR, RS, CS, RST and RD, plus 5V and GND.
7. Screw on the back plate. The USB-C cable goes straight through the back opening into the native port (the J1-side port).

## Decisions
- **TFT is mounted flex-right**, so the data row is on top and the control/power row is at the bottom.
  - Flex-left would put A0–A4 on the top row, over 70 mm from S3 GPIO 8–12 (about 60 mm higher and 40 mm further back).
  - Confirmed on the printed case: the bench firmware (`setRotation(5)`, unchanged touch mapping) displays upright and touch lands under the finger. No flip needed.
- **The S3 lies on a removable tray above the speaker.** At 63 mm with the antenna, the S3 only fits front to back in the band between the speaker and the TFT. Its USB end then lines up with the back plate.
- **S3 pins point up.** J1 index 0–2 (3V3, 3V3, RST) and J3 index 0–2 are unused, so the front of the board can sit under the TFT.
  - J1 sits 13.95 mm right of centre, in the gap between the TFT's Vin pin and A0.
  - The gap is only 0.01 mm between housings, so the S3's GPIO 4–6 jumpers may touch A0's. Tilt them slightly backward if they rub.
- **No sliding fits and no tall floor features.**
  - The tray rests on 7 mm ledges with 0.5 mm side clearance and two screws.
  - Fences and pockets are 1 mm tall.
  - The S3 and amp are taped, because neither has a free edge or mounting holes.
- **Bezel uses crush ribs, not screws.** The panel fills the front between the side walls, which leaves no room for bosses, and the earlier panel printed almost right.
- **Only one USB port is exposed.** It's the native port. To expose the other port instead, set `usb_port = 1` and re-export the back plate and tray.

## Wire check
Rendering echoes the worst pin-to-pin distance; the limit is 70 mm. The figures at nominal dimensions, all pairs in each group:

| Pins | Worst distance |
|---|---|
| TFT data (top row) to S3 GPIO 4–7, 15–18 | 67.8 mm |
| TFT A0–A4 to S3 GPIO 8–12 | 47.3 mm |
| TFT 5V/GND to S3 5V/GND | 56.2 mm |
| Amp to S3 I2S (GPIO 40–42) and 5V/GND | 59.3 mm |
| Amp to the TFT power header | 52.1 mm |

The data group is the tight one. Check it with a real jumper before printing.

## Measure with calipers
Each item names the parameter it sets.
1. **TFT, with the flex on the right:**
   - glass outline (`tft_glass`)
   - active-area offset from the glass centre (`tft_active_offset`)
   - x-position of D2–D9, A0–A4, 5V, GND and Vin from the PCB centre (`tft_data_pins`, `tft_ctrl_pins`, `tft_supply_pins`, `tft_power_header`)
   - header pin length past the spacer (`pin_length`)
2. **S3:**
   - antenna overhang (`esp_antenna`)
   - module footprint (`esp_module`)
   - USB-C spacing and height (`esp_usb_pitch`, `esp_usb_size`)
   - row spacing (`esp_row_pitch`)
   - any component on the module side taller than the 3.2 mm module, which would hit the tray
3. **Speaker:** ear-hole pitch and diameter (`spk_holes`, which are estimated), ear thickness (`spk_ear_t`), box depth (`spk_depth`).
4. **Amp:** PCB size (`amp_pcb`) and component height under the board (`amp_pad`).
5. **USB-C plug overmold:** it must fit the 14 × 9 mm back opening (`usb_plug`).

## Print feedback (first print)
- The front panel fit well.
- The tray screws were hard to reach, so they were left out. The tray sits on foam tape on the ledges.
- The S3 is fixed to the tray with foam tape on the module can. Align it by first pushing the USB cable through the back hole.
