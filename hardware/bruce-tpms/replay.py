#!/usr/bin/env python3
"""Replay archived IQ through the Bruce TPMS decoder and compare against rtl_433."""
import argparse
from collections import Counter
import json
from pathlib import Path
import subprocess
import tempfile

HARNESS = r"""
#include "rf_decoder_hyundai_vdo_tpms.h"
#include "rf_fsk_receive_profile.h"
#include <array>
#include <cassert>
#include <iostream>
#include <sstream>

int main() {
    std::array<uint8_t, 256> registers{};
    auto apply = [&](const char *name) {
        return rf_apply_fsk_receive_profile(
            name, [&](uint8_t a, uint8_t v) { registers[a] = v; return true; },
            [&](uint8_t a) { return registers[a]; }
        );
    };
    assert(apply(RF_HYUNDAI_VDO_RX_PRESET) == RfFskReceiveProfileResult::Applied);
    assert(registers[0x10] == 0x69 && registers[0x15] == 0x45);
    assert(apply("2FSKDev476Async") == RfFskReceiveProfileResult::Applied);
    assert(registers[0x10] == 0x67 && registers[0x15] == 0x47);

    for (std::string line; std::getline(std::cin, line);) {
        std::istringstream input(line);
        std::vector<int> pulses;
        for (int p; input >> p;) pulses.push_back(p);
        RfCodes result;
        if (!rf_decode_hyundai_vdo_tpms(pulses, result)) continue;
        assert(rf_hyundai_vdo_tpms_crc(result));
        for (int &p : pulses) p = -p;
        RfCodes inverted;
        assert(rf_decode_hyundai_vdo_tpms(pulses, inverted));
        assert(inverted.key == result.key && inverted.fix == result.fix);
        pulses.resize(pulses.size() / 2);
        // A RAW block can contain two complete frames. Test truncation with less than one frame.
        pulses.resize(std::min<size_t>(pulses.size(), 90));
        assert(!rf_decode_hyundai_vdo_tpms(pulses, inverted));
        std::cout << std::hex << result.serial << ' ' << result.key << '\n';
        result.fix ^= 1U;
        assert(!rf_hyundai_vdo_tpms_crc(result));
    }
}
"""


def expected_packets(capture, output):
    result = subprocess.run(
        ["rtl_433", "-c", "/dev/null", "-r", str(capture), "-R", "186",
         "-W", str(output), "-F", "json"],
        check=True, capture_output=True, text=True,
    )
    packets = map(json.loads, result.stdout.splitlines())
    return Counter((p["id"], p["pressure_kPa"], p["temperature_C"]) for p in packets)


def pulse_lines(path):
    for block in path.read_text().split(";end\n"):
        rows = block.splitlines()
        if not any(row.startswith(";fsk ") for row in rows):
            continue
        pulses = []
        for row in rows:
            if row and row[0].isdigit():
                high, low = map(int, row.split())
                if high:
                    pulses.append(high)
                if low:
                    pulses.append(-low)
        if pulses:
            yield " ".join(map(str, pulses))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bruce", type=Path, help="Patched Bruce source tree")
    parser.add_argument("capture", type=Path, nargs="+", help="Original CU8 IQ capture(s)")
    args = parser.parse_args()
    protocol = args.bruce / "src/modules/rf/protocols"
    decoder = protocol / "decoders"

    with tempfile.TemporaryDirectory() as folder:
        temp = Path(folder)
        (temp / "Arduino.h").write_text("#pragma once\n#include <string>\nusing String = std::string;\n")
        (temp / "test.cpp").write_text(HARNESS)
        exe = temp / "replay"
        subprocess.run(
            ["c++", "-std=c++17", "-I", str(temp), "-I", str(protocol), "-I", str(decoder),
             str(temp / "test.cpp"), str(decoder / "rf_decoder_hyundai_vdo_tpms.cpp"),
             str(decoder / "rf_decoder_tpms.cpp"), "-o", str(exe)], check=True,
        )
        for capture in args.capture:
            pulse_file = temp / "capture.ook"
            expected = expected_packets(capture, pulse_file)
            result = subprocess.run(
                [str(exe)], input="\n".join(pulse_lines(pulse_file)) + "\n",
                check=True, capture_output=True, text=True,
            )
            actual = Counter()
            for row in result.stdout.splitlines():
                sensor, key = [int(value, 16) for value in row.split()]
                actual[(f"{sensor:08x}", ((key >> 8) & 0xFF) * 1.375, (key & 0xFF) - 50)] += 1
            if actual != expected:
                raise SystemExit(f"{capture.parent.name}: unexpected {actual - expected}, missing {expected - actual}")
            print(f"{capture.parent.name}: {sum(actual.values())} CRC packets agree with rtl_433")


if __name__ == "__main__":
    main()
