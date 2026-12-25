# Wire Color Reader

A pocket tool that tells you what color a wire is. Lay the wire in the groove, shut the lid on it, press a
button, and the screen says **RED**, **BROWN**, **BLUE** and so on in big letters.

It is made for anyone who has trouble telling wire colors apart, for example red from pink or orange from
green with color blindness. It also has a mode for network cable that shows which two pins of an RJ45 plug
the wire belongs in.

![A Wire Color Reader with a green wire under its lid; the screen says GREEN and shows pins 6 and 3](docs/img/wire-color-reader-photo.jpg)

*A green wire from a network cable is under the lid on the right. The screen names it and shows that it goes
to pin 6 of the plug, with its striped mate on pin 3.*

| Ready screen | Network mode: an orange wire goes to pin 2, its striped mate to pin 1 |
|---|---|
| ![Ready screen](docs/img/screen-ready.png) | ![Network mode](docs/img/screen-network-orange.png) |

## What it is made of

- An [Adafruit ESP32-S3 Reverse TFT Feather](https://www.adafruit.com/product/5691) (processor, screen and three buttons)
- A [TCS34725 color sensor board](https://link.amazon/B0c7OmJzR) with its own white LED
- A [1200 mAh LiPo battery](https://www.adafruit.com/product/258), charged over USB-C
- Five short wires, ten small screws, eight small magnets
- A 3D-printed case: [MakerWorld][makerworld], with the design files in [cad/](cad/README.md)

## Where to go next

| I want to... | Go to |
|---|---|
| Build one | [docs/BUILD.md](docs/BUILD.md): parts list, wiring picture, assembly |
| Put the firmware on the Feather | [The web installer](https://djb-rh.github.io/wire-color/), or the `.uf2` file in the [latest release](https://github.com/djb-rh/wire-color/releases/latest) |
| Learn how to use it | [docs/USING.md](docs/USING.md) |
| Print the case | [MakerWorld][makerworld], or the files in [cad/](cad/README.md) |

## How it works

![The case with its lid open, showing the groove](docs/img/wire-color-reader-open.png)

The sensor sits 2 mm under a 0.5 mm slit at the bottom of a V-shaped groove. Its white LED lights the wire
through the slit and the sensor measures the red, green and blue that come back. The lid keeps room light out
and a soft wedge inside it presses the wire onto the slit.

A reading is compared with two wires you show it once: a black one and a white one. That takes out the stray
light inside the case and the tint of the LED, so the same wire gives the same answer every time. The firmware
then names the color from its hue, how strong the color is and how bright it is.

There is no power switch. It goes to sleep after a minute and a button press wakes it.

## Build the firmware yourself

It is a [PlatformIO](https://platformio.org/) project.

```bash
pio run
```

The app image is `.pio/build/feather/firmware.bin`. `tools/release.sh` makes the release files (`dist/`) and
the web installer page (`site/`); `tools/publish_site.sh` pushes that page to GitHub Pages.

| Folder | What is in it |
|---|---|
| `src/` | The firmware: `main.cpp` (sensor, screen, buttons, sleep) and `net.h` (network-cable mode) |
| `docs/` | Build guide, user guide and their pictures |
| `cad/` | The case: OpenSCAD source, STL files and Bambu Studio print projects ([cad/README.md](cad/README.md)) |
| `tools/` | Flashing, logging and screen-capture scripts, the wiring-diagram generator, release scripts |
| `web-installer/` | The installer page that GitHub Pages serves |

Plugged into a computer, the reader prints one CSV line per reading on its USB serial port (115200 baud) and
takes one-letter commands, listed at the top of `src/main.cpp`.

## What it cannot do

- **Striped wires.** The sensor sees whatever part of the stripe lies over the slit. Read the solid wire of
  the pair instead.
- **Fine shades.** It knows eleven names: black, white, grey, brown, red, orange, yellow, green, blue, purple
  and pink. Hot pink can read as red, and a thin dull orange wire can read as brown; when it is unsure it shows
  the second choice in yellow under the name.
- **Bare or tinned wire.** It needs insulation to look at.

## License

[MIT](LICENSE). The pictures of the wiring were drawn from Adafruit's published board files for the Feather.

[makerworld]: https://makerworld.com/en/models/3916295-wire-color-sensor-device#profileId-4549907 "Wire Color Sensor Device on MakerWorld"
