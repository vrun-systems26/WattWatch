# WattWatch

**A non-invasive current-sensing device that detects when an appliance has been left on in an empty room.**

WattWatch clips onto the outside of an appliance's power cord — no mains wiring is ever cut or exposed — and continuously cross-references how much current the appliance is drawing against whether anyone is actually in the room. If a device is still on and the room has been empty for several minutes, it raises a local alarm and pushes a notification to the owner's phone.

## The problem

Leaving an iron, space heater, hot plate, or hair styling tool running after leaving a room is one of the most common preventable causes of house fires, and a routine source of "did I turn that off?" anxiety. Most existing solutions require replacing the outlet or the appliance itself with a proprietary smart-plug system tied to a single vendor's app. WattWatch instead senses current non-invasively on the existing cord, so it works with any appliance already in the home.

## How it works

```
[Current clamp] --analog--> [Signal conditioning] --ADC--> [Microcontroller] --> [Local alarm: LED + buzzer]
[Motion sensor] --digital-----------------------------------------^--------> [Status display]
                                                                   `--------> [WiFi push notification]
```

1. A split-core current transformer clamps around one conductor of the appliance's power cord and induces a small AC signal proportional to the current flowing through it.
2. An analog front end (burden resistor + bias network) converts that signal into a voltage the microcontroller's ADC can read, centered so the full AC swing stays within range.
3. The microcontroller samples the signal at several kilohertz, computes true RMS current, and reads a passive infrared sensor for room occupancy.
4. A state machine combines both signals:
   - **Idle** — appliance off.
   - **Active / occupied** — appliance on, someone's in the room.
   - **Active / unoccupied** — appliance on, room has been empty for a couple of minutes.
   - **Alarm** — appliance has stayed on and unoccupied past the alert threshold: local buzzer and LED activate, and a single push notification is sent over WiFi.
5. A mute button silences the local alarm temporarily without disabling monitoring, so it re-arms automatically rather than staying silenced indefinitely.

Full circuit design reasoning, including the burden resistor sizing math and ADC bias network, is in [`docs/tech_report.md`](docs/tech_report.md).

## Features

- **Non-invasive sensing** — no mains conductor ever touches the PCB.
- **Occupancy-aware** — avoids false alarms from someone briefly stepping out of the room.
- **Works with any plug-in appliance** — not locked to a specific brand or product.
- **Local + remote alerting** — audible/visual alarm on the device itself, plus a phone push notification.
- **Battery powered** — rechargeable over USB-C, so it can sit anywhere near an outlet.
- **Configurable thresholds** — current, occupancy grace period, and alarm delay are all adjustable in firmware to suit different appliances.

## Hardware

Built around an ESP32 (WiFi-capable microcontroller), a non-invasive AC current clamp (SCT-013-000), a PIR motion sensor, an OLED status display, and a LiPo battery with USB-C charging. Full parts list and design rationale: [`docs/BOM.md`](docs/BOM.md).

## Firmware

The firmware samples the current-sensing ADC channel, computes RMS current, runs the occupancy/alarm state machine, drives the local alarm outputs, and sends a WiFi push notification via [ntfy.sh](https://ntfy.sh) when the alarm condition is met. Source: [`firmware/wattwatch/wattwatch.ino`](firmware/wattwatch/wattwatch.ino) (an Arduino-IDE-ready sketch folder). The full algorithm is diagrammed in [`docs/firmware_flowchart.svg`](docs/firmware_flowchart.svg).

A ready-to-run circuit simulation is included for [Wokwi](https://wokwi.com) (`firmware/wattwatch/diagram.json` + `firmware/wattwatch/wokwi.toml`, alongside the sketch), which stands in a potentiometer for the current-clamp's conditioned analog signal to demonstrate the full state machine without physical hardware.

## Repository structure

```
WattWatch/
├── README.md
├── docs/
│   ├── BOM.md               parts list and component selection rationale
│   ├── tech_report.md       circuit design, firmware architecture, power budget, safety
│   └── firmware_flowchart.svg  algorithm flowchart for the firmware state machine
├── schematic/
│   ├── connections.md    full net-by-net wiring reference
│   └── block_diagram.svg system-level architecture diagram
├── firmware/
│   └── wattwatch/
│       ├── wattwatch.ino ESP32 firmware (Arduino IDE sketch folder)
│       ├── diagram.json  Wokwi simulation layout
│       └── wokwi.toml    Wokwi project configuration
└── kicad/
    ├── WattWatch.kicad_pro     KiCad project file
    ├── WattWatch.kicad_sch     Full schematic (ERC-clean)
    ├── WattWatch.kicad_pcb     PCB: real footprints placed, fully netlisted, DRC-clean
    ├── WattWatch_schematic.pdf Rendered schematic
    ├── WattWatch_pcb_layout.pdf Rendered PCB placement + ratsnest
    └── WattWatch_3d.png        3D render of the placed board
```

## Schematic

The full circuit is captured as a real KiCad project in [`kicad/`](kicad/) — every part, net, and pin connection matches [`schematic/connections.md`](schematic/connections.md), built with the actual ESP32-WROOM-32 symbol (real GPIO pin names, not a generic placeholder) and passes KiCad's Electrical Rules Check clean, aside from a few expected notes for intentionally-unused microcontroller pins. Open `kicad/WattWatch.kicad_pro` in KiCad to view or extend it.

## PCB

`kicad/WattWatch.kicad_pcb` places every part with its real footprint (including the actual ESP32-WROOM-32 module footprint and 3D model) and carries the complete, correct net list from the schematic — it passes KiCad's Design Rules Check clean. Copper routing is intentionally left undrawn: at this pin density, reliable trace routing needs real obstacle-avoiding pathfinding, which is a job for KiCad's interactive router (or an autorouter plugin) rather than a fixed script — so the board opens with an accurate ratsnest ready to route, not routing that only looks correct. Component placement also mirrors the schematic's spacious layout rather than a compacted final board size, which is a normal next pass once routing begins.

## Future work

- Deep-sleep duty cycling to extend battery life beyond continuous active sampling.
- Populate the optional op-amp front end for improved accuracy on low-current devices (phone chargers, LED lamps).
- Local web dashboard as an alternative to relying solely on push notifications.
- Multi-channel version supporting several current clamps on a single board, for monitoring multiple appliances from one unit.
