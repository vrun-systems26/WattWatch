# WattWatch — Schematic / Connection Reference

This document is the net-by-net reference the schematic was built from. The
authoritative, ERC-clean schematic itself lives in
[`kicad/WattWatch.kicad_sch`](../kicad/WattWatch.kicad_sch) — open that in
KiCad for the real, wired circuit. Net names below match both the firmware
(`firmware/wattwatch/wattwatch.ino`) and the KiCad project.

## Power rail
- `BATT1 (+)` → `TP4056 BAT+` ; `BATT1 (-)` → `TP4056 BAT-`
- `TP4056 OUT+` → `AMS1117-3.3 VIN` ; `TP4056 OUT-` → `GND`
- `AMS1117-3.3 VOUT` → net **3V3** (feeds U1, U2, OLED1, PIR1's VCC-3.3 pin if used)
- `J2 (USB-C VBUS/GND)` → `TP4056 IN+/IN-`
- `C4 (10µF)` across `AMS1117 VOUT` and `GND`
- `C2, C3 (100nF)` across `VCC`/`GND` right at U1 and U2 pins (decoupling — place close to the IC)

> Note: HC-SR501 (PIR1) is typically rated 5V but tolerates 3.3–20V supply on most
> boards with an onboard regulator; if using the raw sensor at 3.3V, confirm your
> specific module's datasheet — otherwise power it from a 5V rail if U1 is a dev
> board that exposes one (its digital output is still 3.3V-logic compatible).

## Current sensing front end (CT1 → U1 ADC)
1. `CT1` (SCT-013-000, via J1 3.5mm jack) two leads: call them CT_A and CT_B.
2. `R1 (62Ω)` connected directly across CT_A and CT_B — this is the burden resistor,
   converts the clamp's current output into a voltage.
3. Bias network: `R2 (100kΩ)` from **3V3** to node `BIAS`, `R3 (100kΩ)` from `BIAS`
   to `GND`. `C1 (10µF)` from `BIAS` to `GND` to smooth it.
4. `CT_B` ties to `BIAS` (this centers the AC swing at VCC/2 so it never goes
   negative into the ADC).
5. `CT_A` is the signal — optionally through `U2` (MCP6002) configured as a unity-gain
   buffer (non-inverting, output tied to inverting input) — then to `U1 GPIO34`
   (`ADC1_CH6`, input-only pin, good for analog).
6. MVP without U2: tie `CT_A` straight to `GPIO34`. Less accurate at low currents
   but functional and much simpler to hand-solder/debug.

## Digital I/O (all to U1 / ESP32-WROOM-32)
| Signal | ESP32 Pin | Connects to |
|---|---|---|
| Current sense (analog) | GPIO34 (ADC1_CH6) | CT front end signal node |
| PIR motion input | GPIO27 | HC-SR501 OUT pin |
| Buzzer drive | GPIO25 | Base of Q1 (through 1kΩ base resistor) |
| LED Red | GPIO32 | R4 → LED red anode |
| LED Green | GPIO33 | R5 → LED green anode |
| LED Blue | GPIO26 | R6 → LED blue anode (unused by default logic, reserved for future WiFi-status indication) |
| Mute/reset button | GPIO4 | SW1, other leg to 3V3; R7 (10kΩ) pulls GPIO4 to GND when not pressed |
| OLED SDA | GPIO21 | SSD1306 SDA |
| OLED SCL | GPIO22 | SSD1306 SCL |

## Buzzer driver stage
- `GPIO25` → `R9` (1kΩ) → `Q1 base`
- `Q1 collector` → `BUZ1 (-)` ; `BUZ1 (+)` → **3V3**
- `Q1 emitter` → `GND`
(Standard low-side NPN switch — GPIO can't source enough current for the piezo directly.)

## LED (common-cathode RGB or 3 discrete LEDs)
- Common cathode → `GND`
- Each anode → its 220Ω resistor → respective GPIO (see table above)

## OLED (SSD1306, I2C)
- `VCC` → 3V3, `GND` → GND, `SDA` → GPIO21, `SCL` → GPIO22
- Add 4.7kΩ pull-ups on SDA/SCL to 3V3 if your module doesn't already have them onboard (most breakout boards do).

## EN pull-up
- `U1 EN` → `R8` (10kΩ) → `3V3`. Required for the bare WROOM-32 module to boot;
  a devkit board provides this on-board, but this design uses the raw module.

## Layout / DRC notes for the PCB pass
- Keep the CT1 signal trace (CT_A → GPIO34) short and away from the buzzer driver
  and any switching regulator traces — it's a low-level analog signal, susceptible
  to noise pickup.
- Route a solid ground pour/plane; tie all GND references to it.
- Keep decoupling caps (C2) within ~5mm of their IC's VCC pin.
- Run DRC after placing the antenna keep-out zone if using a WROOM module footprint
  (no copper/ground pour under the module's PCB antenna area).

## KiCad ERC notes
`kicad/WattWatch.kicad_sch` passes ERC clean except for expected, benign warnings:
unused ESP32 GPIO/SPI-flash pins (not needed by this design, left unconnected on
purpose) and two "power pin not driven" notes on the +3V3/GND nets, which occur
because U3 (TP4056) and U4 (AMS1117) are represented as generic labeled connectors
rather than symbols with true power-output pin types — cosmetic, not a wiring bug.
