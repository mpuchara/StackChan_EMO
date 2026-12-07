/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
#include <smooth_ui_toolkit.hpp>
#include <uitk/short_namespace.hpp>
#include <mooncake_log.h>
#include <mooncake.h>
#include <apps/apps.h>
#include <hal/hal.h>
#include <hal/hal_toggles.h>
#include <apps/common/emo_local.h>
#include <wifi_manager.h>

using namespace mooncake;
using namespace smooth_ui_toolkit;

extern "C" void app_main(void)
{
    // Setup logger
    mclog::set_level(mclog::level_info);
    mclog::set_time_format(mclog::time_format_unix_milliseconds);

    // HAL init
    GetHAL().init();

    // Setup ui hal
    ui_hal::on_delay([](uint32_t ms) { GetHAL().delay(ms); });
    ui_hal::on_get_tick([]() { return GetHAL().millis(); });

    // EMO starts the launcher so local provisioning never depends on cloud binding.
    const bool forced_setup = GetHAL().consumeAppSetupRequest();
    bool auto_ai = !forced_setup && GetHAL().getWarmRebootTarget()<0 && GetHAL().getXiaozhiConfig().startAiAgentOnBoot;
    emo_local::start(forced_setup);
    const bool skip_mooncake = false;

    if (!skip_mooncake) {
        // Install apps
        GetMooncake().installApp(std::make_unique<AppLauncher>());
        hal_toggles::register_app_id(hal_toggles::App::AiAgent,
                                     GetMooncake().installApp(std::make_unique<AppAiAgent>()));
        hal_toggles::register_app_id(hal_toggles::App::Avatar, GetMooncake().installApp(std::make_unique<AppAvatar>()));
        hal_toggles::register_app_id(hal_toggles::App::EspnowRemote,
                                     GetMooncake().installApp(std::make_unique<AppEspnowControl>()));
        hal_toggles::register_app_id(hal_toggles::App::AppCenter,
                                     GetMooncake().installApp(std::make_unique<AppAppCenter>()));
        hal_toggles::register_app_id(hal_toggles::App::Ezdata, GetMooncake().installApp(std::make_unique<AppEzdata>()));
        hal_toggles::register_app_id(hal_toggles::App::Dance, GetMooncake().installApp(std::make_unique<AppDance>()));
        GetMooncake().installApp(std::make_unique<AppSetup>());
        // Add new apps after the original list; preserve stock app indices.
        GetMooncake().installApp(std::make_unique<AppMusicPlayer>());
        GetMooncake().installApp(std::make_unique<AppGemini>());
        GetMooncake().installApp(std::make_unique<AppLocal>());

        // Main loop
        while (1) {
            GetHAL().feedTheDog();
            GetHAL().updateHeapStatusLog();

            emo_local::update();
            GetMooncake().update();

            if(auto_ai && emo_local::setup_mode()) auto_ai=false;
            if(auto_ai && WifiManager::GetInstance().IsConnected()) {auto_ai=false;GetHAL().requestXiaozhiStart();}
            if (GetHAL().isXiaozhiStartRequested()) {
                break;
            }
        }

        // Native AI owns its own network lifetime. Do not expose a stale local API.
        emo_local::stop();
        // Uninstall all apps and destroy mooncake
        GetMooncake().uninstallAllApps();
        DestroyMooncake();
    }

    // Start xiaozhi, never returns
    GetHAL().startXiaozhi();
}
