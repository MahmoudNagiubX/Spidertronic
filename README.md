<a id="top"></a>

<p align="center">
  <img src="docs/images/banner.webp" alt="Spidertronic: a four-legged robot you drive from your phone" width="100%" />
</p>

<p align="center">
  <a href="https://github.com/MahmoudNagiubX/Spidertronic/actions/workflows/ci.yml"><img src="https://img.shields.io/github/actions/workflow/status/MahmoudNagiubX/Spidertronic/ci.yml?branch=main&style=flat-square&label=checks&logo=githubactions&logoColor=white" alt="Check status" /></a>
  <img src="https://img.shields.io/badge/controller-ESP32--C3-0F766E?style=flat-square&logo=espressif&logoColor=white" alt="Controller: ESP32-C3" />
  <img src="https://img.shields.io/badge/CAD-Fusion-0F766E?style=flat-square&logo=autodesk&logoColor=white" alt="CAD: Fusion" />
  <img src="https://img.shields.io/badge/PCB-KiCad-0F766E?style=flat-square&logo=kicad&logoColor=white" alt="PCB: KiCad" />
  <img src="https://img.shields.io/badge/license-Apache%202.0-0F766E?style=flat-square" alt="License: Apache 2.0" />
</p>

<p align="center">
  <a href="#see-it-move">See it move</a> &nbsp;·&nbsp; <a href="#3d-model">3D model</a> &nbsp;·&nbsp; <a href="#the-robot">The robot</a> &nbsp;·&nbsp; <a href="#phone-control">Phone control</a> &nbsp;·&nbsp; <a href="#hardware">Hardware</a> &nbsp;·&nbsp; <a href="#build-it">Build it</a> &nbsp;·&nbsp; <a href="#status">Status</a>
</p>

Spidertronic is a 3D-printed walking robot with eight servos, two in each leg. It opens its own Wi-Fi network, so you drive it from a web page on your phone, with no app and no internet.

- **Walks and performs.** 19 movements, from walking and turning to waving, dancing and push-ups.
- **Moves smoothly.** Every joint speeds up and slows down instead of snapping between poses.
- **Shows a face.** A small screen changes expression with what the robot is doing.
- **Stops itself.** The servos switch off if the phone disconnects or a servo command fails.

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/animated/drive-dark.svg" />
    <img src="docs/animated/drive-light.svg" alt="A phone sends a drive command over Wi-Fi and the four-legged robot steps along." width="100%" />
  </picture>
</p>

## See it move

<table>
  <tr>
    <td align="center" valign="top" width="50%">
      <img src="docs/images/stand.webp" alt="The real robot rising from flat on the desk to standing" width="100%" /><br />
      <sub><b>Standing up</b></sub>
    </td>
    <td align="center" valign="top" width="50%">
      <img src="docs/images/wave.webp" alt="The real robot waving a front leg" width="100%" /><br />
      <sub><b>Waving</b></sub>
    </td>
  </tr>
  <tr>
    <td align="center" valign="top" width="50%">
      <img src="docs/images/dance.webp" alt="The real robot tipping from side to side with its legs in the air" width="100%" /><br />
      <sub><b>Dancing</b></sub>
    </td>
    <td align="center" valign="top" width="50%">
      <img src="docs/images/legs-up.webp" alt="The real robot lifting its back legs" width="100%" /><br />
      <sub><b>Back legs in the air</b></sub>
    </td>
  </tr>
</table>

