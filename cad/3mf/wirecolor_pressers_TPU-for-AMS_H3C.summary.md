# Build summary: wirecolor_pressers_TPU-for-AMS_H3C.3mf

- Printer: Bambu Lab H3C 0.4 nozzle
- Process: 0.12mm High Quality @BBL H3C
- Plate: Textured PEI
- Bambu Studio: 2.9.2 (build 62)
- Profiles: 02.09.00 (build 93) from the Studio data folder
- Job file: wirecolor_pressers_TPU-for-AMS_H3C.toml

## Job settings (overrides of the process preset)

- `wall_generator` = `arachne`

## Filament slots

1. Bambu TPU for AMS @BBL H3C, color #000000, nozzle 230 C, bed 35 C

## Objects and parts

- Wire presser (bar on the bed): plate 1, 2 copies, 5 x 23.5 x 3.9 mm
    - part Part 1: filament 1, type normal_part

## Orientation


```toml
[orientation."Wire presser (bar on the bed)"]
mesh = ["wirecolor_v2_presser.stl"]
units = "mm"
rotate_deg = [0, 0, 0]
order = "X, then Y, then Z, about the fixed plate axes (R = Rz Ry Rx)"
matrix = [1, 0, 0,  0, 1, 0,  0, 0, 1]
build_dir_in_mesh = [0, 0, 1]
size_on_plate_mm = [5, 23.5, 3.9]
layer_height = 0.12
filament = { slot = 1, type = "TPU-AMS" }
wall_loops = 2
outer_wall_line_width = 0.42
inner_wall_line_width = 0.45
top_shell_layers = 5
bottom_shell_layers = 5
sparse_infill_density = "15%"
sparse_infill_pattern = "gyroid"
builder = "2.2.0"
```

## Layer G-code

None.

## Warnings

None.

## Studio slice check

- Result: Studio sliced it: 1 plate(s), no error
- plate 1: print time 13m 5s, filament 0.67 g

| Plate | Print time | Slot | Colour | Grams | Metres |
| --- | --- | --- | --- | --- | --- |
| 1 | 13m 5s | 1 | #000000 | 0.67 | 0.22 |
