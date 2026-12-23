# Wiring

Switch the power off before changing any connection.

## Power

| From | To |
| :--- | :--- |
| XL4005 output, 5 V | Spidertronic board `J2` |
| XL4005 output, 5 V | PCA9685 `V+` and `GND` terminal, with its own thicker wires |
| Spidertronic board `J3` | PCA9685 `V+` and `GND`, as a capacitor tap only |
| Spidertronic board `J5` | ESP32-C3 `5V` and `GND` |

- All grounds are joined.
- Don't run the servos through `J3`. Eight servos can draw more than its thin tracks and header should carry.
- Don't connect USB and `J5` at the same time.

## Signals

| ESP32-C3 | PCA9685 | OLED |
| :--- | :--- | :--- |
| `3V3` | `VCC` | `VCC` |
| `GND` | `GND` | `GND` |
| GPIO 4 | `SDA` | `SDA` |
| GPIO 5 | `SCL` | `SCL` |

The PCA9685 answers at address `0x40` and the OLED at `0x3C`. `J9` on the Spidertronic board belongs to the 5 V ATmega32A, so keep it off this 3.3 V bus.

## Servo channels

| Channel | Joint | Rest | Stand |
| ---: | :--- | ---: | ---: |
| 0 | R1 | 90° | 135° |
| 1 | R2 | 90° | 45° |
| 2 | L1 | 90° | 45° |
| 3 | L2 | 90° | 135° |
| 4 | R4 | 90° | 0° |
| 5 | R3 | 90° | 180° |
| 6 | L3 | 90° | 0° |
| 7 | L4 | 90° | 180° |

R and L are the right and left legs. Joints 1 and 2 turn the leg, and 3 and 4 lift the foot.
