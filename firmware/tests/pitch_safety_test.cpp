// SPDX-License-Identifier: MIT
#include "../main/hal/pitch_safety.h"

static_assert(emo::kPitchMaxAngle == 550);
static_assert(emo::angleToRawDelta(550) == 176);
static_assert(emo::angleToRawDelta(870) == 278);
static_assert(emo::pitchRawUpperLimit(620, 1000) == 796);
static_assert(emo::pitchRawUpperLimit(500, 1000) == 676);
static_assert(emo::pitchRawUpperLimit(900, 1000) == 1000);
static_assert(emo::clampPitchRawTarget(898, 620, 1000) == 796);
static_assert(emo::clampPitchRawTarget(797, 620, 1000) == 796);
static_assert(emo::clampPitchRawTarget(795, 620, 1000) == 795);
static_assert(emo::clampPitchRawTarget(796, 620, 1000) == 796);
static_assert(emo::clampPitchRawTarget(630, 620, 1000) == 630);

int main() { return 0; }
