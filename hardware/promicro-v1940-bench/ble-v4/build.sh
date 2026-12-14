#!/bin/sh
set -eu
cd "$(dirname "$0")"

if [ -x "$HOME/.platformio/penv/bin/pio" ]; then pio="$HOME/.platformio/penv/bin/pio"; else pio=pio; fi
pio="${PIO_EXECUTABLE:-$pio}"
pio_packages="${PIO_PACKAGES_DIR:-$HOME/.platformio/packages}"
converter="$pio_packages/framework-arduinoadafruitnrf52/tools/uf2conv/uf2conv.py"
build=".pio/build/v1940-ble"
"$pio" run
flash_base="$(arm-none-eabi-objdump -h "$build/firmware.elf" | awk '$2 == ".text" { print $5 }')"
if [ "$flash_base" != "00026000" ]; then
    echo "Unexpected application flash base: $flash_base" >&2
    exit 1
fi
arm-none-eabi-objcopy -O binary "$build/firmware.elf" "$build/firmware.bin"
python3 "$converter" --family 0x239A00B3 --base 0x26000 --convert \
    --output "$build/v1940-ble-raw-v4.uf2" "$build/firmware.bin"
python3 verify.py
cp "$build/v1940-ble-raw-v4.uf2" .
cp "$build/firmware.zip" v1940-ble-raw-v4-dfu.zip
