# Build a Wire Color Reader

You need to solder ten joints (five wires, two ends each), print seven small parts and drive ten screws.
Allow an evening.

![A finished reader with a green wire under its lid](img/wire-color-reader-photo.jpg)

## 1. Parts

| Qty | Part | Notes | Where |
|---|---|---|---|
| 1 | Adafruit ESP32-S3 Reverse TFT Feather | Product 5691. Do not solder its header pins on. | [adafruit.com/product/5691](https://www.adafruit.com/product/5691) |
| 1 | TCS34725 color sensor board | The 20 x 20 mm purple board with a white LED and seven pads: LED, INT, SDA, SCL, 3V3, GND, VIN. Do not solder its header pins on. | [Amazon](https://link.amazon/B0c7OmJzR) |
| 1 | LiPo battery, 3.7 V 1200 mAh | Adafruit product 258: about 62 x 34 x 5 mm, with the JST-PH plug the Feather takes. | [adafruit.com/product/258](https://www.adafruit.com/product/258) |
| 5 | Thin hookup wire, about 100 mm (4 in) each | 28 or 30 AWG stranded with silicone insulation is easiest. Any colors. | any supplier |
| 6 | M2.5 x 6 mm pan-head machine screws | Four hold the lid, two hold the scan cap. | any supplier |
| 4 | M2 x 5 mm screws | They hold the Feather to the lid. Self-tapping screws for plastic are best; 6 mm is the longest that fits. | any supplier |
| 4 | Disc magnets, 5 mm x 3 mm | For the back, so the reader sticks to a toolbox. The pockets fit discs that measure 5.0 x 2.8 mm. | any supplier |
| 4 | Disc magnets, 5 mm x 1.75 mm | They latch the lid over the wire. A 5 x 2 mm disc also fits its pocket. | any supplier |
| 1 | 32 mm (1.25 in) of 1.75 mm printer filament | The hinge pin. | from the spool |
| 1 set | The printed case | Seven rigid parts and one soft presser. | [MakerWorld][makerworld] or [cad/](../cad/README.md) |

A battery from another maker may have its plug wired the other way round. Check that its red wire lines up
with the **+** printed beside the Feather's battery socket before you plug it in.

**Tools:** soldering iron and solder, wire cutters and strippers, a small Phillips screwdriver, a paperclip.
For the first calibration you also need a piece of **black** insulated wire and a piece of **white** one.

## 2. Print the case

Get the files from [MakerWorld][makerworld], or from the [cad folder](../cad/README.md) of this
repository (STL files, Bambu Studio projects and the OpenSCAD source). There are two prints.

| Print | Parts | Material | Settings |
|---|---|---|---|
| Rigid parts | Body, lid, scan cap, scan cap lid, three button caps | Matte black PLA | 0.20 mm layers, no supports |
| Presser | Two wire pressers (one is a spare) | TPU, about 68D hardness (Bambu "TPU for AMS") | 0.12 mm layers, Arachne wall generator |

The parts around the sensor must be **black**, and matte if you can: the scan cap, the scan cap lid and the
presser. A light or glossy part there sends stray light back into the sensor. The body, the big lid and the
button caps can be any color; the reader in the photo above has a green lid on a grey body. Black all over is
the simplest choice, and it is how the ready-made print project is set up.

![The case with its lid open, showing the groove](img/wire-color-reader-open.png)

The parts are already turned the way they print. Do not use supports.

## 3. Put the firmware on the Feather first

Do this before you solder anything, so you know the board works. It needs only a USB-C cable.
Follow [section 7](#7-install-the-firmware), then come back here. With no sensor connected yet the screen will
say **NO SENSOR**; that is what you want to see at this stage.

## 4. Wiring

Five wires join the Feather to the sensor board. The battery plugs into the Feather's socket.

![Wiring diagram](img/wiring.png)

| Wire | Feather pad | Sensor pad | What it carries |
|---|---|---|---|
| 1 | **3V** | **VIN** | Power |
| 2 | **GND** | **GND** | Ground |
| 3 | **SDA** | **SDA** | Data |
| 4 | **SCL** | **SCL** | Clock |
| 5 | **D5** (marked **5**) | **LED** | Turns the sensor's white LED on and off |

The sensor's **INT** and **3V3** pads stay empty. So does the Feather's STEMMA QT socket.

The wire colors in the picture are only there to tell the wires apart on the page. Use any wire you have.
If you cannot tell wire colors apart, use one color for all five and do them one at a time: solder one end,
follow that same wire to the other board, solder it, then start the next.

How to solder them so everything fits in the case:

1. Cut five wires about **100 mm (4 in)** long and strip 2 mm at each end.
2. **Sensor board:** push each wire in from the **back** (the bare side) and solder it on the **front** (the
   side with the parts). Trim what sticks out so no joint stands more than 2 mm above the board. The scan cap
   sits close over it.
3. **Feather:** push each wire in from the **back** (the side without the screen) and solder it on the
   screen side. Keep the iron away from the edge of the screen, and keep these joints under 1.5 mm tall:
   a button cap sits just above them.
4. Go by the names printed beside the pads on your boards. The Feather has two pads marked 3V. Use the one
   next to GND, as in the picture.

Plug the Feather into USB. The screen should now say **READY** and not **NO SENSOR**. If it says NO SENSOR,
check the five wires against the table.

## 5. Magnets

Every magnet pocket has a 2 mm hole behind it. If a magnet goes in wrong, push it back out through that hole
with the paperclip.

1. **Back of the body:** press the four **5 x 3 mm** magnets into the four pockets on the outside of the back.
   Lay the body on a hard table and push until each one stops just below the surface. They can face either
   way.
2. **Latch:** the four **5 x 1.75 mm** magnets go in two pairs: two in the top of the scan cap (the face with
   the groove) and two in the inside face of the scan cap lid. Each pair must **pull together**, so do this:
   - Press one magnet into each of the scan cap's two pockets.
   - Let a second magnet jump onto each of them. It now sits the right way up.
   - Mark the top of each loose magnet with a pen, lift it off, and press it into the lid's pocket
     **with the mark going in first**, so the marked face ends up at the bottom of the pocket.
   - Close the lid on the cap by hand. It should pull shut. If it pushes away, push that magnet out and
     turn it over.

If a magnet is loose in its pocket, a small drop of superglue holds it.

## 6. Assembly

![The finished reader, closed](img/wire-color-reader-closed.png)

1. **Presser into the lid.** Push the TPU presser's flat bar into the slot on the inside of the scan cap lid.
   The pointed wedge faces out, toward the groove.
2. **Hinge.** Hold the scan cap lid's knuckle between the two ears at the front of the body and push the 32 mm
   piece of filament through all three. It is a snug fit in the knuckle and loose in the ears. If it will not
   go, run a 2 mm drill bit through the knuckle by hand.
3. **Buttons and Feather onto the lid.** Lay the big lid face down. Drop the three button caps into their
   holes, wide base toward you. Lay the Feather on the four posts, **screen down**, with its USB-C socket at
   the end that has the tab. Fix it with the four **M2** screws. Stop as soon as each is snug: the posts are
   plastic.
4. **Sensor into the nose.** Lower the sensor board into the pocket in the nose of the body, **parts facing
   up**, with its **row of pads toward the body** (the hinge end). Its wires drop under the board and come
   back into the body through the slot in the wall between nose and body.
5. **Scan cap.** Hook the scan cap's lip under the ledge at the tip of the nose, then swing its other end down
   under the hinge until it sits flat on the sensor. Turn the body over and drive two **M2.5 x 6** screws up
   through the back of the nose into the cap.
6. **Battery.** Lay the battery flat on the floor of the body with its wires at the nose end, and run its
   lead back along the side to the Feather's socket. Plug it in. The screen comes on.
7. **Close it.** Turn the lid over onto the body, USB-C socket into its notch at the tail. Tuck the spare wire
   beside the Feather, not on top of the battery. The tongue on the lid closes the wire slot. Fix the lid with
   four **M2.5 x 6** screws in the corners.

## 7. Install the firmware

There are two ways. Neither erases a calibration you have already done.

### With the web installer

1. Open **<https://djb-rh.github.io/wire-color/>** in **Chrome or Edge on a computer**. Safari and Firefox
   cannot do this.
2. Connect the Feather with a USB-C cable.
3. Put the Feather into its loader: **hold the D0 button, press Reset once, then let go of D0.** The screen
   goes dark. (On a finished reader, D0 is the button nearest the top of the screen when the USB socket is on
   your left, and Reset is the small hole beside the screen: press it gently with a paperclip.)
4. Click **Install** on the page and pick the port named **USB JTAG/serial debug unit**.
5. When the page says it is done, **press Reset once**. The reader starts.

### By drag and drop

1. Download `wire-color-<version>.uf2` from the
   [latest release](https://github.com/djb-rh/wire-color/releases/latest).
2. Connect the Feather with a USB-C cable and **press Reset twice, quickly**. A drive named **FTHRS3BOOT**
   appears on the computer.
3. Drag the `.uf2` file onto that drive. The Feather restarts by itself when the copy ends. A Mac may then
   complain that the disk was not ejected properly; ignore that.

If the board does not start after either method, restore it with Adafruit's
[factory reset](https://learn.adafruit.com/esp32-s3-reverse-tft-feather/factory-reset) and install again.

## 8. Calibrate it once

A new reader shows **not calibrated**, and puts a **?** after every color name, until you do this. You need a
black wire and a white wire. Shut the lid on the wire each time.

1. **Hold D0** (the top button) for two seconds. The screen says **CAL 1 of 3**.
2. Lay the **black** wire in the groove, shut the lid, press **D1** (the middle button).
3. Lay the **white** wire in the groove, shut the lid, press **D1**.
4. Take the wire out, shut the lid on the **empty** groove, press **D1**.

That is all. The calibration is kept when the battery runs flat and when you update the firmware. Do it again
if you reprint the scan cap, its lid or the presser.

Now read [how to use it](USING.md).

## If something is wrong

| What you see | What to do |
|---|---|
| **NO SENSOR** | One of the five wires is on the wrong pad or has a bad joint. Check SDA and SCL first: they are easy to swap. |
| A **?** after the color name | It is not calibrated. See section 8. |
| **TOO BRIGHT** | Light is getting in. Shut the scan cap lid fully; check the scan cap and its lid are black. |
| Every wire reads **BLACK** | The wire is not sitting on the slit, or the sensor's LED wire (D5 to LED) is loose. |
| Nothing on the screen | Press the middle button to wake it. If it stays dark, charge it over USB-C for a while. |
| The lid will not stay shut | A latch magnet is the wrong way up. See section 5. |

[makerworld]: https://makerworld.com/en/models/3916295-wire-color-sensor-device#profileId-4549907 "Wire Color Sensor Device on MakerWorld"
