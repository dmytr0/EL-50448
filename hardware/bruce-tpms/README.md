# Bruce v3 receiver patch for T-Embed CC1101 Plus

Apply [receiver-v3.patch](receiver-v3.patch) to the exact [Bruce base](https://github.com/BruceDevices/firmware/commit/1603cf3c6d3472dfe4bf5af7f0dd2abdf82bcac7). This public copy disables the bench owner's four ID stars. It still accepts every valid Hyundai-VDO ID. The local application and Launcher slot backups include device-specific information and are excluded.

## Receive

Select **RF → ProtoPirate → Receiver settings → Preset → TPMS VDO**, then **Receive signal**. The preset fixes 433.92 MHz and disables hopping. One row per ID shows the last pressure, count and age. The detailed entry includes temperature. A count is a packet count. One activation may produce many packets.

V3 uses CC1101 hardware sync 0x5556, 2-FSK, fixed 20-byte payload plus two status bytes, hardware CRC off and no inherited frequency offset. The decoder checks the Manchester pairs and VDO CRC-8. The driver returns to RX after draining the FIFO. Saved Bruce_VDO_FIFO data reconstructs a nominal sync prefix and edge timing. Use raw IQ to measure actual timing. Unmatched counts rejected captures presented to the decoder. Missed hardware sync is invisible to that counter.

## Build from source

Run from a clean Bruce checkout. Set EL50448 to the absolute path to this repository. Initialize Bruce's normal PlatformIO dependencies. Install zopfli 0.4.3 in the PlatformIO Python environment. Place Terser 5.44.1, html-minifier-terser 7.2.0 and clean-css-cli 5.6.3 together on PATH.

```sh
git checkout --detach 1603cf3c6d3472dfe4bf5af7f0dd2abdf82bcac7
git submodule update --init --recursive
git apply --check "$EL50448/hardware/bruce-tpms/receiver-v3.patch"
git apply "$EL50448/hardware/bruce-tpms/receiver-v3.patch"
export BRUCE_OFFLINE_WEB_ASSETS=1 BRUCE_PACK_WEB=1
export BRUCE_LOCAL_TERSER="$(command -v terser)"
pio run -e lilygo-t-embed-cc1101
```

With M5 Launcher, check the application size against the actual slot and use the application image. Do not assume a fixed partition offset. The public patch was checked on the pinned base and its decoder was tested on the host. The physical receiver tests used the local v3 build with stars enabled.

## Decoder regression

[rx_regression.py](rx_regression.py) uses [replay.py](replay.py), a C++17 compiler, rtl_433 and the two private 4 December captures. Run `python3 -B rx_regression.py /path/to/patched/Bruce /path/to/2026-12-04` from this directory with the original recordings. The regression compares full and shortened preambles, joins multiple bursts, and rejects truncated frames, a corrupted CRC and 10,000 seeded unrelated blocks. See [bench results](../../docs/RESULTS.md) for reception limits.
