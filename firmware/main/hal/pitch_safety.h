// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <cstdint>

namespace emo {
inline constexpr int kPitchServoId = 2;
inline constexpr int kPitchFactoryZero = 620;
// Tenths of a degree. 55 deg is the physical safety boundary; reserve 10 deg
// for calibration error, servo tracking error and mechanical inertia.
inline constexpr int kPitchMaxAngle = 550;
inline constexpr int kPitchCommandAngle = 450;
inline constexpr int kPitchRecoveryAngle = 350;
inline constexpr int kPitchCalibrationToleranceRaw = 32;
inline constexpr int kPitchMaxSpeedRaw = 120;

constexpr int angleToRawDelta(int angle)
{
    return static_cast<int>(static_cast<int64_t>(angle) * 16 / 50);
}

constexpr bool pitchZeroValid(int zero)
{
    return zero >= kPitchFactoryZero - kPitchCalibrationToleranceRaw &&
           zero <= kPitchFactoryZero + kPitchCalibrationToleranceRaw;
}

constexpr int pitchRawUpperLimit(int zero, int rawMax)
{
    return std::min({rawMax, kPitchFactoryZero + angleToRawDelta(kPitchMaxAngle),
                     zero + angleToRawDelta(kPitchMaxAngle)});
}

constexpr int pitchRawCommandLimit(int zero, int rawMax)
{
    return std::min({rawMax, kPitchFactoryZero + angleToRawDelta(kPitchCommandAngle),
                     zero + angleToRawDelta(kPitchCommandAngle)});
}

constexpr int pitchCommandAngleLimit(int zero, int rawMax)
{
    return std::max(0, (pitchRawCommandLimit(zero, rawMax) - zero) * 50 / 16);
}

constexpr int clampPitchRawTarget(int target, int zero, int rawMax)
{
    return std::min(target, pitchRawCommandLimit(zero, rawMax));
}

constexpr int clampPitchBusTarget(int target, int configuredMax)
{
    return std::clamp(target, 0,
        std::clamp(configuredMax, 0, kPitchFactoryZero + angleToRawDelta(kPitchCommandAngle)));
}

constexpr int pitchSpeed(int requested)
{
    return requested <= 0 ? kPitchMaxSpeedRaw : std::min(requested, kPitchMaxSpeedRaw);
}
}  // namespace emo
