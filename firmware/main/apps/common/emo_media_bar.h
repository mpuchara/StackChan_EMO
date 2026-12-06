#pragma once
#include <cstdint>
#include <functional>
namespace emo_media_bar {
inline constexpr int height=38;
void create(uint32_t secondary,uint32_t primary,std::function<void()> home);
void update();
void destroy();
}
