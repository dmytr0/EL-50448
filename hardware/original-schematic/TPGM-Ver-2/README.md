# EL-50448 · TPGM Ver 2.0

## KiCad reconstruction, 3 December 2026

Open [TPGM-Ver-2.kicad_pro](TPGM-Ver-2.kicad_pro) in KiCad 10. The local symbol and footprint libraries are included. For bench use, open the [schematic PDF](Schematic.pdf), the [color trace map](Board-map.svg), or the [front copper drawing](Copper.svg). All views show the component side with the coil at the left and the battery terminals at the right in the PCB drawings.

The LF path is **U3.5 → R8 (51 Ω) → common Q7/Q8 bases → common emitters → C14 → L1 → ground**. R9 (2 kΩ) pulls the bases toward the Q8 collector supply. R14 is the zero-ohm feed to that supply. U3.6 instead drives Q1 through R1 (1 kΩ). Q1 can pull down the Q2 gate through R2 and hold the switched supply on after SW1 is released. An oscilloscope measurement at the U3 end of R8 would test whether pin 5 carries the carrier already measured by inductive pickup.

The new evidence includes a backlit full view, the operator's meter annotations, and a view of the copper below the removed SW1. The colored strokes on the marked-up image are evidence of reported endpoint continuity. Their drawn paths and repeated colors alone do not establish a copper route or a common node. The unmarked photos supply the routing geometry.

## U3 top view

In the annotated landscape photograph the dot is at the upper right. Top row left to right: **4, 3, 2, 1**. Bottom row left to right: **5, 6, 7, 8**. Pins 1 and 8 are the nominal logic supply and ground. Pin 4 is the R11/R13 divider via R10. Pin 7 is the R4/R5 divider. Pins 2 and 3 run toward the indicator area. The eight-pin IC has no readable identification. Signal names describe the external circuit.

## Connection register

Pad numbers for passive parts, clips and the switch are local to this model. For SW1, pad 1 is lower right in the annotated photo and pad 2 is upper right. The two left lands have no routed traces on the bare board. The schematic models the switching action between the routed lands, and leaves internal pairing of the other switch terminals open. Q7/Q8 use B=1, C/tab=2 and E=3. Q1 uses B=1, E=2 and C=3. Q2 uses G=1, S=2 and D=3. Those semiconductor names depend on the marking-based family assignments.

| Net | CAD endpoints | Evidence / meaning |
|---|---|---|
| BATT+ | B301.1, D1.2 | Photo. B301 feed to D1. |
| PROTECTED | D1.1, Q2.2, R3.1 | Photo and annotation. Q2 source and pull-up feed after D1. |
| START | Q2.1, SW1.1, R2.2, R3.2, C1.1 | Photo and annotation. SW1 can pull the Q2 gate low. The bare board fixes the routed switch pad. |
| VSW | Q2.3, U1.3, R4.1, R11.1, R14.1, C2.1, C3.1, C7.1 | Photo and annotation. Q2 drain side, regulator input, two divider feeds and driver supply jumper. |
| VDRV | Q8.2, R14.2, R9.1 | Annotation plus exposed trace. Q8 collector and R9 pull-up go to the driver side of the R14 jumper. |
| VLOGIC | U1.1, U3.1, R7.1, C4.1, C5.1, C6.1, C8.1, LED2.2 | Annotation and photos. U3 dot-side pin and regulator output. The branch under the red LED toward LED2 is inferred. |
| GND | B302.1, U1.2, SW1.2, Q1.2, Q7.2, U3.8, R12.1, R5.2, R13.2, C1.2, C2.2, C3.2, C7.2, C4.2, C5.2, C6.2, C8.2, L1.3 | Mixed. Negative clip and black-marked rails per operator. Additional pads assigned by continuous ground copper. Coil pad 3 and SW1 return are on the pour. |
| LF_CTL | U3.5, R8.1 | Annotation plus bare-board photo. U3 pin 5 runs under SW1 to R8, the 51 Ω series resistor. |
| BASE | Q7.1, Q8.1, R8.2, R9.2 | Annotation and close-up. R8 and R9 meet the two outer base leads of the complementary pair. |
| LF_OUT | Q7.3, Q8.3, C14.1 | Annotation and photo. Both emitter leads join the driver-side C14 terminal. |
| LC | C14.2, L1.1 | Photo. C14 coil-side pad feeds the square triangle-marked L1 terminal. |
| HOLD | U3.6, R1.1 | Annotation. Pin 6 to the input of R1. HOLD is a functional hypothesis supported by the Q1/Q2 circuit. |
| Q1_BASE | Q1.1, R1.2, R12.2 | Photo. R1 and R12 meet Q1 at its base. |
| Q1_COL | Q1.3, R2.1 | Photo. Q1 collector to R2. |
| SENSE7 | U3.7, R4.2, R5.1 | Photo. Divider from VSW through R4, with R5 returning to ground. |
| SENSE_DIV | R11.2, R13.1, R10.2 | Photo and annotation. Junction of R11 and R13 at the divider side of R10. |
| SENSE4 | U3.4, R10.1 | Annotation. R10 carries the divider midpoint to pin 4. |
| RED_A | R7.2, LED1.2 | Provisional. R7 is supplied from VLOGIC. Its connection behind the red dome and diode polarity are inferred. |
| LED1_CTL | U3.3, LED1.1 | Photo. Pin 3 meets the upper pad of red LED1. LED polarity is inferred. |
| GREEN_K | R6.1, LED2.1 | Photo. Green LED lower pad to adjacent R6 terminal. Diode polarity inferred. |
| LED2_CTL | U3.2, R6.2 | Provisional endpoint. Route from pin 2 runs toward the LEDs. R6 far-end continuity is the outstanding check. |

