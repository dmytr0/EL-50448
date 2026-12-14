# V1940 BLE + USB v4

Application only for this nRF52840 Pro Micro V1940, nice!nano S140 6.1.1 (0xB6). Keep the [v3 image](../usb-test/v1940-usb-wake-v3.uf2) for rollback. Use the UF2 on the identified NICENANO volume or the application DFU zip with the serial bootloader. Turn the common battery switch off and leave USB connected for installation. No separate coil supply switch is assumed.

P0.17 idles high for the inverting A2SHB. P0.13 enables the peripheral rail. P0.20 to ground is the 30 ms debounced button. P0.22 drives the green LED. The firmware waits for a stable release at startup. Single press plays WAKE, double within 350 ms plays EXIT_SHIP then WAKE, hold 750 ms plays SCAN. Release and press again to cancel any active job. LED half-periods are 500 ms for WAKE, 100 ms for EXIT_SHIP, 250 ms for SCAN and 125 ms for custom commands. A timeout gives three short flashes.

## Release artifacts

Download the [application UF2](../../../releases/v4/v1940-ble-raw-v4.uf2) or [DFU package](../../../releases/v4/v1940-ble-raw-v4-dfu.zip) and verify against [SHA256SUMS](../../../releases/v4/SHA256SUMS). This is a build of the corrected v4 source. The installed bench UF2 hash is recorded in [checks.txt](checks.txt). The public build uses a neutral PlatformIO package path. Comparing the application binaries showed only the LittleFS source path changed. The public package was verified offline. It has not been flashed again.

Build from the complete repository using `sh build.sh`. The release used nordicnrf52 10.11.0, Adafruit nRF52 core 1.7.0 and GCC 7.2.1. The Feather board definition supplies the framework. Pin assignments and firmware validation target the V1940 setup above. To reproduce the public UF2 hash on the build host, both PLATFORMIO_PACKAGES_DIR and PIO_PACKAGES_DIR pointed at `/private/tmp/el50448-public-build/v4-packages`, a link to the installed PlatformIO packages. Other paths can change the embedded assertion string. DFU ZIP metadata can also vary.

## First connection from macOS

Run in this directory with Homebrew Python and the packages in requirements.txt. Confirm the board on USB before pairing.

```sh
./tpms_ble.py --usb id
./tpms_ble.py pin
./tpms_ble.py id
./tpms_ble.py status
```

The first command must return `EL50448 USB PWM 4`. The PIN command uses USB only. Keep the board powered while pairing. Use the six digits including leading zeros when macOS prompts. The controller requests encrypted, passkey-authenticated access with the Adafruit Bluefruit pairing_pin pattern. A new random PIN is generated on each boot for new pairing. Use a saved bond on subsequent connections. If a bond is lost, forget the old pairing and repeat over USB. The board advertises as `EL50448-LF`. The client requires a single matching name and Nordic UART service. Use --address with the CoreBluetooth UUID to disambiguate. [Bleak macOS pairing](https://bleak.readthedocs.io/en/latest/backends/macos.html#pairing) is triggered by protected characteristic access. Allow Bluetooth for the terminal if prompted.

## Commands

BLE is the default. Add --usb for the same protocol on serial. --dry-run only prints the wire format. The examples below do not transmit until --dry-run is removed.

```sh
./tpms_ble.py wake --dry-run
./tpms_ble.py exit_ship --dry-run
./tpms_ble.py scan --dry-run
./tpms_ble.py data 9E A1 EC 39 93 C6 --repeat 298 --dry-run
./tpms_ble.py hex AA 55 --slot 128 --repeat 3 --dry-run
./tpms_ble.py bits 1011000 --slot 128 --dry-run
./tpms_ble.py raw 2048 128 128 8000 --repeat 1 --dry-run
```

| Request | Meaning |
|---|---|
| id, caps, status | Firmware identity, capabilities, current state |
| stop | Cancel an active job, including pauses |
| burst | 100 ms carrier |
| wake | 298 frames in 10.0128 s |
| exit_ship | 30 candidate EXIT SHIP frames, 2 s pause, then WAKE |
| scan | Five WAKE bursts with 2 s gaps |
| data | Arbitrary byte payload with the existing 2048 µs lead, 88 header slots, MSB-first Manchester (1 → 10, 0 → 01), 8000 µs trailing gap. No checksum added to the air payload |
| hex, bits | Literal carrier states, MSB first, 1 means carrier on. No framing. Slot default 128 µs |
| raw | Alternating ON, OFF, ON, ... in microseconds. Include any trailing gap explicitly |

The waveform stays on the nRF. PWM EasyDMA uses 125 kHz at 50% duty while ON. No BLE arrival timing is used for the carrier. Custom requests default to one frame. Timing must use 8 µs multiples. Limits are 32767 periods per frame (262136 µs), 65535 repetitions, 10012800 µs per custom job and 100000 µs maximum uninterrupted carrier including wrap. These software bounds are not a thermal rating. Use short trials first.

One client at a time. The CLI waits for DONE, so use Ctrl+C to disconnect a running BLE job, the physical button or a second USB terminal with `./tpms_ble.py --usb stop`. Firmware cancels a BLE job once loss of the link or notification subscription is detected. A USB or button job continues on BLE disconnect. A lost reply is not retried. DONE indicates local playback only, never a confirmed sensor response.

## Wire format and checks

Nordic UART RX 6e400002-b5a3-f393-e0a9-e50e24dcca9e, TX 6e400003-b5a3-f393-e0a9-e50e24dcca9e. Subscribe to TX before writing RX. Send ASCII in chunks of up to 20 bytes with response, terminated by LF. USB CDC 115200 uses the same lines. ID, CAPS, STATUS, STOP, WAKE, EXIT_SHIP, SCAN and BURST use uppercase literal names. Custom lines are ! followed by eight hex CRC32 digits (zlib over the exact ASCII body), one space and the body. E.g. `!4C516962 RAW 1 2048,128,128,8000`. Body fields are command, repeats, optional slot duration for HEX/BITS only, then one contiguous value. A line must fit 4096 bytes excluding newline. A gap over 3 s discards the partial line through its next terminator. A busy controller rejects new playback commands. Replies include OK, DONE, ERR or CANCEL and a job name.

Run `sh test.sh` with a C++17 compiler and sanitizers. Run `sh build.sh` with PlatformIO, Arm GNU tools and Python 3. The build checks the application address, UF2 records and DFU manifest against the binary. The hardware-specific code shares the existing carrier and profile headers. Host simulations cannot establish actual GPIO levels, BLE pairing, LF waveform or sensor acceptance.
