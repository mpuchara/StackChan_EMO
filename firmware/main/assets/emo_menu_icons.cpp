// SPDX-License-Identifier: MIT
// Original EMO launcher artwork, generated as native RGB565 pixels.
#include "emo_menu_icons.h"
#include <array>
#include <cstdint>

namespace {
constexpr int N = 144;
constexpr int abs_i(int a) { return a < 0 ? -a : a; }
constexpr bool disk(int x,int y,int cx,int cy,int r) {
    return (x-cx)*(x-cx)+(y-cy)*(y-cy)<=r*r;
}
constexpr bool rect(int x,int y,int l,int t,int r,int b) {
    return x>=l && x<=r && y>=t && y<=b;
}
constexpr bool rounded(int x,int y,int l,int t,int r,int b,int radius) {
    return rect(x,y,l+radius,t,r-radius,b) || rect(x,y,l,t+radius,r,b-radius)
        || disk(x,y,l+radius,t+radius,radius) || disk(x,y,r-radius,t+radius,radius)
        || disk(x,y,l+radius,b-radius,radius) || disk(x,y,r-radius,b-radius,radius);
}
constexpr uint16_t rgb565(uint32_t c) {
    return uint16_t(((c>>19)&31)<<11 | ((c>>10)&63)<<5 | ((c>>3)&31));
}
constexpr uint32_t music_pixel(int x,int y) {
    uint32_t c=0xff4d6d;
    if (disk(x,y,72,74,63)) c=0xb62250;
    if (disk(x,y,72,69,61)) c=0x311a3d;
    if (disk(x,y,72,67,56)) c=0x482446;
    // White antenna, retro radio and speaker grille.
    if (x>=34 && x<=104 && abs_i(y-(45-(x-34)*25/70))<=2) c=0xfce9f0;
    if (disk(x,y,104,20,4)) c=0xfce9f0;
    if (rounded(x,y,25,48,119,108,11)) c=0xfce9f0;
    if (rounded(x,y,30,53,114,103,7)) c=0xe85a7b;
    if (rounded(x,y,36,60,78,79,4)) c=0x261d39;
    if (rect(x,y,41,69,72,70)) c=0xffb5c6;
    if (rect(x,y,56,64,58,75)) c=0xffffff;
    if (disk(x,y,98,78,13)) c=0x321f40;
    if (disk(x,y,98,78,8)) c=0xfce9f0;
    if (disk(x,y,98,78,3)) c=0xa62b55;
    for (int i=0;i<3;i++) if (rect(x,y,39,86+i*5,75,87+i*5)) c=0x5c294a;
    return c;
}
constexpr uint32_t gemini_pixel(int x,int y) {
    uint32_t c=0x9b5de5;
    if (disk(x,y,72,74,63)) c=0x613ab1;
    if (disk(x,y,72,69,61)) c=0x202c67;
    if (disk(x,y,72,68,56)) c=0x28387b;
    // Four-point luminous AI star: tapered curved arms and satellite sparkle.
    int dx=abs_i(x-68),dy=abs_i(y-68);
    if (dx+dy<=51 && dx*dy<=270) {
        c=y<50?0xe9faff:(x<68?0x97e3ff:(y>85?0xe2c4ff:0xffffff));
    }
    int sx=abs_i(x-108),sy=abs_i(y-36);
    if (sx+sy<=14 && sx*sy<=19) c=0xffffff;
    return c;
}
constexpr uint32_t local_pixel(int x,int y) {
    uint32_t c=0x70d7c8;
    if(disk(x,y,72,74,63)) c=0x287f82;
    if(disk(x,y,72,69,61)) c=0x163d50;
    int dx=x-72,dy=y-101,rr=dx*dx+dy*dy;
    if(dy<0 && abs_i(dx)<-dy && ((rr>=49*49&&rr<=55*55)||(rr>=32*32&&rr<=38*38)||(rr>=15*15&&rr<=21*21)))c=0xd4fff5;
    if(disk(x,y,72,101,6))c=0xd4fff5;
    return c;
}
template<int Mode> constexpr auto pixels() {
    std::array<uint16_t,N*N> result{};
    for(int y=0;y<N;y++) for(int x=0;x<N;x++)
        result[y*N+x]=rgb565(Mode==1?music_pixel(x,y):(Mode==0?gemini_pixel(x,y):local_pixel(x,y)));
    return result;
}
alignas(4) constexpr auto music_data=pixels<1>();
alignas(4) constexpr auto gemini_data=pixels<0>();
alignas(4) constexpr auto local_data=pixels<2>();
lv_image_dsc_t descriptor(const uint16_t* data) {
    lv_image_dsc_t image{};
    image.header.magic=LV_IMAGE_HEADER_MAGIC;
    image.header.cf=LV_COLOR_FORMAT_RGB565;
    image.header.w=N;
    image.header.h=N;
    image.header.stride=N*2;
    image.data_size=N*N*2;
    image.data=reinterpret_cast<const uint8_t*>(data);
    return image;
}
}
namespace emo_menu_icons {
const lv_image_dsc_t& music() { static const auto d=descriptor(music_data.data()); return d; }
const lv_image_dsc_t& gemini() { static const auto d=descriptor(gemini_data.data()); return d; }
const lv_image_dsc_t& local() { static const auto d=descriptor(local_data.data()); return d; }
}
