**English** · [Українська](README.uk.md)

# EL-50448 with nRF52840 control

A battery-powered 125 kHz TPMS activator built from a **TPGM Ver 2.0** EL-50448. The nRF52840 drives the existing output pair and coil through an inverting MOSFET stage. Use the original button, USB or Bluetooth LE. A separate RTL-SDR or T-Embed listens for replies at 433.92 MHz.

**Bench result · 14 December 2026** · All four programmed Hamaton HTS-A71BM IDs were received with valid Hyundai-VDO CRCs. One standard WAKE produced 100 valid frames from one sensor in 25 groups. Several other attempts produced no valid frames. The operator found roughly 25–35 cm useful for loose sensors. The experiment did not establish a guaranteed range, a listening period or support for the factory wheels.

![External CH1 pickup of the same WAKE frame sent through the RAW and DATA commands](results/ch1.png)

## Vehicles worth testing

**Vehicle compatibility is unverified for every model below.** The successful bench tests used loose Hamaton HTS-A71BM sensors programmed with the European Kia Sportage QL profile `09A8 v1`. [Hamaton lists this replacement for the 2016–2021 Sportage](https://www.hamaton-tpms.com/pages/tpms_vehicle_information.php?make=Kia&model=Sportage&year=2016+-+2021_). We have yet to confirm a response from the factory sensors on any of these vehicles.

The March 2025 VDO catalogue lists the same Continental TG1C sensor marking, `A2C98607301`, for these [Kia models (p. 4)](https://aftermarket.vdo.com/media/ye5nn0io/vdo_tpms_oe-sensors_application_list_deplusen.pdf#page=4) and [Hyundai models (p. 2)](https://aftermarket.vdo.com/media/ye5nn0io/vdo_tpms_oe-sensors_application_list_deplusen.pdf#page=2). The dates are the first months listed for each application. Check the actual sensor marking, OE number and market before testing. Later model years may use different sensors.

| Vehicle | First month in VDO catalogue | OE sensor number |
|---|---|---|
| Kia Sportage (QL) | 10.2015 | `52933-D9100` |
| Kia Niro | 04.2016 | `52933-D4100` |
| Kia Optima (JF) | 08.2015 | `52933-D4100` |
| Kia Soul (SK3) | 02.2018 | `52933-D4100` |
| Hyundai Grandeur (HG, IG) | 03.2014 | `52933-D4100` |
| Hyundai IONIQ Hybrid | 06.2016 | `52933-D4100` |

A matching sensor marking makes WAKE worth trying. It does not guarantee a response to this command or successful decoding by the 433.92 MHz Hyundai-VDO preset.

## Start here

1. Check the [PCB revision, wiring and supply rails](docs/BUILD.md) before applying power. The [KiCad reconstruction](hardware/original-schematic/README.md) shows the stock board.
2. For the tested **Pro Micro V1940, nice!nano S140 6.1.1, FWID 0xB6**, download the [v4 application UF2](releases/v4/v1940-ble-raw-v4.uf2) or [serial application DFU](releases/v4/v1940-ble-raw-v4-dfu.zip). [SHA-256 checksums](releases/v4/SHA256SUMS). These images require the matching bootloader and SoftDevice.
3. Start the [T-Embed receiver](hardware/bruce-tpms/README.md) or [RTL-SDR monitor](docs/RESULTS.md#receive-a-reply) before pressing the button. Leave the sensor still for the entire burst. Check its ID against a quiet baseline.
4. See the [v4 controller and Python client](hardware/promicro-v1940-bench/ble-v4/README.md) for pairing, custom frames and cancellation. Read the [test record](docs/RESULTS.md) for conditions, failures and open questions.

| Button | LF output | Green LED half-period |
|---|---|---|
| Single | WAKE, 298 frames in 10.0128 s | 500 ms |
| Double within 350 ms | 30 experimental EXIT_SHIP frames, 2 s pause, then WAKE | 100 ms during EXIT_SHIP |
| Hold for 750 ms | SCAN, five WAKE bursts with four 2 s pauses | 250 ms |
| Release and press during a job | Cancel playback | Off on return to idle |

The LED indicates local playback. Only an independent radio capture can confirm a reply. The effect of EXIT_SHIP on sensor state remains unverified. The T-Embed patch is a receiver. BLE control was tested from macOS.

## Reproduce the checks

Run these commands from the repository root with Python 3, NumPy, a C compiler and a C++17 compiler with sanitizers. The first command regenerates the profile from the pinned encoder. The last command checks the preserved stock reconstruction.

```sh
python3 tools/export_tg1c_wake.py
git diff --exit-code -- profiles
sh hardware/promicro-v1940-bench/ble-v4/test.sh
python3 results/verify.py
(cd releases/v4 && shasum -a 256 -c SHA256SUMS)
(cd hardware/original-schematic && shasum -a 256 -c SHA256SUMS)
```

The [pinned TPMSFlipper files](reference/tpmsflipper/source.json) retain their [upstream license](reference/tpmsflipper/LICENSE) and [attribution](reference/tpmsflipper/licenses/MIT-flipper-zero-tpms.txt). The [generated profile](profiles/tg1c_wake.json) records source hashes and carrier states. The public data includes three complete oscilloscope buffers and de-identified RF timing records. Original receiver recordings, device backups, pairing data and the full hardware journal remain in the local archive.
