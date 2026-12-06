// SPDX-License-Identifier: MIT
#include "../main/hal/pitch_safety.h"
#include <cassert>
#include <climits>

static_assert(emo::kPitchMaxAngle == 550);
static_assert(emo::kPitchCommandAngle == 450);
static_assert(emo::angleToRawDelta(550) == 176);
static_assert(emo::angleToRawDelta(450) == 144);
static_assert(emo::pitchRawUpperLimit(620, 1000) == 796);
static_assert(emo::pitchRawUpperLimit(650, 1000) == 796);
static_assert(emo::pitchRawUpperLimit(588, 1000) == 764);
static_assert(emo::pitchRawCommandLimit(620, 1000) == 764);
static_assert(emo::pitchRawCommandLimit(650, 1000) == 764);
static_assert(emo::pitchRawCommandLimit(588, 1000) == 732);
static_assert(emo::pitchCommandAngleLimit(650, 1000) == 356);
static_assert(!emo::pitchZeroValid(796));
static_assert(emo::pitchZeroValid(588) && emo::pitchZeroValid(652));
static_assert(!emo::pitchZeroValid(587) && !emo::pitchZeroValid(653));
static_assert(emo::clampPitchBusTarget(65535, 1000) == 764);
static_assert(emo::clampPitchBusTarget(900, 732) == 732);
static_assert(emo::clampPitchBusTarget(-1, 732) == 0);
static_assert(emo::pitchSpeed(0) == 120 && emo::pitchSpeed(65535) == 120);
static_assert(emo::pitchSpeed(50) == 50);
int main() {
    // All possible remote angles, raw bus positions, and accepted calibration offsets.
    for (int zero = 588; zero <= 652; ++zero) {
        const int work = emo::pitchRawCommandLimit(zero, 1000);
        const int hard = emo::pitchRawUpperLimit(zero, 1000);
        assert(work < hard && hard - work >= 32);
        for (int raw = 0; raw <= 65535; ++raw)
            assert(emo::clampPitchBusTarget(raw, work) <= work);
        for (int angle = -1280; angle <= 1280; ++angle)
            assert(emo::clampPitchRawTarget(zero + emo::angleToRawDelta(angle), zero, 1000) <= work);
    }
    assert(emo::angleToRawDelta(INT_MAX) > 0);
    return 0;
}
