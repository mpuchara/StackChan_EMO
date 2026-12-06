// SPDX-License-Identifier: MIT
#pragma once
#include <atomic>
#include <algorithm>
#include <cstdint>
#include <cstddef>
#include <esp_timer.h>
namespace emo {
inline std::atomic<int> native_mouth_weight{0};
inline std::atomic<uint32_t> native_mouth_tick{0};
inline void native_audio_meter(const int16_t* pcm, size_t count) {
    uint32_t sum = 0;
    size_t n = 0;
    for (size_t i = 0; i < count; i += 4) {
        const int v = pcm[i];
        sum += static_cast<uint32_t>(v < 0 ? -v : v);
        ++n;
    }
    const int mean = n ? static_cast<int>(sum / n) : 0;
    native_mouth_weight.store(std::clamp((mean - 100) / 35, 0, 100));
    native_mouth_tick.store(static_cast<uint32_t>(esp_timer_get_time() / 1000));
}
inline int native_audio_mouth_weight() {
    const uint32_t now = static_cast<uint32_t>(esp_timer_get_time() / 1000);
    return now - native_mouth_tick.load() > 140 ? 0 : native_mouth_weight.load();
}
}
