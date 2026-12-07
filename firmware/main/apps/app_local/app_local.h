#pragma once
#include <mooncake.h>
#include <lvgl.h>
class AppLocal : public mooncake::AppAbility {
public:
    AppLocal();
    void onCreate() override {}
    void onOpen() override;
    void onRunning() override;
    void onClose() override;
private:
    lv_obj_t* root=nullptr;
    lv_obj_t* label=nullptr;
    uint32_t last=0;
};
