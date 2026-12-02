# Blocky Arcade — 3D-printable case

A 3D-printable enclosure for the original 1.14-inch ESP32 T-Display (ESP32-D0WD / TENSTAR-compatible clone, PCB ≈ 51.6 × 25.5 mm). Two interchangeable bases share one top cover and three buttons:

- **USB-only base** — assembled thickness 12.7 mm, no battery cavity.
- **602040 battery base** — assembled thickness 16.9 mm, fits a 40 × 20 × 5.95 mm LiPo cell.

Main body: 59.2 × 31.2 mm (68.8 mm with the keychain eyelet). Screen aperture 29.5 × 17.9 mm; USB tunnel 9.5 mm. Three M2 self-tapping screws hold the cover.

![Assembled case, battery variant](renders/blocky-arcade-assembled-battery.png)

## Print

- **One-plate prints:** `stl/blocky-arcade-plate-usb.stl` or `stl/blocky-arcade-plate-battery.stl` — five separated parts each.
- **Individual parts** in `stl/`: shared top, either base, both mirror-specific game button caps, reset button (variant D).
- PLA, 0.4 mm nozzle, 0.12–0.16 mm layers, 100% scale. Top cover face-down, bases floor-down, buttons as oriented.
- No supports inside the USB tunnel, button sockets or retaining slots; inspect the slicer preview.
- Clean stringing from button bores, cable entry and cover tabs without changing mating dimensions.

## Assembly

1. Seat the PCB in the chosen base. For the battery version, place an **unpowered, insulated** cell in its space, clear of the USB-end underside components; nothing may take compression.
2. Fit the upper/lower game caps onto their tactile switches — the caps are mirror-specific, keep each on its own side.
3. Insert the reset button into the side slot of the base from the inside, contact shoe facing the reset switch.
4. Lower the shared top over the buttons and PCB; do not force the USB roof past the receptacle.
5. Check the display window, USB insertion and that all three switches click and return.
6. Install three M2 plastic self-tapping screws (~8 mm) at low torque; retest the buttons.

## Battery safety

The 2.50 mm gap is between the battery top and the main PCB support — **not** to the deepest under-PCB component, which extends 3.70 mm below the PCB and must sit outside the battery footprint. Its XY position and wire routing are unmeasured: always dry-fit unpowered first. Never compress, bend or puncture the pouch cell, and do not assume the board's USB-C connector charges a battery — use proper protection/charging hardware.

## Editable CAD

`blocky-arcade-case.scad` is the parametric OpenSCAD source for the approved geometry. Change `part = "assembly_battery";` or pass a `-D` override: `assembly_slim`, `assembly_battery`, `exploded_battery`, `print_slim`, `print_battery`, `top`, `bottom_slim`, `bottom_battery`, `game_button_upper`, `game_button_lower`, `reset_button`.

## Verification status

Every STL is a watertight single body; each plate has exactly five independent, non-overlapping printable parts rebuilt from the approved part STLs. The battery cavity is modeled but **not hardware-tested** — see `VALIDATION.json` for geometry checks and remaining unknowns. Renders in `renders/` show both variants, the exploded view and the dimension sheet.
