<a id="top"></a>

<p align="center">
  <img src="docs/images/banner.webp" alt="Spidertronic: a four-legged robot you drive from your phone" width="100%" />
</p>

<p align="center">
  <a href="https://github.com/MahmoudNagiubX/spidertronic/actions/workflows/ci.yml"><img src="https://img.shields.io/github/actions/workflow/status/MahmoudNagiubX/spidertronic/ci.yml?branch=main&style=flat-square&label=checks&logo=githubactions&logoColor=white" alt="Check status" /></a>
  <img src="https://img.shields.io/badge/status-prototype-0F766E?style=flat-square" alt="status: prototype" />
  <img src="https://img.shields.io/badge/controller-ESP32--C3-0F766E?style=flat-square&logo=espressif&logoColor=white" alt="controller: ESP32-C3" />
  <img src="https://img.shields.io/badge/license-Apache%202.0-0F766E?style=flat-square" alt="license: Apache 2.0" />
</p>

<p align="center">
  <a href="#overview"><b>Overview</b></a> &nbsp;•&nbsp; <a href="#features"><b>Features</b></a> &nbsp;•&nbsp; <a href="#hardware"><b>Hardware</b></a> &nbsp;•&nbsp; <a href="#how-it-works"><b>How it works</b></a> &nbsp;•&nbsp; <a href="#getting-started"><b>Getting started</b></a> &nbsp;•&nbsp; <a href="#limitations"><b>Limitations</b></a>
</p>

## Overview

Spidertronic is a 3D-printed walking robot with eight servos, two in each leg. It opens its own Wi-Fi network, so you drive it from a web page on your phone with no app and no internet.

