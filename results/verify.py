"""Offline checks for the public EL-50448 measurements. Requires NumPy."""
from collections import Counter
import gzip
import json
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
PROFILE = json.loads((HERE.parent / "profiles/tg1c_wake.json").read_text())
SLOTS = np.array(PROFILE["slots"])
SAMPLE_RATE = 10_000_000
PERIOD_SAMPLES = 80


def check_pickup(name, expected):
    # One 125 kHz Fourier coefficient per 8 us. Find the lead-ins before
    # comparing slots, without placing frames on a predetermined time grid.
    samples = np.frombuffer(gzip.decompress((HERE / f"{name}.i8.gz").read_bytes()), "i1")
    assert samples.size == 7_000_000
    cycles = samples.reshape(-1, PERIOD_SAMPLES)
    carrier = np.fft.rfft(cycles, axis=1)[:, 1]
    envelope = abs(carrier)
    high = np.flatnonzero(envelope > np.percentile(envelope, 99) * 0.5)
    runs = np.split(high, np.flatnonzero(np.diff(high) > 7) + 1)
    starts = [int(run[0]) for run in runs if len(run) > 150]
    complete = [i for i in starts if i + 3200 <= len(carrier)]
    assert len(complete) == expected, (name, complete)
    tolerance_us = 8 if name == "F078" else 0  # One detection bin on the button capture.
    assert np.all(abs(np.diff(complete) * 8 - PROFILE["cycle_us"]) <= tolerance_us)
    frequencies = []
    for i in complete:
        lead = carrier[i + 45:i + 235]
        phase = np.unwrap(np.angle(lead))
        slope = np.polyfit(np.arange(len(lead)), phase, 1)[0]
        frequencies.append(SAMPLE_RATE / PERIOD_SAMPLES * (1 + slope / (2 * np.pi)))
        # The middle eight cycles of each slot avoid the switching edges.
        window = envelope[i + 256:i + 3200].reshape(184, 16)
        bits = np.median(window[:, 4:12], axis=1) > 0.4 * np.median(abs(lead))
        np.testing.assert_array_equal(bits, SLOTS)
        pairs = bits[88:].reshape(-1, 2)
        assert np.all(pairs[:, 0] != pairs[:, 1])
        assert np.packbits(pairs[:, 0]).tobytes().hex() == "9ea1ec3993c6"
    print(f"{name}: {expected} frames, {expected * 184} slots matched, "
          f"median lead frequency {np.median(frequencies):.1f} Hz")


def check_rf():
    # These are exported frame times, not the original IQ samples.
    runs = json.loads((HERE / "rf.json").read_text())
    for name, record in runs.items():
        if "frames_us" in record:
            assert Counter(label for _, label in record["frames_us"]) == record["strict"]
    trial = runs["F113"]
    assert trial["strict"] == {"B": 100}
    times = np.array(trial["frames_us"], dtype=object)[:, 0].astype(int).reshape(25, 4)
    np.testing.assert_array_equal(times[:, 0], trial["repeat1_us"]["B"])
    error = np.max(abs(times[:, 0] - times[0, 0] - np.arange(25) * 403_200))
    assert error <= 40
    assert sum(runs["F116"].values()) == 189
    assert sum(runs["F117"][k] for k in "ABCD") == 277
    print(f"F113: 25 groups of four, maximum start deviation {error} us")
    print("F116 and F117: four IDs each, 189 and 277 counts in separate windows")


if __name__ == "__main__":
    if not __debug__:
        raise SystemExit("Run without Python optimization so assertions are enabled.")
    for label, count in [("F078", 10), ("raw", 7), ("data", 6)]:
        check_pickup(label, count)
    check_rf()
