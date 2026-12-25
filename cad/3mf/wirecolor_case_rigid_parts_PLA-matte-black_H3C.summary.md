# Build summary: wirecolor_case_rigid_parts_PLA-matte-black_H3C.3mf

- Printer: Bambu Lab H3C 0.4 nozzle
- Process: 0.20mm Standard @BBL H3C
- Plate: Textured PEI
- Bambu Studio: 2.9.2 (build 62)
- Profiles: 02.09.00 (build 93) from the Studio data folder
- Job file: wirecolor_case_rigid_parts_PLA-matte-black_H3C.toml

## Job settings (overrides of the process preset)

- `sparse_infill_pattern` = `zig-zag`

## Filament slots

1. Bambu PLA Matte @BBL H3C, color #000000, nozzle 220 C, bed 55 C

## Objects and parts

- Tub (back on the bed): plate 1, 1 copy, 98.9 x 45.2 x 20.6 mm
    - part Part 1: filament 1, type normal_part
- Lid (outer face on the bed): plate 1, 1 copy, 69.2 x 43.16 x 14.5 mm
    - part Part 1: filament 1, type normal_part
- Scan cap (groove face on the bed): plate 1, 1 copy, 27.8 x 23.9 x 4.5 mm
    - part Part 1: filament 1, type normal_part
- Scan cap lid (outer face on the bed): plate 1, 1 copy, 29.1 x 24.2 x 5.2 mm
    - part Part 1: filament 1, type normal_part
- Button cap: plate 1, 3 copies, 5.8 x 5.2 x 4.8 mm
    - part Part 1: filament 1, type normal_part

## Orientation


```toml
[orientation."Tub (back on the bed)"]
mesh = ["wirecolor_v2_tub.stl"]
units = "mm"
rotate_deg = [0, 0, 0]
order = "X, then Y, then Z, about the fixed plate axes (R = Rz Ry Rx)"
matrix = [1, 0, 0,  0, 1, 0,  0, 0, 1]
build_dir_in_mesh = [0, 0, 1]
size_on_plate_mm = [98.9, 45.2, 20.6]
layer_height = 0.2
filament = { slot = 1, type = "PLA" }
wall_loops = 2
outer_wall_line_width = 0.42
inner_wall_line_width = 0.45
top_shell_layers = 5
bottom_shell_layers = 3
sparse_infill_density = "15%"
sparse_infill_pattern = "zig-zag"
builder = "2.2.0"
```

```toml
[orientation."Lid (outer face on the bed)"]
mesh = ["wirecolor_v2_lid.stl"]
units = "mm"
rotate_deg = [0, 0, 0]
order = "X, then Y, then Z, about the fixed plate axes (R = Rz Ry Rx)"
matrix = [1, 0, 0,  0, 1, 0,  0, 0, 1]
build_dir_in_mesh = [0, 0, 1]
size_on_plate_mm = [69.2, 43.16, 14.5]
layer_height = 0.2
filament = { slot = 1, type = "PLA" }
wall_loops = 2
outer_wall_line_width = 0.42
inner_wall_line_width = 0.45
top_shell_layers = 5
bottom_shell_layers = 3
sparse_infill_density = "15%"
sparse_infill_pattern = "zig-zag"
builder = "2.2.0"
```

```toml
[orientation."Scan cap (groove face on the bed)"]
mesh = ["wirecolor_v2_block.stl"]
units = "mm"
rotate_deg = [0, 0, 0]
order = "X, then Y, then Z, about the fixed plate axes (R = Rz Ry Rx)"
matrix = [1, 0, 0,  0, 1, 0,  0, 0, 1]
build_dir_in_mesh = [0, 0, 1]
size_on_plate_mm = [27.8, 23.9, 4.5]
layer_height = 0.2
filament = { slot = 1, type = "PLA" }
wall_loops = 2
outer_wall_line_width = 0.42
inner_wall_line_width = 0.45
top_shell_layers = 5
bottom_shell_layers = 3
sparse_infill_density = "15%"
sparse_infill_pattern = "zig-zag"
builder = "2.2.0"
```

```toml
[orientation."Scan cap lid (outer face on the bed)"]
mesh = ["wirecolor_v2_door.stl"]
units = "mm"
rotate_deg = [0, 0, 0]
order = "X, then Y, then Z, about the fixed plate axes (R = Rz Ry Rx)"
matrix = [1, 0, 0,  0, 1, 0,  0, 0, 1]
build_dir_in_mesh = [0, 0, 1]
size_on_plate_mm = [29.1, 24.2, 5.2]
layer_height = 0.2
filament = { slot = 1, type = "PLA" }
wall_loops = 2
outer_wall_line_width = 0.42
inner_wall_line_width = 0.45
top_shell_layers = 5
bottom_shell_layers = 3
sparse_infill_density = "15%"
sparse_infill_pattern = "zig-zag"
builder = "2.2.0"
```

```toml
[orientation."Button cap"]
mesh = ["wirecolor_v2_cap.stl"]
units = "mm"
rotate_deg = [0, 0, 0]
order = "X, then Y, then Z, about the fixed plate axes (R = Rz Ry Rx)"
matrix = [1, 0, 0,  0, 1, 0,  0, 0, 1]
build_dir_in_mesh = [0, 0, 1]
size_on_plate_mm = [5.8, 5.2, 4.8]
layer_height = 0.2
filament = { slot = 1, type = "PLA" }
wall_loops = 2
outer_wall_line_width = 0.42
inner_wall_line_width = 0.45
top_shell_layers = 5
bottom_shell_layers = 3
sparse_infill_density = "15%"
sparse_infill_pattern = "zig-zag"
builder = "2.2.0"
```

## Layer G-code

None.

## Warnings

- [[object]] #5 part #1 (wirecolor_v2_cap.stl): the largest side is 5.80 mm (147 mm if it was drawn in inches, which still fits the bed). If the model is in inches, write units = "inch" under its [[object.part]]. The builder never rescales on its own.

## Studio slice check

- Result: Studio sliced it: 1 plate(s), no error
- plate 1: print time 57m 44s, filament 29.66 g

| Plate | Print time | Slot | Colour | Grams | Metres |
| --- | --- | --- | --- | --- | --- |
| 1 | 57m 44s | 1 | #000000 | 29.66 | 9.34 |
