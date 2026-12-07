// SPDX-License-Identifier: MIT
#pragma once
#include <string>
namespace emo_local {
void start(bool force_setup);
void update();
void stop();
bool setup_mode();
std::string screen_text();
}
