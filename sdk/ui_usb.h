// Include in exactly one Pico translation unit, after tusb.h. The adapter
// owns one TinyUSB HID slot and never calls application code inside USB.
#pragma once
#include "ui_mouse.h"
static uiMouse *uiHost;
static bool uiStartUSB(uiMouse *m){
    uiHost=m;if(tuh_init(0))return true;
    uiHost=NULL;return false;
}
static void uiStopUSB(void){
    if(uiHost){tuh_deinit(0);uiHost=NULL;}
}
static void uiPollUSB(void){if(uiHost)tuh_task_ext(0,false);}
void tuh_hid_mount_cb(uint8_t d,uint8_t i,const uint8_t *desc,uint16_t n){
    if(!uiHost||tuh_hid_interface_protocol(d,i)!=HID_ITF_PROTOCOL_MOUSE)return;
    uiHost->connected=true;uiHost->wheel=false;
    uiPost(uiHost,UIEVT_MOUSEMOVE,0);
    if(desc&&uiWheelDescriptor(desc,n)&&tuh_hid_set_protocol(d,i,HID_PROTOCOL_REPORT))return;
    tuh_hid_receive_report(d,i);
}
void tuh_hid_set_protocol_complete_cb(uint8_t d,uint8_t i,uint8_t protocol){
    if(uiHost&&uiHost->connected){
        uiHost->wheel=protocol==HID_PROTOCOL_REPORT;tuh_hid_receive_report(d,i);
    }
}
void tuh_hid_umount_cb(uint8_t d,uint8_t i){
    (void)d;(void)i;if(uiHost)uiDisconnect(uiHost);
}
void tuh_hid_report_received_cb(uint8_t d,uint8_t i,const uint8_t *b,uint16_t n){
    if(uiHost&&uiHost->connected){uiUSBReport(uiHost,b,n);tuh_hid_receive_report(d,i);}
}
