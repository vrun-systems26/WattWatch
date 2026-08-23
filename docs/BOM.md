# WattWatch — Bill of Materials

Non-invasive appliance safety monitor: detects when a device is drawing power
while the room has been unoccupied too long, and alerts locally + via push
notification.

| Ref | Part | Description | Qty | Notes |
|-----|------|-------------|-----|-------|
| U1 | ESP32-WROOM-32 (module or dev board footprint) | MCU + WiFi/BLE | 1 | Core brain, handles ADC sampling, PIR logic, WiFi push |
| CT1 | SCT-013-000 | Non-invasive AC current clamp, 100A:50mA, split-core | 1 | Clips around a single conductor of the appliance's power cord — no mains wiring is ever cut or exposed on the PCB |
| J1 | 3.5mm mono audio jack (panel mount) | CT1 connector | 1 | Standard connector for SCT-013 clamps |
| R1 | 62Ω resistor (1%) | Burden resistor for CT1 | 1 | Converts CT current output to a voltage swing sized for the ADC |
| R2, R3 | 100kΩ resistor (1%) | Bias divider, sets CT signal midpoint at VCC/2 | 2 | Needed because CT1 output is AC (bipolar) but ESP32 ADC only reads 0–3.3V |
| C1 | 10µF ceramic/electrolytic | Bias node smoothing cap | 1 | Stabilizes the VCC/2 reference |
| U2 | MCP6002 (dual op-amp) | Optional signal buffer/amplifier for CT1 | 1 | Not populated on the base schematic; improves measurement accuracy at low currents, add later if needed |
| PIR1 | HC-SR501 | PIR motion sensor module | 1 | Detects room occupancy |
| OLED1 | SSD1306 0.96" I2C OLED, 128x64 | Status display | 1 | Shows live current draw, occupancy state, countdown |
| BUZ1 | Passive piezo buzzer | Local audible alarm | 1 | Driven through Q1 |
| Q1 | 2N2222 NPN transistor | Buzzer driver | 1 | GPIO can't reliably source enough current directly |
| R9 | 1kΩ resistor | Q1 base resistor | 1 | Limits base current from the GPIO driving Q1 |
| D1, D2, D3 | 5mm LED or 1x common-cathode RGB LED | Status indicator (green/yellow/red) | 1 | Green = idle, yellow = active+occupied, red = alarm |
| R4, R5, R6 | 220Ω resistor | LED current limiting | 3 | One per LED color channel |
| SW1 | 6mm tactile pushbutton | Mute / reset / config button | 1 | With R7 10kΩ pull-down |
| R7 | 10kΩ resistor | SW1 pull-down | 1 | |
| R8 | 10kΩ resistor | EN pull-up | 1 | Required for the bare ESP32-WROOM-32 module to boot when not using a devkit board with this built in |
| BATT1 | 3.7V 500mAh LiPo battery | Portable power | 1 | Lets the unit sit anywhere near the outlet, not just where USB power is available |
| U3 | TP4056 (module or IC) | LiPo charge + protection | 1 | USB-C input for charging |
| U4 | AMS1117-3.3 | 3.3V LDO regulator | 1 | Only needed if not using a dev board with onboard regulation |
| J2 | USB-C connector | Charging port | 1 | |
| C2 | 100nF ceramic | ESP32 VDD decoupling cap | 1 | Placed close to U1's supply pin |
| C3 | 1µF ceramic | AMS1117 input cap | 1 | Standard LDO input-side stabilization cap |
| C4 | 10µF | Bulk cap on regulator output | 1 | |

## Design notes
- **Safety-first sensing**: CT1 is a split-core clamp that goes around the *outside* of one conductor in the appliance's power cord — the PCB itself never touches mains voltage or current directly. This is the standard safe approach for hobbyist/consumer AC current sensing.
- **Why a battery**: the unit needs to sit near a wall outlet, which is rarely near a USB power source. LiPo + TP4056 makes it self-contained and rechargeable.
- **Optional op-amp (U2)**: raises measurement fidelity for low-draw devices (chargers, LED lamps). Not populated in the base design; the ADC reads the divider network directly, at reduced low-current sensitivity.
- **Using the bare WROOM-32 module** (rather than a devkit board) is the correct choice for a from-scratch custom PCB, but it means the support circuitry a devkit normally provides for free — the EN pull-up (R8) and a regulated supply (U4) — has to be designed in explicitly. Programming still requires an external USB-to-UART adapter wired to the module's UART0 pins, standard practice for bare-module designs.
