"""Test grouped frames, shortened preambles and rejects using the former failing cases."""
from pathlib import Path
import random
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parent))
import replay

bruce, captures = (Path(arg).resolve() for arg in sys.argv[1:])
protocol = bruce/'src/modules/rf/protocols'
decoders = protocol/'decoders'
source = r"""
#include "rf_decoder_hyundai_vdo_tpms.h"
#include <cassert>
#include <iostream>
#include <sstream>
int main() {
    for (std::string line; std::getline(std::cin, line);) {
        std::istringstream stream(line);
        std::vector<int> pulses;
        for (int pulse; stream >> pulse;) pulses.push_back(pulse);
        rf_visit_hyundai_vdo_tpms_frames(pulses, [](RfCodes &packet, void *) {
            assert(rf_hyundai_vdo_tpms_crc(packet));
            std::cout << std::hex << packet.key << ':' << packet.fix << ' ';
        }, nullptr);
        std::cout << '\n';
    }
}
"""

with tempfile.TemporaryDirectory() as folder:
    temp = Path(folder)
    (temp/'Arduino.h').write_text('#pragma once\n#include <string>\nusing String = std::string;\n')
    (temp/'test.cpp').write_text(source)
    exe = temp/'test'
    subprocess.run(['c++','-std=c++17','-I',temp,'-I',protocol,'-I',decoders,temp/'test.cpp',
                    decoders/'rf_decoder_hyundai_vdo_tpms.cpp',decoders/'rf_decoder_tpms.cpp','-o',exe],check=True)

    def decode(blocks):
        output = subprocess.run([exe],input='\n'.join(blocks)+'\n',check=True,capture_output=True,text=True)
        return [line.split() for line in output.stdout.splitlines()]

    for name, count in [('hamaton-wake-102832',11), ('hamaton-wake-repeat-103613',143)]:
        ook = temp/(name+'.ook')
        replay.expected_packets(captures/name/'433.92M_1000k.cu8',ook)
        blocks = list(replay.pulse_lines(ook))
        expected = decode(blocks)
        assert len(expected) == count and all(len(results)==1 for results in expected)
        clipped = [' '.join(block.split()[1:]) for block in blocks]
        assert decode(clipped) == expected
        assert all(not response for response in decode([' '.join(b.split()[:90]) for b in blocks]))
        print(f'{name}: {count} full and clipped packets agree; truncated frames rejected')

    a, b = blocks[7:9]
    assert decode([a+' -8497 60 '+b])[0] == expected[7]+expected[8]
    assert decode([b+' -8497 60 '+a])[0] == expected[8]+expected[7]
    assert decode([a+' -8497 60 '+b+' -8497 60 '+a])[0] == expected[7]+expected[8]+expected[7]
    print('Grouped capture: both sensor IDs and a later repeat recovered in order')

    def pulses(chips):
        out = []
        for bit in chips:
            width = 52 if bit == '1' else -52
            if out and (out[-1] > 0) == (width > 0):
                out[-1] += width
            else:
                out.append(width)
        return ' '.join(map(str,out))

    preserved_key, preserved_fix = expected[7][0].split(':')
    wire_value = int(preserved_key+preserved_fix.zfill(4), 16)
    sync = '010101010101010101010110'
    bits = lambda value: ''.join('01' if bit == '0' else '10' for bit in f'{value:080b}')
    assert decode([pulses(sync+bits(wire_value))])[0] == expected[7]
    assert decode([pulses(sync+bits(wire_value ^ 1))]) == [[]]
    rng = random.Random(6741)
    unrelated = [pulses(''.join(rng.choices('01', k=300))) for _ in range(10000)]
    assert all(not reply for reply in decode(unrelated))
    print('Rejected corrupted CRC and 10,000 seeded unrelated pulse blocks')
