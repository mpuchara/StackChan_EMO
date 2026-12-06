// SPDX-License-Identifier: MIT
#pragma once

namespace emo {
inline constexpr int kPitchServoId = 2;
// StackChan motion angles are in tenths of a degree, positive pitch is up.
inline constexpr int kPitchMaxAngle = 550;

constexpr int angleToRawDelta(int angle)
{
    return angle * 16 / 5 / 10;
}

constexpr int pitchRawUpperLimit(int zero, int rawMax)
{
    const int calibratedMax = zero + angleToRawDelta(kPitchMaxAngle);
    return calibratedMax < rawMax ? calibratedMax : rawMax;
}

constexpr int clampPitchRawTarget(int target, int zero, int rawMax)
{
    const int limit = pitchRawUpperLimit(zero, rawMax);
    return target < limit ? target : limit;
}
}  // namespace emo
