# EL-50448 TPGM Ver 2.0 photographs

Stock board photographs and continuity checks. See the [conversion guide](../docs/BUILD.md) for the modified board.

| File | Contents |
|---|---|
| [2026-12-02 18.49.05.jpg](<2026-12-02 18.49.05.jpg>) | Opposite PCB side, red through-hole capacitor, coil assembly, and wires. |
| [2026-12-02 18.49.14.jpg](<2026-12-02 18.49.14.jpg>) | Front and rear enclosure sections, with EL-50448/OEC-T5/TX/LOW BAT markings. |
| [2026-12-02 18.49.19.jpg](<2026-12-02 18.49.19.jpg>) | Overview of the SMD side, button, and TPGM Ver 2.0 marking. |
| [2026-12-02 18.49.23.jpg](<2026-12-02 18.49.23.jpg>) | Close-up of L1, C14, and Q7/Q8; AL and BL marking codes. |
| [2026-12-02 18.49.28.jpg](<2026-12-02 18.49.28.jpg>) | Close-up of U3, U1 marked 78L05, and surrounding components. |

## Additional photographs and probe map

| File | Contents |
|---|---|
| [2026-12-02 19.04.53.jpg](<2026-12-02 19.04.53.jpg>) | Close-up confirming that U3 has no legible part number. |
| [2026-12-02 19.04.59.jpg](<2026-12-02 19.04.59.jpg>) | Upright PCB overview with clear supply polarity; source for the probe map. |
| [2026-12-02 19.05.03.jpg](<2026-12-02 19.05.03.jpg>) | Alternate PCB view exposing the SMD-side routing. |
| [2026-12-02 19.05.07.jpg](<2026-12-02 19.05.07.jpg>) | Alternate view of the coil connection, output devices, and U3 area. |
| [measurement-points-r1.png](measurement-points-r1.png) | Annotated measurement map: CH1 tip on button-side R1 pad; GND on B302 negative. Scope settings are targets, pending restored USB communication. |


## December 3 user trace annotation

[2026-12-03-r1-u3-trace-user-annotated.png](2026-12-03-r1-u3-trace-user-annotated.png) preserves the user-supplied photograph with their red line from the button-side R1 pad to the second U3 lead from the top on the left side in this photograph. This is a user-reported connection supported by visual tracing; no continuity measurement or U3 identity/pin function has been established.

## Backlighting and continuity, 3 December 2026

The [operator’s continuity marks](<2026-12-03 10.51.59 copy.jpg>), [unmarked full view](<2026-12-03 10.51.59.jpg>), and [bare switch footprint](<2026-12-03 13.14.02.jpg>) are the principal evidence for F019. All seven source filenames and hashes are recorded in the [connection register](../hardware/TPGM-Ver-2/README.md).

[CH1 probe points at R8](measurement-points-r8.png) marks the U3-connected end of R8 and the B302 negative contact. The board view and close-up come from the 10.51.59 and 10.51.46 backlit photographs.

[CH2 pickup placement on the original photo](measurement-points-ch2-pickup-photo.png) locates the separate inductive pickup beside the built-in coil and marks its two CH2 probe connections on an inset. The inset depicts the winding schematically.
