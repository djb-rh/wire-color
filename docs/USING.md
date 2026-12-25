# How to use the Wire Color Reader

![Ready screen](img/screen-ready.png)

## The buttons

Hold the reader so the screen reads the right way up. The USB socket is then on your left and the three
buttons are in a column beside the screen.

| Button | Press it | Hold it for two seconds |
|---|---|---|
| **Top** (D0) | Live mode on or off: it keeps reading by itself | Calibrate |
| **Middle** (D1) | **Read the wire** | |
| **Bottom** (D2) | Switch between any-wire mode and network mode | In network mode: switch between T-568B and T-568A |

The screen names the buttons D0, D1 and D2.

There is no power switch. The reader goes to sleep one minute after the last button press. Press the
**middle** button to wake it and read at once, or the **bottom** button to just wake it.

## Read a wire

1. Open the small lid on the nose.
2. Lay the wire across the nose, in the groove. It only needs to reach across; the end can stay in a bundle.
3. Shut the lid on it. Magnets hold it. On a wire thicker than about 2 mm the lid will not latch: hold it down.
4. Press the **middle** button.

The color's name appears in large letters: BLACK, WHITE, GREY, BROWN, RED, ORANGE, YELLOW, GREEN, BLUE, PURPLE
or PINK.

- A **yellow line under the name**, such as "or ORANGE", means the reading was close to a second color. Seat
  the wire again and take another reading; if both readings agree, trust the big name.
- **NO WIRE** means the groove looks empty. Check the wire lies over the slit in the middle of the groove.
- **A ? after the name** means the reader has not been calibrated. See [the build guide](BUILD.md#8-calibrate-it-once).
- The small numbers under the name are the raw measurement. You can ignore them.

It is made for insulated wire from about 0.7 mm to 3.5 mm across. A very thin wire has to sit right over the
slit or it reads as black.

## Network cable mode

Press the **bottom** button to switch to network mode. The screen shows an RJ45 plug the way you hold it while
you load the wires: seen from the cable end, contacts up, clip down, pin 1 on the left.

![Network mode: orange](img/screen-network-orange.png)

1. Strip the outer jacket and untwist each pair most of the way, leaving a little twist so you still know
   which two wires belong together.
2. Read only the **solid-colored** wire of a pair. The screen names its color and lights the two pins for that
   pair: one for the solid wire, one for its striped mate.
3. Put the solid wire in the pin marked **solid** and the wire that was twisted with it in the pin marked
   **stripe**.

If you read a striped wire by mistake, the screen says **STRIPED: READ ITS SOLID MATE**. Stripes cannot be
read: the sensor only sees whichever part of the stripe lies over the slit.

The top of the screen shows the wiring standard, **T568B** or **T568A**. Hold the **bottom** button for two
seconds to change it. The choice is remembered.

![All the network-mode screens](img/screen-network-all.png)

## Live mode

Press the **top** button and the reader keeps taking readings by itself, which is handy when you are sorting
through a handful of wires. Press the middle button to stop. It does not go to sleep while live mode is on, so
turn it off when you are done.

## Battery and charging

The top right corner of the screen shows the battery level. A **+** in front of the number means it is plugged
in. The number turns yellow below 15 %.

Charge it through the USB-C socket at the tail, from a computer or a phone charger.

## Calibrating again

Hold the **top** button for two seconds and follow the screen: a black wire, a white wire, then the empty
groove, shutting the lid and pressing the middle button each time. The bottom button cancels. Full steps are in
[the build guide](BUILD.md#8-calibrate-it-once).

Calibrate again if colors start reading wrong, or after you change any printed part of the nose.

## Things it gets wrong

- **Hot pink** can read as RED.
- **A thin, dull orange wire** can read as BROWN, and the other way round. It shows the other choice in yellow.
- **Striped or banded wires** give whichever color lies over the slit.
- **Bare, tinned or enamelled wire** has no insulation color to read.
- **Faded or dirty insulation** reads as what it looks like now, not what it was.

Take a second reading whenever the answer matters.

## Updating the firmware

Use [the web installer](https://djb-rh.github.io/wire-color/) or the `.uf2` file from the
[latest release](https://github.com/djb-rh/wire-color/releases/latest). Steps for both are in
[the build guide](BUILD.md#7-install-the-firmware). An update keeps your calibration.
