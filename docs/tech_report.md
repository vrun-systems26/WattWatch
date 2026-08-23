# WattWatch — Technical Report

**Track:** Embedded Systems
**One-line pitch:** A clip-on PCB that tells you when you've left an appliance
running and the room, letting you catch it before it becomes a fire or energy-waste risk.

## 1. Problem

Leaving an iron, stove burner, hair straightener, or space heater on after
leaving the room is one of the most common causes of preventable house fires
and a source of everyday low-grade anxiety ("did I turn that off?"). Existing
solutions are either appliance-specific (smart plugs tied to one brand's app)
or require replacing the outlet/appliance entirely. WattWatch instead clips
onto the *existing* power cord of any appliance, non-invasively, and layers
occupancy awareness on top of current sensing so it only alarms when the
appliance is both drawing power *and* the room has been empty for a
meaningful stretch of time — avoiding false alarms from someone just stepping
out of frame briefly.

## 2. System Overview

```
[SCT-013-000 clamp] --analog--> [signal conditioning] --ADC--> [ESP32]
[HC-SR501 PIR]       --digital-------------------------------> [ESP32]
[ESP32] --> state machine --> [OLED status] + [buzzer] + [RGB LED] + [WiFi push via ntfy.sh]
```

Full pin-level wiring is in [`schematic/connections.md`](../schematic/connections.md);
full parts list in [`docs/BOM.md`](BOM.md); firmware in
[`firmware/wattwatch/wattwatch.ino`](../firmware/wattwatch/wattwatch.ino).

## 3. Current-Sensing Front End (Circuit Design)

The SCT-013-000 is a split-core current transformer: it clamps around a single
conductor of the appliance's power cord and induces a secondary AC current
proportional to the primary current, at a 100A:50mA (2000:1) ratio. This means
the PCB never contacts mains voltage — a deliberate safety choice for a
design meant to be replicated by other students.

**Burden resistor sizing (R1 = 62Ω):**
The CT's secondary current is converted to a voltage by a burden resistor
across its output leads, sized so the expected current range stays
within the ESP32 ADC's 0–3.3V window without clipping:

- Peak secondary voltage tolerable before clipping: 1.65V (half of 3.3V,
  since the signal is biased to swing around VCC/2)
- Max linear secondary current: 1.65V / 62Ω ≈ 26.6 mA (peak) → 18.8 mA (RMS)
- Max primary current before clipping: 18.8 mA × 2000 ≈ **37.6 A RMS**

That gives comfortable headroom above typical single-appliance household
loads (irons, toasters, hair dryers typically draw 8–15A), so normal use
stays in the CT's linear region.

**Bias network (R2, R3, C1):** the CT output is AC and swings both positive
and negative around 0V, but the ESP32's ADC only reads 0–3.3V. A 100kΩ/100kΩ
divider from 3.3V to GND creates a stable VCC/2 (1.65V) midpoint, smoothed by
a 10µF cap, and the CT's return lead ties to that midpoint instead of GND —
shifting the whole AC waveform into the ADC's readable range.

**Optional op-amp buffer (U2, MCP6002):** included in the BOM as a
unity-gain buffer between the burden resistor and the ADC pin. It isolates
the CT/burden network from the ADC's input impedance and improves accuracy
at low currents (e.g. detecting a phone charger left plugged in). The MVP
schematic can omit it and feed the divider directly into GPIO34 with reduced
low-current sensitivity — a reasonable tradeoff for a first build.

## 4. Firmware Architecture

The full control-flow algorithm is diagrammed in
[`firmware_flowchart.svg`](firmware_flowchart.svg).

The firmware (`firmware/wattwatch/wattwatch.ino`) samples the ADC at ~300 points per
read (a few kHz effective rate, enough to characterize a 60Hz waveform),
computes true RMS around the measured DC bias, then converts that back
through the burden resistor and CT ratio into amps.

A four-state machine drives behavior:

| State | Condition | Output |
|---|---|---|
| `IDLE` | current below threshold | green LED |
| `ACTIVE_OCCUPIED` | current above threshold, recent PIR motion | green LED |
| `ACTIVE_UNOCCUPIED` | current above threshold, no motion for 2+ min | amber LED, timer running |
| `ALARM` | unoccupied state persists 5+ min | red LED, pulsing buzzer, one-time WiFi push via ntfy.sh |

The mute button applies a 10-minute snooze without disabling monitoring, so a
user who's mid-task but briefly out of PIR range isn't nagged, but the system
re-arms automatically rather than staying silenced.

Thresholds (`CURRENT_ON_THRESHOLD_A`, `OCCUPANCY_GRACE_MS`, `ALARM_DELAY_MS`)
are constants at the top of the file so the same firmware serves very
different appliances (a space heater vs. a phone charger) just by
recalibrating.

## 5. Power Budget

- ESP32 active (WiFi + ADC sampling): ~150–180 mA average during transmit bursts
- PIR + OLED + idle logic: ~20–40 mA
- 500mAh LiPo gives roughly 3–5 hours of fully continuous active use, or
  significantly longer with deep-sleep duty cycling (a natural next
  iteration: sleep between samples and wake on a timer, since the appliance
  state doesn't need to be checked every 200ms).

## 6. Sustainability & Scalability

- **Generalizes to any appliance** — clamp-on sensing means one unit works
  across irons, space heaters, hot plates, hair tools, etc., rather than
  being locked to one smart-plug ecosystem.
- **Energy savings**: catching appliances left on unnecessarily reduces
  standby/idle power waste, not just fire risk.
- **Scalable to a household system**: multiple WattWatch units reporting to
  the same ntfy.sh topic (or a small home dashboard) could give a whole-home
  "anything still on?" view.
- **Low material footprint**: single small PCB, no consumables, rechargeable
  battery.

## 7. Safety Considerations

- No mains-voltage conductor ever touches the PCB — the CT clamp is fully
  isolated, which is why this design is safe for a student to prototype.
- Buzzer/LED/PIR/OLED all run at logic-level 3.3–5V, standard low-voltage
  hobbyist components.
- WiFi credentials and the ntfy.sh topic should be treated as configuration,
  not hardcoded secrets, in any real deployment (noted as a follow-up: move
  to a WiFiManager captive-portal config flow instead of compile-time constants).

## 8. Future Work

- Deep-sleep duty cycling for multi-day battery life
- Op-amp front end (U2) populated by default for better low-current accuracy
- Local web dashboard instead of relying solely on ntfy.sh
- Multi-channel version (several CT clamps on one board) for monitoring more
  than one appliance from a single unit
