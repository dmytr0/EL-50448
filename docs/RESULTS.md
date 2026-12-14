# EL-50448 bench results · 4–14 December 2026

**The converted transmitter produced the intended 125 kHz envelope. All four programmed sensors were heard.** The strongest evidence for a response to WAKE is the isolated trial F113. Its 100 CRC-valid UHF packets came in 25 groups synchronized to the 33.6 ms LF frame grid. Reliability at a given distance is still unknown.

The tested sensors were Hamaton HTS-A71BM with the operator's `09A8 v1` profile for a Kia Sportage QL. A–D consistently replace their RF IDs throughout this report. The [Hamaton application listing](https://www.hamaton-tpms.com/pages/tpms_vehicle_information.php?make=Kia&model=Sportage&year=2016+-+2021_) provides application context. The LF frame comes from the [pinned TPMSFlipper encoder](../reference/tpmsflipper/flipper/tpmsflipper/tg1c_frame.h). The bench evidence is specific to this setup. Factory wheel compatibility remains open.

## What was measured

- **F022–F024, stock board.** Direct measurement at R8 gave approximately 126.65 kHz and a 4.933 s carrier burst. The new controller generates a modulated command with a different frame schedule.
- **F063–F065, USB control on 4 December.** The first trial yielded 11 valid frames (C 7, D 4). The next produced zero. The third produced 143 (A 75, B 68). Some replies came from sensors farther away than the one being held at the coil.
- **F068, F077–F078, integration.** Battery operation required enabling peripheral VCC. Later, an open joint at Q8.1 interrupted the output. After repair and ground reconnection the external loop again picked up the expected signal. During SCAN the 70 s record showed four complete bursts and the start of a fifth, with approximately 2 s gaps. Double press produced 30 copies of `85 79 CF 0B B0 F4`, then WAKE began 3.009 s after the first frame. The buffer contained 267 complete following WAKE frames. No readback established a shipping-mode change.
- **F104, v4 on 14 December.** USB identification and macOS BLE pairing succeeded. The first build truncated the long CAPS reply. After splitting notifications, two new BLE sessions returned complete capabilities and idle status using the saved bond.
- **F105, external pickup.** RAW and DATA commands sent the same WAKE envelope. Their combined 2,392 slots matched the reference exactly. The plot is normalized per capture and cannot establish absolute field strength.

![External pickup, BLE RAW and DATA](../results/ch1.png)

### Recheck the field waveform

The 125 kHz carrier has an 8 µs period. A 2,048 µs lead, 184 slots of 128 µs and an 8,000 µs gap give a 33,600 µs cycle. Slots 0–87 form the header. The remaining 96 slots encode 48 Manchester bits, MSB first. Each complete frame decoded to `9E A1 EC 39 93 C6`.

| CH1 capture | Trigger source | Complete frames | Slot errors | Measured frame spacing |
|---|---|---:|---:|---|
| [F078](../results/F078.i8.gz) | Short button press, earlier firmware | 10 | 0 | 33.600 ms ± one 8 µs bin |
| [F105 RAW](../results/raw.i8.gz) | BLE v4, alternating durations | 7 | 0 | 33.600 ms |
| [F105 DATA](../results/data.i8.gz) | BLE v4, six payload bytes | 6 | 0 | 33.600 ms |

Each gzip file contains 7,000,000 signed 8-bit CH1 samples at 10 MSa/s from a separate pickup coil. Run `python3 results/verify.py` with NumPy. The script finds lead-ins, estimates frequency from phase, compares the central cycles of each slot and checks the decoded bytes. It ignores incomplete frames at the end of a record. The pickup measures the field at the loop, not the input of a sensor.

## Which sensors replied

RTL-SDR Blog V4 Lite at 433.92 MHz, 1 MSa/s, gain 32.8 dB for the controlled December 14 comparison. Counts below are independent full-sync, Manchester and CRC-8 decodes of expected IDs from saved IQ. Placement is operator-reported. The receiver can hear units outside the intended test position.