## Geometry, values and verification

The layout uses relative pad positions from the photographs, an assumed 1.27 mm U3 pin pitch, and simplified pad shapes and mounting holes. Its copper and routing are on F.Cu, with ordinary through-hole lands for L1, C14 and the LEDs. The outline, copper spacing, hole diameters, component packages, board thickness, clip mounts and the original ground-fill boundaries need physical dimensions for a manufacturing drawing. The color map highlights signal paths and simplifies the ground plane. The copper drawing shows the zone produced by KiCad.

C1–C8 and C14 have unknown capacitance, and L1 has unknown inductance. C14 is the red capacitor on the opposite face. The nominal logic rail is based on the 78L05 marking. The earlier 126.59 kHz measurement came from the pickup coil. The photo reconstruction does not diagnose the one-shot startup symptom or measure a signal on pin 5.

KiCad 10.0.5 exported the schematic and cross-checked the board. The project contains 36 footprints and 21 connected nets, plus the two isolated SW1 lands. The enabled board checks reported zero violations, zero unconnected items and zero schematic parity issues. The [KiCad report](board-check.json) lists the active result categories and the tool's standard ignored checks. The exported schematic netlist was also compared pin by pin to this register.

## Source photographs

The originals are in the repository's `imgs/` directory. The key comparison is between `10.51.59 copy` (marked by the operator), `10.51.59` (unmarked full view) and `13.14.02` (bare SW1 footprint). The SHA-256 hashes identify the exact evidence used.

- 2026-12-03 10.51.46.jpg — b6741816095886ca0c3c4468aa394a54feb31d129c303ac4a2730bfe44f78ef7
- 2026-12-03 10.51.51.jpg — 3cfae815d517226878178102b20978d05eb426adfe39ca42addd216c25a9c9d8
- 2026-12-03 10.51.55.jpg — d327a682301bc1319526178066d80e0ddfa9d525cd7c3e023cacbdc2e19efae3
- 2026-12-03 10.51.59 copy.jpg — 7d9fca9dff495b3b2ac23eaa9af50b8415a9e272cd43564eabc138234da9bc78
- 2026-12-03 10.51.59.jpg — a9302140cc141419644eb1b9828115aa6aaf072dcbe0cc886cd7a6901a2711ab
- 2026-12-03 10.52.04.jpg — bcb0e9883690c9e69ed8556916ea000ec5c3e134045f03e079821d64fdf05ab7
- 2026-12-03 13.14.02.jpg — f20ee7ea39fef2f780a45876ce74f8aae34aeeb35d768302c7e5da07c2e60fd3