**[Download the longer video](https://github.com/MahmoudNagiubX/Spidertronic/raw/main/docs/media/spidertronic-demo.mp4)** (MP4, 7 MB, 42 seconds, no sound). The robot is powered through a cable here.

## 3D model

<table>
  <tr>
    <td align="center" valign="top" width="50%">
      <img src="docs/images/turntable.webp" alt="The robot model turning a full circle" width="100%" /><br />
      <sub><b>The Fusion model, all the way round</b></sub>
    </td>
    <td align="center" valign="top" width="50%">
      <img src="docs/images/walk.webp" alt="The robot model stepping through its walk" width="100%" /><br />
      <sub><b>The forward walk, played from the firmware's own angles</b></sub>
    </td>
  </tr>
</table>

**[Open the model in 3D](hardware/cad/spidertronic-viewer.stl)** to turn it around in your browser, or download the [editable Fusion file](hardware/cad/spidertronic.f3d) and the [full-detail STL](hardware/cad/spidertronic-assembly.stl).

These are renders with the body held still. The real robot is printed in black.

## The robot

<table>
  <tr>
    <td align="center" valign="top" width="50%">
      <img src="docs/images/robot.webp" alt="The finished black robot standing on a desk, with its screen on the front" width="100%" /><br />
      <sub><b>Finished and standing</b></sub>
    </td>
    <td align="center" valign="top" width="50%">
      <img src="docs/images/wiring.webp" alt="The open robot from above: servo cables, a blue servo driver and the wired head" width="100%" /><br />
      <sub><b>Servo driver and head, before closing</b></sub>
    </td>
  </tr>
</table>

<p align="center">
  <img src="docs/images/controller-board.webp" alt="The robot body from above with its green circuit board fitted between four legs" width="100%" /><br />
  <sub><b>The custom circuit board fitted in the body</b></sub>
</p>

## Phone control

<p align="center">
  <img src="docs/images/app.webp" alt="Three phone screens: driving, animations and servo calibration" width="100%" /><br />
  <sub>The control page, served by the robot itself</sub>
</p>

1. **Calibrate.** Teach the robot where each joint really is. It won't move until all eight are done.
2. **Arm and stand.** The servos switch on one at a time. You check the pose before walking unlocks.
3. **Drive.** Tap a direction to keep walking, and tap **HOLD** to finish the step and stand.

<p align="center">
  <img src="docs/images/faces.webp" alt="Five faces on the robot screen: awake, walking, happy, asleep and fault" width="100%" /><br />
  <sub>The faces, as the firmware draws them</sub>
</p>

## Hardware

| Part | Job |
| :--- | :--- |
| ESP32-C3 SuperMini | Wi-Fi, web page and movement |
| PCA9685 | Drives the eight servos |
| MG90S servo × 8 | Two joints per leg |
| SH1106 OLED, 128 × 64 | The face |
| XL4005 buck converter | 5 V for the servos and electronics |
| Spidertronic board, Rev E | Filters and shares out the 5 V, and holds an ATmega32A |

```mermaid
%%{init: {'theme':'base','themeVariables':{'primaryColor':'#d9f2ef','primaryTextColor':'#1b1f24','primaryBorderColor':'#0f766e','lineColor':'#0f766e','edgeLabelBackground':'#ffffff'}}}%%
flowchart LR
  P[Phone] <-->|Wi-Fi| E[ESP32-C3]
  E -->|I2C| D[PCA9685]
  D --> S[8 servos]
  E -->|I2C| O[OLED face]
  B[5 V supply] --> R[Spidertronic board]
  B --> D
  R --> E
```

### Circuit board

<table>
  <tr>
    <td align="center" valign="top" width="50%">
      <img src="docs/images/pcb-top.webp" alt="Top of the board: ATmega32A socket, crystal, programming header and capacitors" width="100%" /><br />
      <sub><b>Top</b></sub>
    </td>
    <td align="center" valign="top" width="50%">
      <img src="docs/images/pcb-bottom.webp" alt="Bottom of the board: copper tracks on one side" width="100%" /><br />
      <sub><b>Copper side</b></sub>
    </td>
  </tr>
</table>

A single-sided 39.85 × 65.2 mm board with through-hole parts, so it can be made and soldered by hand.

[Schematic](hardware/pcb/schematic.pdf) &nbsp;·&nbsp; [KiCad project](hardware/pcb/kicad) &nbsp;·&nbsp; [Gerber files](hardware/pcb/gerbers) &nbsp;·&nbsp; [Parts and checks](hardware/pcb/README.md) &nbsp;·&nbsp; [Wiring guide](docs/wiring.md)

> [!NOTE]
> The board has a socket for an ATmega32A, but no program for that chip is included. All movement runs on the ESP32-C3.

## Build it

### 1. Install the tools

- Arduino IDE 2.x with the `esp32` boards by Espressif, version 3.x
- Libraries: Adafruit PWM Servo Driver, Adafruit GFX and Adafruit SH110X

### 2. Upload the firmware

1. Clone this repository and open `firmware/Spidertronic/Spidertronic.ino`.
2. Set your own Wi-Fi password in [`Config.h`](firmware/Spidertronic/Config.h).
3. Choose the **ESP32C3 Dev Module** board.
4. Disconnect the 5 V supply, plug in USB and upload.

### 3. Switch it on

1. Hold the body up so no leg touches anything, then switch the power on.
2. Join the **Spidertronic** Wi-Fi network and open `http://192.168.4.1`.
3. Calibrate each servo, arm, and check **Stand** before trying to walk.

> [!CAUTION]
> The stop button releases the servos, so the robot can drop. If the page stops responding, use the power switch.

<details>
<summary><b>Run the tests</b></summary>
<br />

The movement checks run on a computer, with no robot connected.

```bash
g++ -std=c++17 firmware/tests/motion_test.cpp -o motion_test && ./motion_test
```

</details>

## Status

| | |
| :--- | :--- |
| **Body and wiring** | Built, shown in the photos |
| **Circuit board** | Made and fitted; passes KiCad's electrical and layout checks with no errors |
| **Movements** | All 19 pass the computer tests |
| **On the real robot** | Standing, waving and dancing, shown in the video |
| **Not recorded yet** | Walking on the floor, speed and power use |

- **It walks blind.** There are no distance, tilt or battery sensors.
- **Two movements are bench-only.** Point and Worm need the robot held off the ground.
- **The stop button is software.** Only the power switch cuts the power.
- **There are no separate print files yet.** Export each part from the Fusion file.

## Credits

The body and walking patterns are adapted from [Sesame Robot](https://github.com/dorianborian/sesame-robot) by Dorian Borian. The circuit board, web page, calibration and safety checks were made for this version. Both projects use the [Apache License 2.0](LICENSE), and [NOTICE](NOTICE) lists what changed.

---

<p align="center">
  Built by <a href="https://github.com/MahmoudNagiubX"><b>Mahmoud Nagiub</b></a>, Software Engineering student at the Egyptian Chinese University
  <br />
  <a href="https://github.com/MahmoudNagiubX">GitHub</a> &nbsp;·&nbsp; <a href="https://www.linkedin.com/in/mahmoudnagiubb/">LinkedIn</a> &nbsp;·&nbsp; <a href="#top">Back to top</a>
</p>