| Run | Reported arrangement | A | B | C | D |
|---|---|---:|---:|---:|---:|
| F106 | A near the coil, others about 45 cm away | 0 | 0 | 18 | 68 |
| F108 | A near the coil, others in a metal drawer | 0 | 81 | 0 | 8 |
| F109 | A removed, drawer unchanged | 0 | 96 | 0 | 4 |
| F110 | All moved away | 0 | 0 | 0 | 0 |
| F111 | A returned alone | 0 | 0 | 0 | 0 |
| F112 | B substituted close to the coil | 0 | 0 | 0 | 0 |
| F113 | B moved farther away, roughly 35 cm reported | 0 | 100 | 0 | 0 |

**F113 detail.** The 42.205 s capture contained no valid frames before the burst. The first and last B frames were at 10.668160 and 20.706781 s from capture start. The 25 groups each contained four packets in repeat order 1, 2, 3, 0. Their starts were within 40 µs of a 403.2 ms grid (12 LF cycles per group). The independent decoder and default and classic rtl_433 replays recovered 100 each. The tuned live and replay runs recovered 83 each. In the worst millisecond 21.8% of ADC values were at the endpoints, consistent with possible RTL clipping. This says nothing about overload inside the LF sensor. The trial had no simultaneous LF pickup.

The [RF export](../results/rf.json) gives relative frame times in microseconds from each IQ file start, per-decoder counts, approximate WAKE boundaries in seconds where recorded, and repeat-1 timestamps. F106 excludes an unrelated ID. F116 and F117 are separate counter summaries. The verification script checks counts and spacing. Rechecking RF CRCs requires the original IQ or a new recording. The public export omits packet bytes because they contain sensor IDs.

## Receiver cross-check

In F093, with ten synthetic reference packets and B210 gain set to 20 dB, the T-Embed screen counted nine after reset. The independent decoder recovered all ten test packets from RTL IQ. Default rtl_433 missed them in that recording. Receiver setup matters, and a blank display alone cannot prove the absence of a transmission.

| Observation | A | B | C | D | Total |
|---|---:|---:|---:|---:|---:|
| F116 · live rtl_433, CRC-valid packets | 14 | 48 | 57 | 70 | 189 |
| F117 · operator photo, ProtoPirate v3 counters | 39 | 77 | 81 | 80 | 277 |

Both receivers identified the same four IDs. Their starting counters and time windows differed. The totals cannot be used to rank sensitivity. The 48 Unmatched entries on the screen have no confirmed source. Hardware sync misses can leave that counter unchanged.

## Receive a reply

The F116 monitor used rtl_433 25.12, [Hyundai-VDO protocol 186](https://github.com/merbanan/rtl_433/blob/25.12/src/devices/tpms_hyundai_vdo.c). Stop with Ctrl+C.

```sh
rtl_433 -c /dev/null -d 0 -f 433.92M -s 1000k -g 32.8 -R 186 \
  -Y classic -Y magest -Y autolevel -M time:iso:utc -M level -F json
```

For independent offline decoding of a 1 MSa/s recording centered at 433.92 MHz, run `python3 tools/decode_vdo.py recording.cu8 frames.json`. The input is unsigned interleaved I/Q. The output contains IDs and raw bytes. Keep it local. Count validated frames only. The near-match examples are diagnostic.

## Distance and timing

The operator reported the most consistent results around **25–35 cm**. One success after moving B does not establish a near-field blind spot, receiver damage, or a maximum range. In F106, F108 and F109, first D frames appeared about 3.4, 9.2 and 8.4 s after the approximate command acknowledgement. Host buffering, sensor behavior and missed UHF packets can all affect those times. The 403.2 ms spacing describes repetitions after activation. The LF listening period remains unknown.

**Next controlled check.** Fix one loose sensor and the UHF receiver. Move only the activator on the same axis. Compare 15, 30 and 50 cm in varied order, three full single WAKE trials each, with comparable idle gaps. Record pre-trigger traffic, first fresh target-ID time and success per trial. Keep the geometry fixed throughout each trial. Count each trial once regardless of packet repeats.
