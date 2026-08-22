# WattWatch — Embedded Systems Project

A clip-on, non-invasive current-sensing PCB that alerts you when an appliance
is still drawing power and the room has been empty too long.

## Submission checklist (track requires 4 files)

- [x] **File directory** — this repo. Contains schematic diagram + full net
      list (`schematic/`), so it can be rebuilt in KiCad.
- [x] **Firmware** — [`firmware/wattwatch.ino`](firmware/wattwatch.ino), plus
      a ready-to-run Wokwi simulation (`firmware/diagram.json` + `wokwi.toml`)
      standing in for the physical current-clamp signal with a potentiometer.
- [ ] **Demo video** — script is ready at
      [`docs/demo_video_script.md`](docs/demo_video_script.md); still needs
      to be recorded (Wokwi simulation walkthrough).
- [x] **Tech report** — [`docs/tech_report.md`](docs/tech_report.md): problem,
      circuit design math, firmware architecture, power budget,
      sustainability/scalability, safety.

## Repo layout

```
WattWatch/
├── README.md
├── docs/
│   ├── BOM.md                 full parts list with reasoning
│   ├── tech_report.md         required tech report
│   └── demo_video_script.md   script/storyboard for the required demo video
├── schematic/
│   ├── connections.md         full net-by-net wiring reference (build this in KiCad)
│   └── block_diagram.svg      system-level visual overview
└── firmware/
    ├── wattwatch.ino          ESP32 firmware
    ├── diagram.json           Wokwi simulation layout
    └── wokwi.toml             Wokwi project config
```

## What's left before you submit (~1 day)

1. **Record the demo video** — follow `docs/demo_video_script.md`. Fastest
   path: paste `wattwatch.ino` + `diagram.json` into a new project at
   wokwi.com, screen-record it running.
2. **(Recommended, not blocking) Build the actual KiCad schematic** — open
   KiCad, new project, place the symbols from `docs/BOM.md` and wire them per
   `schematic/connections.md`, run DRC. If you're tight on time, the SVG block
   diagram + connections doc already satisfies "schematics of your circuit"
   for the file-directory requirement, but a real KiCad `.kicad_sch`/PCB adds
   polish for the Innovation/Execution judging criteria. Ask and I'll walk
   through it symbol-by-symbol with you.
3. **Fill in real WiFi credentials / ntfy.sh topic** in `wattwatch.ino` before
   simulating, or just leave placeholders and mention in the video that it's
   configurable (either is fine for a hackathon demo).
4. **Push to GitHub** and include the repo link in your submission along
   with the video and tech report.

## Design summary

CT1 (SCT-013-000 clamp) senses appliance current non-invasively → signal
conditioning biases it into the ESP32's ADC range → firmware computes true
RMS current and cross-references it against a PIR motion sensor → a state
machine (idle / active+occupied / active+unoccupied / alarm) drives a local
buzzer + RGB LED and a WiFi push notification. Full reasoning in
[`docs/tech_report.md`](docs/tech_report.md).
