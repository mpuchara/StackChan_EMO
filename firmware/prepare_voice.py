#!/usr/bin/env python3
"""Audio-only adapter, applied AFTER the original M5Stack patch."""
from pathlib import Path
import sys
root = Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).parent / "xiaozhi-esp32"
files = {}
def replace(path, old, new, count=1):
    if path not in files:
        files[path] = (root/path).read_text(encoding="utf-8")
    if files[path].count(old) != count:
        raise RuntimeError(f"{path}: expected {count}, found {files[path].count(old)}: {old[:100]!r}")
    files[path] = files[path].replace(old,new)
app="main/application.cc"
h="main/application.h"
a="main/audio/audio_service.cc"
ah="main/audio/audio_service.h"
# Espen keeps speaking until real playback is drained. Leave factory OTA,
# pairing, device identity, Wi-Fi, display and servo code untouched.
replace(h,"    bool aborted_ = false;", """    bool aborted_ = false;
    std::mutex voice_mutex_;
    std::deque<std::unique_ptr<AudioStreamPacket>> voice_early_;
    uint32_t voice_generation_ = 0;
    bool voice_accepting_ = false;
    bool voice_ready_ = false;
    int64_t voice_last_us_ = 0;
    uint32_t voice_packets_ = 0;
    uint32_t voice_dropped_ = 0;
    int64_t voice_gap_us_ = 0;
    int64_t voice_stop_us_ = 0; // main task only
    void ClearVoiceTts();
    void FinishVoiceTts();""")
replace(app,"        auto bits = xEventGroupWaitBits(event_group_, ALL_EVENTS, pdTRUE, pdFALSE, portMAX_DELAY);",
"""        auto bits = xEventGroupWaitBits(event_group_, ALL_EVENTS, pdTRUE, pdFALSE,
                                        voice_stop_us_ ? pdMS_TO_TICKS(50) : portMAX_DELAY);""")
replace(app,"        if (bits & MAIN_EVENT_ERROR) {","""        if (bits & MAIN_EVENT_ERROR) {
            ClearVoiceTts();
            voice_stop_us_ = 0;""")
replace(app,"        if (bits & MAIN_EVENT_CLOCK_TICK) {","""        FinishVoiceTts();
        if (bits & MAIN_EVENT_CLOCK_TICK) {""")
replace(app,"""    protocol_->OnIncomingAudio([this](std::unique_ptr<AudioStreamPacket> packet) {
        if (GetDeviceState() == kDeviceStateSpeaking) {
            audio_service_.PushPacketToDecodeQueue(std::move(packet));
        }
    });""","""    protocol_->OnIncomingAudio([this](std::unique_ptr<AudioStreamPacket> packet) {
        std::lock_guard<std::mutex> lock(voice_mutex_);
        if (!voice_accepting_) return;
        const auto now = esp_timer_get_time();
        if (voice_last_us_ && now - voice_last_us_ > voice_gap_us_)
            voice_gap_us_ = now - voice_last_us_;
        voice_last_us_ = now;
        ++voice_packets_;
        if (!voice_ready_) {
            if (voice_early_.size() < MAX_DECODE_PACKETS_IN_QUEUE)
                voice_early_.push_back(std::move(packet));
            else ++voice_dropped_;
        } else if (!audio_service_.PushPacketToDecodeQueue(std::move(packet))) {
            ++voice_dropped_;
        }
    });""")
replace(app,"    protocol_->OnAudioChannelClosed([this, &board]() {","""    protocol_->OnAudioChannelClosed([this, &board]() {
        ClearVoiceTts();""")
replace(app,"""            if (strcmp(state->valuestring, "start") == 0) {
                Schedule([this]() {
                    aborted_ = false;
                    SetDeviceState(kDeviceStateSpeaking);
                });
            } else if (strcmp(state->valuestring, "stop") == 0) {
                Schedule([this]() {
                    if (GetDeviceState() == kDeviceStateSpeaking) {
                        if (listening_mode_ == kListeningModeManualStop) {
                            SetDeviceState(kDeviceStateIdle);
                        } else {
                            SetDeviceState(kDeviceStateListening);
                        }
                    }
                });""","""            if (strcmp(state->valuestring, "start") == 0) {
                uint32_t generation;
                {
                    std::lock_guard<std::mutex> lock(voice_mutex_);
                    if (!voice_accepting_) {
                        ++voice_generation_;
                        voice_accepting_ = true;
                        voice_ready_ = false;
                        voice_early_.clear();
                        voice_packets_ = voice_dropped_ = 0;
                        voice_last_us_ = voice_gap_us_ = 0;
                    }
                    generation = voice_generation_;
                }
                Schedule([this, generation]() {
                    std::lock_guard<std::mutex> lock(voice_mutex_);
                    if (!voice_accepting_ || generation != voice_generation_) return;
                    voice_stop_us_ = 0;
                    if (voice_ready_) return;
                    aborted_ = false;
                    audio_service_.ResetDecoder();
                    audio_service_.ArmVoicePrefill();
                    SetDeviceState(kDeviceStateSpeaking);
                    if (GetDeviceState() != kDeviceStateSpeaking) {
                        voice_accepting_ = false;
                        voice_early_.clear();
                        return;
                    }
                    voice_ready_ = true;
                    for (auto& packet : voice_early_) {
                        if (!audio_service_.PushPacketToDecodeQueue(std::move(packet)))
                            ++voice_dropped_;
                    }
                    voice_early_.clear();
                });
            } else if (strcmp(state->valuestring, "stop") == 0) {
                uint32_t generation;
                {
                    std::lock_guard<std::mutex> lock(voice_mutex_);
                    generation = voice_generation_;
                }
                Schedule([this, generation]() {
                    std::lock_guard<std::mutex> lock(voice_mutex_);
                    if (voice_accepting_ && generation == voice_generation_ &&
                        GetDeviceState() == kDeviceStateSpeaking)
                        voice_stop_us_ = esp_timer_get_time();
                });""")