The body and the walking patterns are adapted from [Sesame Robot](https://github.com/dorianborian/sesame-robot) by Dorian Borian. The circuit board, the web page, the calibration and the safety checks were made for this version.

<table>
  <tr>
    <td align="center" width="62%">
      <img src="docs/images/controller-board.webp" alt="Black four-legged robot seen from above, with a green circuit board carrying an ATmega32A chip in its open body" width="100%" /><br />
      <sub><b>The robot with its circuit board fitted</b></sub>
    </td>
    <td align="center" width="38%">
      <img src="docs/images/cad.webp" alt="3D model of the robot standing, with a screen on its front" width="100%" /><br />
      <sub><b>CAD render of the body</b></sub>
    </td>
  </tr>
</table>

## Features

| Feature | What it does |
| :--- | :--- |
| **Phone control** | Tap a direction to keep walking, and tap HOLD to finish the step and stand |
| **19 movements** | Walks and turns, plus wave, dance, bow, push-up and more |
| **Smooth motion** | Speeds each joint up and slows it down, instead of snapping between poses |
| **Guided calibration** | Sets each servo's 0°, 90° and 180° points from the page and remembers them |
| **Safety stops** | Turns the servos off if the phone disconnects or a servo command fails |
| **Animated face** | Shows eyes on a small screen that change with what the robot is doing |

## Hardware

<table>
  <tr>
    <td align="center" width="64%">
      <img src="docs/images/wiring.webp" alt="Open robot with a blue PCA9685 servo driver, bundled servo cables and the wired head beside it" width="100%" /><br />
      <sub><b>Servo driver and head before closing</b></sub>
    </td>
    <td align="center" width="36%">
      <img src="docs/images/head-electronics.webp" alt="Inside the head: circuit board, large capacitors, power wiring and the back of the screen" width="100%" /><br />
      <sub><b>Inside the head</b></sub>
    </td>
  </tr>
</table>

| Part | Used for |
| :--- | :--- |
| ESP32-C3 SuperMini | Runs the robot: Wi-Fi, web page and movement |
| PCA9685 | Drives the eight servos |
| 8 × MG90S servos | Two joints per leg |
| SH1106 128×64 OLED | The face |
| XL4005 buck converter | Makes 5 V for the servos and electronics |
| Spidertronic board, Rev E | Filters and shares out the 5 V supply, and holds an ATmega32A |

The full pin and power tables are in the [wiring guide](docs/wiring.md). The body is an [editable Fusion model](hardware/cad/spidertronic.f3d), with an [STL of the whole robot](hardware/cad/spidertronic-assembly.stl) for quick viewing.

### The circuit board

<table>
  <tr>
    <td align="center" width="50%">
      <img src="docs/images/pcb-top.webp" alt="Top of the board: ATmega32A socket, programming header, crystal and capacitors" width="100%" /><br />
      <sub><b>Top</b></sub>
    </td>
    <td align="center" width="50%">
      <img src="docs/images/pcb-bottom.webp" alt="Bottom of the board: copper tracks on one side" width="100%" /><br />
      <sub><b>Copper side</b></sub>
    </td>
  </tr>
</table>

A single-sided 39.85 × 65.2 mm board with through-hole parts, so it can be made and soldered by hand. Open the [schematic](hardware/pcb/schematic.pdf), the [KiCad project](hardware/pcb/kicad) or the [Gerber files](hardware/pcb/gerbers).

> [!NOTE]
> The board has a working socket, crystal and programming header for an ATmega32A, but **no ATmega32A program is included here**. All movement runs on the ESP32-C3.

## How it works

```mermaid
%%{init: {'theme':'base','themeVariables':{'primaryColor':'#d9f2ef','primaryTextColor':'#1b1f24','primaryBorderColor':'#0f766e','lineColor':'#0f766e','edgeLabelBackground':'#ffffff'}}}%%
flowchart LR
  P[Phone browser] <-->|Wi-Fi| E[ESP32-C3]
  E -->|I2C| D[PCA9685]
  D --> S[8 servos]
  E -->|I2C| O[OLED face]
  B[XL4005, 5 V] --> R[Spidertronic board]
  B --> D
  R --> E
```

1. **Calibrate.** You teach the robot where each joint really is. It won't move until all eight are done.
2. **Arm.** The servos switch on one at a time, to avoid a sudden power draw.
3. **Stand.** You check the pose and confirm it before walking unlocks.
4. **Drive.** Each walk is a loop of poses, and the firmware glides the joints between them.
5. **Stop.** Losing the phone for 5 seconds turns the servo outputs off.

## Built with

<p align="center">
  <img src="https://img.shields.io/badge/ESP32--C3-0F766E?style=for-the-badge&logo=espressif&logoColor=white" alt="ESP32-C3" />
  <img src="https://img.shields.io/badge/Arduino-0F766E?style=for-the-badge&logo=arduino&logoColor=white" alt="Arduino" />
  <img src="https://img.shields.io/badge/C%2B%2B-0F766E?style=for-the-badge&logo=cplusplus&logoColor=white" alt="C++" />
  <img src="https://img.shields.io/badge/JavaScript-0F766E?style=for-the-badge&logo=javascript&logoColor=white" alt="JavaScript" />
  <img src="https://img.shields.io/badge/KiCad-0F766E?style=for-the-badge&logo=kicad&logoColor=white" alt="KiCad" />
  <img src="https://img.shields.io/badge/Fusion-0F766E?style=for-the-badge&logo=autodesk&logoColor=white" alt="Autodesk Fusion" />
</p>

## Getting started

### 1. Install the tools

| Tool | Version |
| :--- | :--- |
| Arduino IDE | 2.x |
| `esp32` boards by Espressif | 3.x |
| Libraries | Adafruit PWM Servo Driver, Adafruit GFX, Adafruit SH110X |

### 2. Upload the firmware

1. Clone this repository and open `firmware/Spidertronic/Spidertronic.ino`.
2. Set your own Wi-Fi password in [`Config.h`](firmware/Spidertronic/Config.h).
3. Choose the **ESP32C3 Dev Module** board.
4. Disconnect the 5 V supply, plug in USB and upload.

### 3. First run

1. Hold the body up so no leg touches anything, then switch the power on.
2. Join the **Spidertronic** Wi-Fi network and open `http://192.168.4.1`.
3. Calibrate each servo, arm, and check **Stand** before trying to walk.

> [!CAUTION]
> The stop button releases the servos, so the robot can drop. If the page stops responding, use the power switch.

### Run the tests

These run on a computer, with no robot connected.

```bash
g++ -std=c++17 firmware/tests/motion_test.cpp -o motion_test && ./motion_test
```

## Status

| Part | State |
| :--- | :--- |
| Robot body and wiring | Built, shown in the photos |
| Circuit board | Made and fitted; passes KiCad's electrical and layout checks with no errors |
| Movement data | All 19 movements pass the computer tests |
| Point and Worm | Only for use with the robot held off the ground |
| Walking on the floor | **No test results recorded here yet** |
| Speed and power use | **Not measured** |

## Limitations

- **The stop button is software.** It can't cut power if the controller or its wiring fails. The power switch can.
- **It walks blind.** There are no distance, tilt or battery sensors.
- **Calibration is per robot.** Repeat it after changing a servo or moving a horn.
- **There are no print-ready parts yet.** Export each one from the Fusion file.

## Credits and license

Released under the [Apache License 2.0](LICENSE). The body and movement patterns are adapted from [Sesame Robot](https://github.com/dorianborian/sesame-robot), also Apache 2.0. [NOTICE](NOTICE) lists what changed.

---

<p align="center">
  Built by <a href="https://github.com/MahmoudNagiubX"><b>Mahmoud Nagiub</b></a>, Software Engineering student at the Egyptian Chinese University
  <br />
  <a href="https://github.com/MahmoudNagiubX">GitHub</a> &nbsp;•&nbsp; <a href="https://www.linkedin.com/in/mahmoudnagiubb/">LinkedIn</a> &nbsp;•&nbsp; <a href="#top">Back to top</a>
</p>
