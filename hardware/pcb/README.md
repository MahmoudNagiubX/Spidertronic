# Spidertronic board, Rev E

Single-sided, 39.85 × 65.2 mm, 1.6 mm thick, through-hole parts only. Made in KiCad 10.

| Reference | Part |
| :--- | :--- |
| U1 | ATmega32A-PU in a 40-pin socket |
| Y1 | 16 MHz crystal |
| C1, C2, C3 | 100 nF |
| C4, C5 | 27 pF |
| C6 | 1000 µF 16 V, servo supply |
| C8 | 470 µF 16 V, 5 V supply |
| R1 | 10 kΩ |
| J1 | AVR programming header, 2 × 3 |
| J2 | 5 V in from the buck converter |
| J3 | Servo supply capacitor tap |
| J5 | 5 V out to the ESP32-C3 |
| J8, J10 | ATmega32A pins PA0 to PA6 |
| J9 | ATmega32A I2C |
| W1, W2 | Insulated wire links |

## Checks

Checked with KiCad 10.0.9 on 23 December 2026:

- **Schematic (ERC):** 0 errors
- **Layout (DRC):** 0 errors, 0 unconnected pads, and it matches the schematic
- **Gerbers:** the copper layer matches one freshly exported from the board file

The only warnings say that KiCad's own `power` and `MountingHole` libraries aren't listed in the project.
