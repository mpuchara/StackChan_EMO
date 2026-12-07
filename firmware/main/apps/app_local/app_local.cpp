// SPDX-License-Identifier: MIT
#include "app_local.h"
#include <hal/hal.h>
#include <assets/emo_menu_icons.h>
#include <apps/common/emo_local.h>
#include <stackchan/stackchan.h>
AppLocal::AppLocal(){
    setAppInfo().name="LOCAL";
    setAppInfo().icon=(void*)&emo_menu_icons::local();
    static uint32_t theme=0x70D7C8;setAppInfo().userData=(void*)&theme;
}
void AppLocal::onOpen(){
    LvglLockGuard lock;
    root=lv_obj_create(lv_screen_active());lv_obj_set_size(root,320,240);lv_obj_center(root);
    lv_obj_set_style_bg_color(root,lv_color_hex(0x102C38),0);lv_obj_set_style_border_width(root,0,0);lv_obj_set_style_radius(root,0,0);
    lv_obj_remove_flag(root,LV_OBJ_FLAG_SCROLLABLE);
    label=lv_label_create(root);lv_obj_set_width(label,292);lv_obj_align(label,LV_ALIGN_TOP_MID,0,12);
    lv_obj_set_style_text_font(label,&lv_font_montserrat_16,0);lv_obj_set_style_text_color(label,lv_color_white(),0);lv_obj_set_style_text_align(label,LV_TEXT_ALIGN_CENTER,0);
    lv_label_set_long_mode(label,LV_LABEL_LONG_WRAP);lv_label_set_text(label,emo_local::screen_text().c_str());
    auto* btn=lv_button_create(root);lv_obj_set_size(btn,122,38);lv_obj_align(btn,LV_ALIGN_BOTTOM_MID,0,-5);
    auto* l=lv_label_create(btn);lv_label_set_text(l,"HOME");lv_obj_center(l);
    lv_obj_add_event_cb(btn,[](lv_event_t* e){static_cast<AppLocal*>(lv_event_get_user_data(e))->close();},LV_EVENT_CLICKED,this);
    last=0;
}
void AppLocal::onRunning(){
    LvglLockGuard lock;
    if(label&&GetHAL().millis()-last>=750){last=GetHAL().millis();lv_label_set_text(label,emo_local::screen_text().c_str());}
    GetStackChan().update();
}
void AppLocal::onClose(){LvglLockGuard lock;if(root)lv_obj_delete(root);root=nullptr;label=nullptr;}
