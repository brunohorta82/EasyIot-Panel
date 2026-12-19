#pragma once

#include "lvgl.h"

typedef struct {
    lv_obj_t *status_badge;
    lv_obj_t *status;
    lv_obj_t *network_dropdown;
    lv_obj_t *ssid;
    lv_obj_t *password;
    lv_obj_t *connect;
    lv_obj_t *forget;
    lv_obj_t *keyboard;
} panel_wifi_setup_handles_t;

void panel_wifi_setup_view_create_methods(
    bool show_back, lv_event_cb_t back_callback,
    lv_event_cb_t app_callback, lv_event_cb_t scan_callback,
    lv_event_cb_t manual_callback, lv_event_cb_t forget_callback,
    panel_wifi_setup_handles_t *handles);
/* qr_payload empty or NULL: the setup AP is off; offers SHOW QR instead. */
void panel_wifi_setup_view_create_qr(
    bool show_back, const char *qr_payload, const char *portal_ssid,
    const char *portal_code, lv_event_cb_t back_callback,
    lv_event_cb_t show_qr_callback, lv_event_cb_t on_screen_callback,
    panel_wifi_setup_handles_t *handles);
void panel_wifi_setup_view_create_scan(
    lv_event_cb_t back_callback, lv_event_cb_t rescan_callback,
    lv_event_cb_t select_callback, lv_event_cb_t dropdown_callback,
    panel_wifi_setup_handles_t *handles);
void panel_wifi_setup_view_create_credentials(
    const char *ssid, lv_event_cb_t back_callback,
    lv_event_cb_t connect_callback, lv_event_cb_t input_callback,
    lv_event_cb_t keyboard_callback, panel_wifi_setup_handles_t *handles);
void panel_wifi_setup_view_create_progress(
    const char *ssid, lv_event_cb_t change_callback,
    panel_wifi_setup_handles_t *handles);
