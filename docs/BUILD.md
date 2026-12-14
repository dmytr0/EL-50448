# Conversion of the TPGM Ver 2.0

The [stock schematic](../hardware/original-schematic/TPGM-Ver-2/Schematic.pdf) and [connection register](../hardware/TPGM-Ver-2/README.md) describe the board before modification. They are a reconstruction from photographs and continuity checks. Verify the revision and nets on the actual board. With the coil on the left and the battery terminals on the right, **B302 is the lower battery contact and common ground**.

## What changed

On the stock board U3 drove R8. The measured signal at R8 was approximately 126.65 kHz for 4.933 s. VDRV was typically 8.48 V during transmission. The conversion bypasses the original controller and switched supply to generate a programmable envelope. It retains Q7, Q8, R9, C14 and L1.

Disconnect USB and the battery before soldering or checking continuity. The completed unit has a common battery switch for all three rails. The independent VDRV switch shown in the earlier bench diagrams was only available on the bench.

![R14.2 supply, Q8.1 base input and B302 ground on this revision](../imgs/el50448-a2shb-solder-points.png)

1. Remove R8 (51 Ω, marked 510) and R14 (the zero-ohm driver supply link). Preserve them and leave the adjacent jumper intact. The photographed final board also has U3 removed. The new controller does not use U3.
2. Feed the **driver side** of R14 at R14.2 from VDRV. The bench used approximately 8.5 V. The operator reported a 9 V rail on the battery assembly. This is a record of this build, not a maximum rating. Leave the original battery input B301 disconnected.
3. Connect OUT through a single 51 Ω series resistor to R8.2, the common base node accessible at Q8.1. Check continuity to the actual lead before covering the joint. An open connection here stopped the field even though the green LED blinked. Repairing the joint and reconnecting ground restored the pickup waveform.
4. Isolate the original SW1 circuit before using the button. Connect the normally open contacts between P0.20 and ground. Wire the green LED to P0.22 through 1 kΩ, active high, with its cathode returned to ground. Isolate the indicator from the original supply.

## Controller and level shifter

| Point | Connection on this build |
|---|---|
| B302 | Common return for the nRF, MOSFET source, 5 V regulator and VDRV |
| P0.13 | Driven high by v4 to enable switched peripheral VCC on this V1940 revision |
| VCC | 3.3 V for the gate pull-up. Check on battery power with USB disconnected |
| P0.17 | PWM through 470 Ω to A2SHB gate (pin 1). Gate also connects to VCC through 10 kΩ |
| A2SHB source (2) | Common ground |
| A2SHB drain (3) | OUT, pulled up to regulated 5 V through 150 Ω, 0.5 W recommended |
| Bypass capacitor | 100 nF directly between regulated 5 V and common ground |
| OUT | Low at idle. Through 51 Ω to Q8.1 as above |

![Controller and inverting stage before connection to the driver](../imgs/a2shb-bench-wiring.png)

The [integration diagram](../imgs/a2shb-el50448-integration.png) shows how the stage joins the donor board. Remove any dummy load used during bench tests. The 5 V rail is for the pull-up and the higher VDRV rail is for the driver. Keep both away from nRF GPIO, VCC and battery pads. The battery converter, charger and protection circuit were not characterized here.

P0.17 idles high to hold OUT low. The external 10 kΩ pull-up needs 3.3 V even during reset. The original battery-only issue was missing switched VCC despite the button LED working. Verify the supply rails, idle polarity and power-up behavior before leaving the assembled unit powered. A software idle level alone cannot guarantee the state during rail sequencing.

## Firmware and first check

Switch the battery assembly off and connect USB. Follow the [board-specific installation and pairing steps](../hardware/promicro-v1940-bench/ble-v4/README.md). After boot, release the button to arm it. The input uses 30 ms debounce. Confirm the firmware identity over USB before running a short trial.

For a field check, use a [separate pickup loop on CH1](../imgs/a2shb-field-ch1-pickup.png). The pickup shows envelope and timing. Its amplitude depends on probe placement. For a sensor trial keep the receiver fixed, start near 30 cm, press once and wait through the full WAKE. Move only the activator between trials. See [measured results and controls](RESULTS.md).
