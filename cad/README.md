# The case

Everything needed to print the case, or to change it. For how the parts go together see the
[build guide](../docs/BUILD.md). The same case is on
[MakerWorld](https://makerworld.com/en/models/3916295-wire-color-sensor-device#profileId-4549907) as a ready-to-print model.

![The case with its lid open](../docs/img/wire-color-reader-open.png)

## Files

| File | What it is |
|---|---|
| `case.scad` | The whole case as one [OpenSCAD](https://openscad.org/) model. No other files are needed to open it. |
| `stl/case/v2/` | Each part as an STL, already turned the way it prints. |
| `3mf/*.3mf` | Two ready-made Bambu Studio projects for a Bambu Lab H3C. |
| `3mf/*.toml`, `3mf/*.summary.md` | The job files the two projects were built from, and a summary of what is in each. |

## The parts

The file names use the model's own part names. This is what they are called in the build guide:

| STL file | Part | Prints with | How many |
|---|---|---|---|
| `wirecolor_v2_tub.stl` | Body | Back on the bed | 1 |
| `wirecolor_v2_lid.stl` | Lid | Outer face on the bed | 1 |
| `wirecolor_v2_block.stl` | Scan cap (the nose piece with the groove) | Groove face on the bed | 1 |
| `wirecolor_v2_door.stl` | Scan cap lid | Outer face on the bed | 1 |
| `wirecolor_v2_cap.stl` | Button cap | Wide base on the bed | 3 |
| `wirecolor_v2_presser.stl` | Wire presser | Bar on the bed, wedge up | 1 |
| `wirecolor_v2_pressers.stl` | Two wire pressers together (one is a spare) | | |
| `wirecolor_v2_plate.stl` | Every part laid out on one plate, for a quick look | | |

## Print settings

| Print | Parts | Material | Settings |
|---|---|---|---|
| `3mf/wirecolor_case_rigid_parts_PLA-matte-black_H3C.3mf` | Body, lid, scan cap, scan cap lid, three button caps | Matte black PLA | 0.20 mm layers, 0.4 mm nozzle, no supports |
| `3mf/wirecolor_pressers_TPU-for-AMS_H3C.3mf` | Two wire pressers | TPU of about 68D hardness (Bambu "TPU for AMS") | 0.12 mm layers, 0.4 mm nozzle, Arachne wall generator, no supports |

The presser needs the fine layers and the Arachne wall generator. Its tip is two ridges about 0.4 mm wide
around a shallow cup, and coarser settings fill the cup in or leave it out.

The scan cap, the scan cap lid and the presser must be black, and matte if you can: a light or glossy part
around the sensor sends stray light back into it. The body, the lid and the button caps can be any color.

On another printer, load the STL files and use the settings in the table. The two project files slice without
errors in Bambu Studio, but they have not yet been printed exactly as packaged.

## Changing the model

`case.scad` has its measurements at the top and a `part` variable that picks what to draw: `assembly`, `open`,
`tub`, `lid`, `block`, `door`, `cap`, `presser`, `pressers`, `plate` or one of the `section` cut-aways.

To export one part from the command line:

```bash
openscad -D 'part="tub"' -o tub.stl cad/case.scad
```

Fits that were tuned by printing (magnet pockets, screw pilots, button-cap clearance) carry a comment that says
what the earlier value was and why it changed. They were tuned on PLA with a 0.4 mm nozzle.
