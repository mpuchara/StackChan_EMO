// SPDX-License-Identifier: MIT
#pragma once
#include <string>
namespace emo_local {
void start(bool force_setup);
void update();
void stop();
bool setup_mode();
bool take_avatar_request();
void set_avatar_active(bool active);
std::string screen_text();
}
