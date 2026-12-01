# 2026-12-01 — XIAO ESP32-C6 boot log rewrites NCN5130 analog registers

## Question
Why does the soldered test board (BCU light + XIAO ESP32-C6, XIAO powered from BCU 5V-OUT into
VBUS) fail to start without USB, intermittently ("works once, then not"), with BCU pin 1 stuck at
~2.6 V?

## Method (Florian on the bench, 27.11.–01.12., multimeter only; Claude read the serial logs)
1. Soldered board, bus only: pin 1 = 2.6 V, pin 2 (3V3) = 3.3 V, XIAO in a reset loop.
2. Unloaded BCU: 5 V / 3.3 V, 5/5 bus plug-ins.
3. Breadboard, fresh BCU + XIAO, only 5V/GND: 5/5 starts.
4. Add KNX lines: TX on D6 → fails from the 2nd plug-in on; D7 only → 5/5; TX on D10 → 5/5.
   Fault only when the XIAO is powered from DC2 (5V-OUT) *and* D6 is wired to BCU RXD.
   With the XIAO on DC1 (3V3) it always runs.
5. XIAO on DC1/USB, TX on D6, pin 1 unloaded: after some resets pin 1 = **12 V**, still 12 V
   across a 1 kΩ load (≈12 mA). With the XIAO on VBUS in the same state: 2.6 V.
6. XIAO on USB, D6/D7 + GND to the BCU, `extras/bench/NcnRegDump` reading registers every 3 s
   (`2026-12-01-ncn5130-regdump.log`), library Deep log in `2026-12-01-ncn5130-diag.log`.

## Result
- D6 is GPIO16 = UART0 TX; the ROM boot log goes out on it at every reset, into NCN RXD.
- In the 12 V state the NCN reports `sysstat 0xBB` (VDD2 LOW) instead of `0xFB`; UART and
  `begin()` still work, and the `U_Reset` in `begin()` does **not** clear it.
- Registers in the 12 V state vs. datasheet reset values:
  - 0x01 AnaCtrl0: **0xD3** (DC2EN = 0) instead of 0x74
  - 0x02 AnaCtrl1: **0x14** (V20V and VDD2 monitors now in SAVEB, VFILT monitor taken out, ANAOUT = VFILT) instead of 0x60
  - 0x00 watchdog 0x0F unchanged, 0x05 revision 0xAC
- Writing 0x74 / 0x60 back (`U_IntRegWr` 0x29/0x2A) at 16:50:20: status 0xFB at once, and
  pin 1 back to **5 V** (Florian, multimeter).
- Plausible path: `U_IntRegWr` is a single byte 0x28–0x2F followed by any data byte, easy for
  wrong-baud garbage to hit.

## Controls
- Same supply, D7 only or TX on D10: 5/5 clean starts.
- 1 min without bus power clears the state (registers back to reset values).

## Not measured / open
- Why 5V-OUT shows 12 V under load while DC2EN = 0 — not explained by the datasheet
  (question for the BCU designer / onsemi).
- Which exact bytes of the boot log hit the register writes (no logic analyzer).
- The "boot / reset" rounds before 16:47 ran without a common GND; their `begin FAILED`
  lines are a wiring artefact, not the fault. The 12 V state still occurred without GND.
- One XIAO died on 01.12. from a probe slip (5 V/12 V onto its 3V3 rail), not from this mechanism.
