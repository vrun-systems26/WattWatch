# Demo Video Script (target: 2–3 min)

Since there's no physical build, the video should establish credibility through
the simulation + schematic walkthrough, not hide the fact it's simulated —
judges respect an honest "here's how I validated the logic" framing.

**0:00–0:20 — Hook + problem**
Talk to camera or voiceover over a photo/clip of an iron or stove: "Have you
ever left the house and immediately started worrying you left the iron on?
That's the problem WattWatch solves."

**0:20–0:50 — Concept + how it works**
Show `schematic/block_diagram.svg` on screen. Walk through the flow in one
breath: "A clamp sensor reads current on the appliance's cord — no mains
wiring touched. A motion sensor tracks whether you're still in the room. If
the appliance is drawing power and the room's been empty for 5 minutes, it
alarms locally and pushes a phone notification."

**0:50–1:40 — Live demo (Wokwi simulation)**
Screen-record the Wokwi simulation (`firmware/diagram.json` +
`firmware/wattwatch.ino` — open at wokwi.com, new ESP32 project, paste both
files in). Turn the potentiometer to simulate the appliance switching on,
show the OLED state changing from idle → active/occupied. Then stop
triggering the PIR sensor and let time pass (or temporarily shrink
`OCCUPANCY_GRACE_MS`/`ALARM_DELAY_MS` in the sketch just for the recording so
you don't wait 5 real minutes) — show the LED going amber, then red, buzzer
sounding, and the OLED showing "ALARM." Mention out loud that the pot stands
in for the real current-clamp signal in simulation, and that the schematic
in `schematic/connections.md` shows the actual analog front end for the PCB.

**1:40–2:20 — Circuit design walkthrough**
Show `docs/BOM.md` and briefly explain the burden resistor math from
`docs/tech_report.md` section 3 (one or two sentences — "I sized the burden
resistor so the sensor stays linear up to about 37 amps, well above what a
household appliance draws, so it never clips"). This is the part that shows
judges you understand analog design, not just wiring modules together.

**2:20–2:50 — Impact + wrap**
Cover sustainability/scalability points from tech report section 6 (works on
any appliance, energy savings angle, could scale to whole-home monitoring).
End with a one-line summary of what you'd build next (op-amp buffer, deep
sleep for battery life).

## Recording tips
- Wokwi lets you record the simulator directly (screen-record the browser tab, or use its built-in "share" is fine too).
- Keep the potentiometer/LED/OLED visible in frame the whole time — that's your "product working" shot.
- Don't over-produce; clarity and honesty about what's simulated vs. designed-for-PCB reads better to judges than trying to fake a physical build.