replace(app,"""                // Only AFE wake word can be detected in speaking mode
                audio_service_.EnableWakeWordDetection(audio_service_.IsAfeWakeWord());
            }
            audio_service_.ResetDecoder();
            break;
        case kDeviceStateNotifying:""","""                // Half-duplex: prevent speaker echo from self-interrupting.
                audio_service_.EnableWakeWordDetection(false);
            }
            // Reset is now performed before the first TTS packets enter.
            break;
        case kDeviceStateNotifying:""")
replace(app,"""void Application::AbortSpeaking(AbortReason reason) {
    ESP_LOGI(TAG, "Abort speaking");
    aborted_ = true;""","""void Application::ClearVoiceTts() {
    std::lock_guard<std::mutex> lock(voice_mutex_);
    ++voice_generation_;
    voice_accepting_ = voice_ready_ = false;
    voice_early_.clear();
}

void Application::FinishVoiceTts() {
    if (!voice_stop_us_) return;
    if (GetDeviceState() != kDeviceStateSpeaking) {
        voice_stop_us_ = 0;
        ClearVoiceTts();
        return;
    }
    {
        std::lock_guard<std::mutex> lock(voice_mutex_);
        if (!voice_accepting_) {
            voice_stop_us_ = 0;
            return;
        }
        const auto now = esp_timer_get_time();
        constexpr int64_t grace_us = 350000;
        if (now - voice_stop_us_ < grace_us ||
            (voice_last_us_ && now - voice_last_us_ < grace_us) ||
            !audio_service_.IsPlaybackIdle()) return;
        ESP_LOGI(TAG, "Voice TTS: packets=%lu dropped=%lu max_gap_ms=%lld",
                 (unsigned long)voice_packets_, (unsigned long)voice_dropped_,
                 (long long)(voice_gap_us_ / 1000));
        voice_accepting_ = voice_ready_ = false;
        voice_early_.clear();
        ++voice_generation_;
        voice_stop_us_ = 0;
    }
    SetDeviceState(listening_mode_ == kListeningModeManualStop ?
                   kDeviceStateIdle : kDeviceStateListening);
}

void Application::AbortSpeaking(AbortReason reason) {
    ESP_LOGI(TAG, "Abort speaking");
    ClearVoiceTts();
    audio_service_.ResetDecoder();
    aborted_ = true;""")
# 4 PCM frames, 60 compressed packets, one bounded initial prefill.
replace(ah,"#define MAX_PLAYBACK_TASKS_IN_QUEUE 2","#define MAX_PLAYBACK_TASKS_IN_QUEUE 4")
replace(ah,"#define MAX_DECODE_PACKETS_IN_QUEUE (1200 / OPUS_FRAME_DURATION_MS)","#define MAX_DECODE_PACKETS_IN_QUEUE (3600 / OPUS_FRAME_DURATION_MS)")
replace(ah,"    void ResetDecoder();","    void ResetDecoder();\n    void ArmVoicePrefill();")
replace(ah,"    bool output_in_flight_ = false;","    bool output_in_flight_ = false;\n    bool voice_prefill_ = false;")
replace(a,"this, 4, &audio_output_task_handle_);","this, 5, &audio_output_task_handle_);",count=2)
replace(a,"this, 2, &opus_codec_task_handle_);","this, 5, &opus_codec_task_handle_);")
replace(a,"""        auto task = std::move(audio_playback_queue_.front());
        audio_playback_queue_.pop_front();""","""        if (voice_prefill_) {
            const auto generation = playback_generation_;
            audio_queue_cv_.wait_for(lock, std::chrono::milliseconds(180),
                [this, generation]() {
                    return service_stopped_.load() || generation != playback_generation_ ||
                           audio_playback_queue_.size() >= 3;
                });
            if (service_stopped_.load()) break;
            if (generation != playback_generation_ || audio_playback_queue_.empty()) continue;
            voice_prefill_ = false;
        }
        auto task = std::move(audio_playback_queue_.front());
        audio_playback_queue_.pop_front();""")
replace(a,"void AudioService::ResetDecoder() {","""void AudioService::ArmVoicePrefill() {
    std::lock_guard<std::mutex> lock(audio_queue_mutex_);
    voice_prefill_ = true;
}

void AudioService::ResetDecoder() {""")
replace(a,"""        ++playback_generation_;
        std::unique_lock<std::mutex> decoder_lock(decoder_mutex_);""","""        ++playback_generation_;
        voice_prefill_ = false;
        std::unique_lock<std::mutex> decoder_lock(decoder_mutex_);""")
for path,source in files.items():
    (root/path).write_text(source,encoding="utf-8")
print("Voice-only patch applied; original M5Stack binding/OTA unchanged")
