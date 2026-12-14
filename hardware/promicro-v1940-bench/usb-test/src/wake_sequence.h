#pragma once

#include <array>
#include <algorithm>
#include <cstdint>

#include "../../../../profiles/tg1c_wake.h"

namespace wake {
constexpr unsigned period_us = 1000000 / TG1C_WAKE_CARRIER_HZ;
constexpr unsigned lead_periods = TG1C_WAKE_LEAD_US / period_us;
constexpr unsigned slot_periods = TG1C_WAKE_SLOT_US / period_us;
constexpr unsigned gap_periods = TG1C_WAKE_GAP_US / period_us;
constexpr unsigned frame_periods = lead_periods + TG1C_WAKE_SLOT_COUNT * slot_periods + gap_periods;
constexpr unsigned rounds = 149;
constexpr unsigned frame_count = 2 * rounds;
constexpr unsigned duration_us = frame_count * frame_periods * period_us;
static_assert(1000000 % TG1C_WAKE_CARRIER_HZ == 0, "Integral carrier period required");
static_assert(TG1C_WAKE_LEAD_US % period_us == 0 && TG1C_WAKE_SLOT_US % period_us == 0 &&
              TG1C_WAKE_GAP_US % period_us == 0, "All intervals must contain complete PWM periods");

using Sequence = std::array<uint16_t, frame_periods>;

inline void fill(Sequence& sequence, const uint8_t (&slots)[TG1C_WAKE_SLOT_COUNT], uint16_t on, uint16_t off)
{
    auto next = std::fill_n(sequence.begin(), lead_periods, on);
    for (uint8_t slot : slots) {
        next = std::fill_n(next, slot_periods, slot ? on : off);
    }
    std::fill_n(next, gap_periods, off);
}
}
