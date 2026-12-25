# MIDI Hub case

[Back to the main README](../README.md) · [MIDI Hub PCB on OSHWLab](https://oshwlab.com/markus_jidoka/project_zgwpapcz) · [MIDI bridge guide](../LCD_Wizard_MIDI_Bridge/README.md)

A 3D-printed desktop case for the **ESP32-S3 MIDI Hub**: the hub PCB, its sockets, the 2" Waveshare touchscreen board and an optional battery. It is two printed parts and four screws.

![The MIDI Hub case with its main parts named](images/01-overview.png)

> **Status: designed on screen, not printed or tested yet.** The parts have been checked for collisions, closed and while the top lifts off, and both are shaped to print without supports. Read [What still needs proving](#10-what-still-needs-proving) before you print.

**Open the [interactive floorplan](floorplan.html)**: on GitHub, open that link, press **Download raw file**, then open the downloaded file in your browser. Click any part to see what it does, why it is made that way and what it joins to. You can also follow MIDI in, MIDI out, the power, the push of a plug or the assembly order. It works offline.

## Contents

1. [What it has to do](#1-what-it-has-to-do)
2. [Floorplan: every part](#2-floorplan-every-part)
3. [Main sizes](#3-main-sizes)
4. [The ports](#4-the-ports)
5. [The base](#5-the-base)
6. [The top shell](#6-the-top-shell)
7. [Printing it](#7-printing-it)
8. [BOM](#8-bom)
9. [Building it](#9-building-it)
10. [What still needs proving](#10-what-still-needs-proving)
11. [Files](#11-files)

---

## 1. What it has to do

![The case cut through the middle of the MIDI IN socket](images/04-section.png)

- **Fit the real board.** It is built around the v1.0 PCB layout and the makers' drawings.
- **Keep the ports flush** with the outside, so any lead plugs straight in.
- **Hold the PCB firmly** when leads are pushed in and pulled out.
- **Match the console.** Walnut and cream, with air slots like a level meter.
- **Be easy to print and open.** Two parts, no supports, no glue.

From the top down: glass, screen board, pin headers, hub PCB, sockets, battery, floor.

## 2. Floorplan: every part

![Every part pulled apart and numbered](images/09-exploded.png)

The numbers are the same here, in the [interactive floorplan](floorplan.html) and in the BOM.

| No. | Part | Made or bought | What it does |
|---|---|---|---|
| 1 | **Top shell** | Printed | Frames the screen, covers the boards and closes the case. |
| 2 | **Touchscreen board** | Bought | Runs the bridge, joins the Wi-Fi and shows the control panel. |
| 3 | **Pin headers** | Bought | Join the screen board to the hub PCB. |
| 4 | **MIDI Hub PCB** | Bought | Carries the MIDI circuits, the sockets and the power parts. |
| 5 | **MIDI IN and MIDI OUT** | On the PCB | Full-size MIDI in from the instrument and out to the computer or other gear. |
| 6 | **3.5 mm MIDI IN and OUT** | On the PCB | The same MIDI connections for TRS leads. |
| 7 | **5V DC jack** | On the PCB | Powers the hub from a 5 V supply. |
| 8 | **USB-C socket** | On the screen board | Powers and flashes the screen board. |
| 9 | **Battery (optional)** | Bought | Runs the hub without a power lead. |
| 10 | **Battery strap** | Bought | Holds the battery down. |
| 11 | **Base** | Printed | Holds the PCB, the battery and all the sockets. |
| 12 | **Posts and pegs** | Part of the base | Support the PCB and stop it sliding. |
| 13 | **Hold-down fingers** | Part of the top shell | Stop the PCB lifting. |
| 14 | **Four screws** | Bought | Join the base to the top shell. |
| 15 | **Four rubber feet** | Bought | Stop the hub sliding on the desk. |

## 3. Main sizes

![Main sizes from the front and the MIDI side](images/10-sizes.png)

| | Size |
|---|---|
| Length | 83 mm |
| Width | 66 mm |
| Height | 46 mm, plus about 2 mm for the feet |
| Printed plastic | about 57 g |

### Where the sizes came from

| Thing it is built around | Size | Where it came from | What it decided |
|---|---|---|---|
| Hub PCB v1.0 | 81.28 × 45.72 mm | OSHWLab layout | Length of the case, the posts and the pegs |
| 5-pin DIN sockets (SDS-50J) | 20 × 21.1 mm face | Maker's drawing | Height of the base and the MIDI openings |
| Screen board | Glass 58.8 × 37.1 mm, board 48.2 × 35 mm | Waveshare's drawing | The window and the top shell |
| 5V DC jack (DC-005) | 9 × 11 mm face | Layout and typical size | Its opening |
| 3.5 mm jacks (PJ-327C-4A) | 5 mm tall (**estimate**) | Place from the layout, height assumed | Their openings |
| Gap between the two boards | 11 mm (**estimate**) | Standard pin headers | Height of the top shell |

## 4. The ports

![The MIDI side of the case](images/05-midi-side.png)
![The power side of the case](images/06-power-side.png)

| Port | Where | How it sits |
|---|---|---|
| **MIDI IN and MIDI OUT**, 5-pin DIN | One end | Level with the outside |
| **MIDI IN and OUT**, 3.5 mm TRS | Other end | Level with the outside, to about 0.4 mm |
| **5V DC** | Other end | Level with the outside, to about 0.4 mm |
| **USB-C** | Above the 5V DC jack | About 5 mm behind its opening |
| **BOOT and RST** | Each side of the USB-C | Pressed with a pin or paper clip |

**Why is the USB-C set back?** The socket is on the screen board, and the screen glass sticks out past it, so the wall cannot reach it. The opening is 14 × 8.4 mm, which lets the body of a normal USB-C plug go in.

The v1.0 board has no separate MIDI THRU socket, so the case has no THRU opening.

## 5. The base

![Inside the base with the battery fitted](images/03-inside-the-base.png)
![The boards sitting in the base with the top off](images/02-lid-off.png)

| Decision | Why |
|---|---|
| **Openings are open at the top** | The finished PCB, sockets and all, drops straight in from above. |
| **Six posts along the edges** | The PCB has a bare strip along both long edges, so it is held there and not on any parts. |
| **Three pegs through the PCB's holes** | They take the push and pull of the plugs. |
| **No peg in the fourth hole** | The isolated power module is right beside it. |
| **Battery flat on the floor** | It keeps clear of everything on the PCB above. |
| **Strap over the battery** | A loose cell could fall against the live test points. |
| **Level-meter air slots** | They let warm air out and match the console. One is only a groove, because a post is behind it. |

![Underneath the case](images/07-underneath.png)

The screws go in from underneath, and the strap lies in a channel so the case still sits flat.

## 6. The top shell

![Inside the top shell](images/08-top-shell-inside.png)

| Decision | Why |
|---|---|
| **Sides slope at about 45°** | It prints face down without supports. |
| **1.5 mm lip round the window** | It covers the edge of the glass and stops the screen being pulled out. |
| **0.4 mm of space round the glass** | Room for small differences between printers. |
| **Strips over the ports** | They cover the edge of the PCB and carry the MIDI IN and MIDI OUT labels. |
| **Six fingers** | They stop 0.15 mm above the PCB, so it cannot lift. |
| **A step at the USB end** | Room for the USB lead. |

### Ideas that were dropped

| Idea | Why it went |
|---|---|
| Sockets behind round holes in the wall | The ports were set back inside the case, which looked wrong. |
| Holding the PCB only by its edges | Pushing a plug in could have moved it, so the pegs were added. |

## 7. Printing it

Both files are already turned the right way up and **need no supports**.

| File | Plastic | Walls | Infill | Which side is down |
|---|---|---|---|---|
| `01-base.stl` | PETG, walnut brown, about 37 g | 3 | 20% | Bottom |
| `02-top-shell.stl` | PETG, cream, about 20 g | 3 | 20% | Screen side |

- Layer height is 0.2 mm.
- `both-parts-plate.3mf` has both parts on one 256 × 256 mm bed. For two colours, print the two STL files separately.
- **Fitting a battery?** Use a flame-rated filament (UL94 V-0) for the base.
- **Print the top shell first.** It uses the least plastic, and you can try the screen in it straight away.

| | |
|---|---|
| ![The printed base](images/20-part-base.png) | ![The printed top shell, upside down](images/21-part-top-shell.png) |

## 8. BOM

Also in [`BOM.csv`](BOM.csv). The parts on the PCB are in the PCB's own BOM on [OSHWLab](https://oshwlab.com/markus_jidoka/project_zgwpapcz).

| No. | Part | Made or bought | Qty | Size or model | Used for | Size is |
|---|---|---|---|---|---|---|
| 11 | Base | Printed | 1 | 01-base.stl, PETG, about 37 g | Holds the PCB, battery and sockets | Design size |
| 1 | Top shell | Printed | 1 | 02-top-shell.stl, PETG, about 20 g | Frames the screen and closes the case | Design size |
| 4 to 7 | MIDI Hub PCB v1.0 with its sockets fitted | Bought | 1 | 81.28 x 45.72 mm, [OSHWLab](https://oshwlab.com/markus_jidoka/project_zgwpapcz) | MIDI and power | PCB layout and maker drawing for the DIN sockets; 3.5 mm jack height is an estimate |
| 2, 8 | Waveshare ESP32-S3-Touch-LCD-2 | Bought | 1 | Glass 58.8 x 37.1 mm, board 48.2 x 35 mm | Controller and touchscreen | Maker drawing |
| 3 | Female pin header, 14-way, 2.54 mm | Bought | 2 | About 8.5 mm tall, so the two boards are 11 mm apart | Joins the two boards | Estimate, measure the gap |
| 14 | M3 x 10 mm button or pan head screw | Bought | 4 | Head no wider than 6 mm | Joins the two halves | Design size |
| 15 | Stick-on rubber foot | Bought | 4 | 10 mm across, about 3 mm thick | Grip | Design size |
| 9 | Protected single-cell LiPo battery (optional) | Bought | 1 | No bigger than 40 x 30 x 8 mm, 3.7 V, JST-PH 2-pin plug | Running without a lead | Check the part you buy |
| 10 | Hook-and-loop strap (only with a battery) | Bought | 1 | 12 mm wide, about 1 mm thick, about 100 mm long | Holds the battery down | Design size |

## 9. Building it

> **Check this first.** This case is designed for the screen board plugged into the **underside** of the hub PCB: the side with no sockets, with the screen facing away from them. That is how the pin names line up on the v1.0 layout. On the other side the two rows of pins would swap, which puts 5V on VBAT. Check the pin names on both boards before you connect power.

**Join the boards**

1. Solder the two female headers to the side of the hub PCB that has no sockets.
2. Plug the screen board in with its USB-C at the same end as the 5V DC jack.
3. Measure the gap between the two boards. The case is made for 11 mm.
4. Test the hub on the bench before it goes in the case.

**Prepare the base**

5. Stick the four rubber feet into the round pockets.
6. If you use a battery, thread the strap through its two slots, lay the battery between the low corners and close the strap over it. Hold it snugly, without squeezing the cell.

**Put it together**

7. If you use a battery, check its plug against the **−** and **+** marks beside the BATTERY connector, then plug it in. Battery makers do not all wire the plug the same way.
8. Lower the boards straight down. The sockets drop into their openings and the three pegs go through the holes in the PCB. Keep the battery wires away from the posts.
9. Lower the top shell straight down over the screen.
10. Turn it over and fit the four M3 × 10 screws. Tighten them gently, because they cut their own thread in the plastic.

To open it, take out the four screws and lift the top straight off.

## 10. What still needs proving

Nothing here has been printed yet, and PCB v1.0 has not been tested on a real board.

| Check | Why |
|---|---|
| Which side the screen board plugs into | See the note in [Building it](#9-building-it). |
| The gap between the boards is 11 mm | Longer headers need a taller top shell. |
| The height of the 3.5 mm jacks | Assumed to be 5 mm. |
| Your USB-C lead fits the opening | Some plugs have extra-large bodies. |
| The pegs fit the holes | 2.7 mm pegs in holes measured as about 3.05 mm on the layout. |

Have someone qualified check the design before you use it, especially with a battery.

## 11. Files

| File | What it is |
|---|---|
| [`floorplan.html`](floorplan.html) | Interactive floorplan |
| [`print-files/`](print-files/) | Two STL files, and one 3MF plate with both |
| [`cad/midi-hub-case-assembly.step`](cad/midi-hub-case-assembly.step) | The full design for CAD programs, with simple models of the boards |
| [`BOM.csv`](BOM.csv) | Everything to print and buy |
| [`images/`](images/) | The pictures on this page |

Part of Vundu_MIDI, under the same [licence](../LICENSE).
