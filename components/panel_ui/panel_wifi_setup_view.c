#include "panel_wifi_setup_view.h"

#include <stdio.h>
#include <string.h>

#include "esp_app_desc.h"
#include "panel_storage.h"
#include "panel_theme.h"
#include "panel_ui_widgets.h"

enum {
    SCREEN_WIDTH = 480,
    PAGE_MARGIN = 16,
    PAGE_WIDTH = 448,
    QR_TOP = 116,
    QR_FRAME = 212,
    QR_SIZE = 196,
    QR_TEXT_X = 244,
    QR_TEXT_WIDTH = 220,
};

static lv_obj_t *label(lv_obj_t *parent, const char *text,
                       const lv_font_t *font, panel_color_t color)
{
    return panel_widget_label(parent, text, font, color);
}

static lv_obj_t *button(lv_obj_t *parent, const char *text, lv_coord_t y,
                        panel_color_t color, lv_event_cb_t callback)
{
    lv_obj_t *value = lv_btn_create(parent);
    lv_obj_set_pos(value, PAGE_MARGIN, y);
    lv_obj_set_size(value, PAGE_WIDTH, 58);
    panel_widget_style_button(value, color);
    lv_obj_add_event_cb(value, callback, LV_EVENT_CLICKED, NULL);
    lv_obj_t *caption = label(value, text, panel_theme_font_body(), color);
    lv_obj_center(caption);
    return value;
}

static lv_obj_t *primary_button(lv_obj_t *parent, const char *text,
                                lv_coord_t y, lv_event_cb_t callback)
{
    lv_obj_t *value = lv_btn_create(parent);
    lv_obj_set_pos(value, PAGE_MARGIN, y);
    lv_obj_set_size(value, PAGE_WIDTH, 58);
    panel_widget_style_primary_button(value);
    lv_obj_add_event_cb(value, callback, LV_EVENT_CLICKED, NULL);
    lv_obj_t *caption = label(value, text, panel_theme_font_body(),
                              PANEL_COLOR_BACKGROUND);
    lv_obj_center(caption);
    return value;
}

static void header(lv_obj_t *screen, bool show_back,
                   lv_event_cb_t back_callback,
                   panel_wifi_setup_handles_t *handles)
{
    panel_theme_apply_screen(screen);
    panel_widget_header(screen, show_back, back_callback, "WI-FI",
                        PANEL_COLOR_INFO, false, NULL, NULL,
                        &handles->status_badge);
    /* The shared header owns vertical alignment for every connection state. */
}

static lv_obj_t *status(lv_obj_t *screen, const char *text, lv_coord_t y)
{
    lv_obj_t *value = label(screen, text, panel_theme_font_caption(),
                            PANEL_COLOR_MUTED);
    lv_obj_set_pos(value, 22, y);
    lv_obj_set_width(value, 436);
    lv_obj_set_style_text_align(value, LV_TEXT_ALIGN_CENTER, 0);
    return value;
}

static lv_obj_t *input(lv_obj_t *screen, const char *placeholder,
                       lv_coord_t y, size_t max_length,
                       lv_event_cb_t callback)
{
    lv_obj_t *value = lv_textarea_create(screen);
    lv_obj_set_pos(value, 22, y);
    lv_obj_set_size(value, 436, 50);
    lv_textarea_set_one_line(value, true);
    lv_textarea_set_max_length(value, max_length);
    lv_textarea_set_placeholder_text(value, placeholder);
    panel_theme_style_field(value);
    lv_obj_add_flag(value,
                    LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_CLICK_FOCUSABLE);
    lv_obj_set_ext_click_area(value, 8);
    lv_obj_add_event_cb(value, callback, LV_EVENT_PRESSED, NULL);
    return value;
}

static lv_obj_t *keyboard(lv_obj_t *screen, lv_obj_t *textarea,
                          lv_event_cb_t callback)
{
    lv_obj_t *value = lv_keyboard_create(screen);
    lv_obj_set_size(value, SCREEN_WIDTH, 212);
    lv_obj_align(value, LV_ALIGN_BOTTOM_MID, 0, 0);
    panel_theme_style_keyboard(value);
    lv_keyboard_set_mode(value, LV_KEYBOARD_MODE_TEXT_LOWER);
    lv_keyboard_set_textarea(value, textarea);
    lv_keyboard_set_popovers(value, true);
    lv_obj_add_event_cb(value, callback, LV_EVENT_READY, NULL);
    lv_obj_add_event_cb(value, callback, LV_EVENT_CANCEL, NULL);
    lv_obj_add_flag(value, LV_OBJ_FLAG_HIDDEN);
    return value;
}

void panel_wifi_setup_view_create_methods(
    bool show_back, lv_event_cb_t back_callback,
    lv_event_cb_t app_callback, lv_event_cb_t scan_callback,
    lv_event_cb_t manual_callback, lv_event_cb_t forget_callback,
    panel_wifi_setup_handles_t *handles)
{
    lv_obj_t *screen = lv_scr_act();
    header(screen, show_back, back_callback, handles);
    panel_widget_page_heading(screen, LV_SYMBOL_WIFI "  NETWORK SETUP",
                              "Choose how to connect this panel");
    primary_button(screen, LV_SYMBOL_IMAGE "  SET UP WITH THE APP", 120,
                   app_callback);
    button(screen, LV_SYMBOL_REFRESH "  SCAN NETWORKS", 186,
           PANEL_COLOR_BRAND, scan_callback);
    button(screen, LV_SYMBOL_EDIT "  ENTER MANUALLY", 252,
           PANEL_COLOR_INFO, manual_callback);
    handles->forget = button(screen, LV_SYMBOL_TRASH "  FORGET THIS NETWORK",
                             318, PANEL_COLOR_ERROR, forget_callback);
    handles->status = status(screen,
        "Saved credentials reconnect automatically after startup", 390);
    char version_text[48];
    snprintf(version_text, sizeof(version_text), "FW v%s",
             esp_app_get_description()->version);
    status(screen, version_text, 418);
    panel_widget_footer_hint(screen,
        "Local setup - Wi-Fi passwords are never written to logs");
}

static lv_obj_t *qr_step(lv_obj_t *screen, const char *number,
                         const char *text, lv_coord_t y)
{
    lv_obj_t *badge = lv_obj_create(screen);
    lv_obj_remove_style_all(badge);
    lv_obj_set_pos(badge, QR_TEXT_X, y);
    lv_obj_set_size(badge, 22, 22);
    lv_obj_set_style_radius(badge, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(badge, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(badge,
                              panel_theme_color(PANEL_COLOR_ON_SURFACE), 0);
    lv_obj_clear_flag(badge, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *digit = label(badge, number, panel_theme_font_caption(),
                            PANEL_COLOR_BRAND);
    lv_obj_center(digit);
    lv_obj_t *value = label(screen, text, panel_theme_font_caption(),
                            PANEL_COLOR_TEXT);
    lv_obj_set_pos(value, QR_TEXT_X + 30, y + 2);
    lv_obj_set_width(value, QR_TEXT_WIDTH - 30);
    lv_label_set_long_mode(value, LV_LABEL_LONG_WRAP);
    return value;
}

void panel_wifi_setup_view_create_qr(
    bool show_back, const char *qr_payload, const char *portal_ssid,
    const char *portal_code, lv_event_cb_t back_callback,
    lv_event_cb_t show_qr_callback, lv_event_cb_t on_screen_callback,
    panel_wifi_setup_handles_t *handles)
{
    lv_obj_t *screen = lv_scr_act();
    header(screen, show_back, back_callback, handles);
    panel_widget_page_heading(screen, LV_SYMBOL_WIFI "  CONNECT TO WI-FI",
                              "Scan with your phone camera");
    const bool ready = qr_payload && qr_payload[0] && portal_ssid &&
                       portal_ssid[0] && portal_code && portal_code[0];

    /* The code is always dark on white, whatever the theme: phone cameras
     * read that reliably, and the white frame is the required quiet zone. */
    lv_obj_t *frame = lv_obj_create(screen);
    lv_obj_remove_style_all(frame);
    lv_obj_set_pos(frame, PAGE_MARGIN, QR_TOP);
    lv_obj_set_size(frame, QR_FRAME, QR_FRAME);
    lv_obj_set_style_radius(frame, 10, 0);
    lv_obj_clear_flag(frame, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    if (ready) {
        lv_obj_set_style_bg_opa(frame, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(frame, lv_color_white(), 0);
        lv_obj_t *code = lv_qrcode_create(frame, QR_SIZE, lv_color_black(),
                                          lv_color_white());
        if (code &&
            lv_qrcode_update(code, qr_payload, strlen(qr_payload)) ==
                LV_RES_OK) {
            lv_obj_center(code);
        } else if (code) {
            lv_obj_del(code);
        }

        qr_step(screen, "1", "Open the phone camera and point it at the code",
                QR_TOP + 2);
        qr_step(screen, "2", "The OnOfre app opens and sends your home Wi-Fi",
                QR_TOP + 56);
        qr_step(screen, "3", "This screen moves on by itself", QR_TOP + 110);

        char fallback[96];
        snprintf(fallback, sizeof(fallback),
                 "No app? Join %s\ncode %s - open 192.168.4.1",
                 portal_ssid, portal_code);
        lv_obj_t *no_app = label(screen, fallback, panel_theme_font_caption(),
                                 PANEL_COLOR_MUTED);
        lv_obj_set_pos(no_app, QR_TEXT_X, QR_TOP + 150);
        lv_obj_set_width(no_app, QR_TEXT_WIDTH);
        lv_label_set_long_mode(no_app, LV_LABEL_LONG_WRAP);
    } else {
        lv_obj_set_style_border_width(frame, 1, 0);
        lv_obj_set_style_border_color(frame,
                                      panel_theme_color(PANEL_COLOR_HOVER), 0);
        lv_obj_t *title = label(frame, "QR not shown", panel_theme_font_body(),
                                PANEL_COLOR_WARNING);
        lv_obj_align(title, LV_ALIGN_CENTER, 0, -26);
        lv_obj_t *body = label(frame,
                               "The phone setup network is off.\n"
                               "It closes after 10 minutes.",
                               panel_theme_font_caption(), PANEL_COLOR_MUTED);
        lv_obj_set_width(body, QR_FRAME - 24);
        lv_obj_set_style_text_align(body, LV_TEXT_ALIGN_CENTER, 0);
        lv_label_set_long_mode(body, LV_LABEL_LONG_WRAP);
        lv_obj_align(body, LV_ALIGN_CENTER, 0, 18);

        lv_obj_t *hint = label(screen,
                               "Tap SHOW QR so the OnOfre app can send your "
                               "home Wi-Fi. Each QR uses a new code.",
                               panel_theme_font_caption(), PANEL_COLOR_TEXT);
        lv_obj_set_pos(hint, QR_TEXT_X, QR_TOP + 4);
        lv_obj_set_width(hint, QR_TEXT_WIDTH);
        lv_label_set_long_mode(hint, LV_LABEL_LONG_WRAP);

        lv_obj_t *show = lv_btn_create(screen);
        lv_obj_set_pos(show, QR_TEXT_X, QR_TOP + QR_FRAME - 58);
        lv_obj_set_size(show, QR_TEXT_WIDTH, 58);
        panel_widget_style_primary_button(show);
        lv_obj_add_event_cb(show, show_qr_callback, LV_EVENT_CLICKED, NULL);
        lv_obj_t *caption = label(show, LV_SYMBOL_IMAGE "  SHOW QR",
                                  panel_theme_font_body(),
                                  PANEL_COLOR_BACKGROUND);
        lv_obj_center(caption);
        handles->connect = show;
    }

    handles->status = status(screen, ready ? "Waiting for the phone" : "",
                             QR_TOP + QR_FRAME + 10);
    button(screen, LV_SYMBOL_KEYBOARD "  SET UP ON SCREEN",
           QR_TOP + QR_FRAME + 40, PANEL_COLOR_INFO, on_screen_callback);
    panel_widget_footer_hint(screen, ready
        ? "Code valid for 10 min - new code each time"
        : "The touchscreen keyboard always works");
}

void panel_wifi_setup_view_create_scan(
    lv_event_cb_t back_callback, lv_event_cb_t rescan_callback,
    lv_event_cb_t select_callback, lv_event_cb_t dropdown_callback,
    panel_wifi_setup_handles_t *handles)
{
    lv_obj_t *screen = lv_scr_act();
    header(screen, true, back_callback, handles);
    panel_widget_page_heading(screen, LV_SYMBOL_REFRESH "  AVAILABLE NETWORKS",
                              "Select a Wi-Fi network detected nearby");
    handles->network_dropdown = lv_dropdown_create(screen);
    lv_obj_set_pos(handles->network_dropdown, PAGE_MARGIN, 132);
    lv_obj_set_size(handles->network_dropdown, 322, 54);
    lv_dropdown_set_options(handles->network_dropdown, "Scanning...");
    panel_theme_style_field(handles->network_dropdown);
    lv_obj_add_event_cb(handles->network_dropdown, dropdown_callback,
                        LV_EVENT_VALUE_CHANGED, NULL);

    lv_obj_t *rescan = lv_btn_create(screen);
    lv_obj_set_pos(rescan, 350, 132);
    lv_obj_set_size(rescan, 114, 54);
    panel_widget_style_button(rescan, PANEL_COLOR_INFO);
    lv_obj_add_event_cb(rescan, rescan_callback, LV_EVENT_CLICKED, NULL);
    lv_obj_t *rescan_text = label(rescan, "RESCAN",
                                  panel_theme_font_caption(), PANEL_COLOR_INFO);
    lv_obj_center(rescan_text);
    handles->status = status(screen, "Searching for networks", 208);
    handles->connect = primary_button(screen, "USE SELECTED NETWORK", 250,
                                      select_callback);
    lv_obj_add_state(handles->connect, LV_STATE_DISABLED);
    panel_widget_footer_hint(screen,
        "Hidden networks can be entered through Manual setup");
}

void panel_wifi_setup_view_create_credentials(
    const char *ssid, lv_event_cb_t back_callback,
    lv_event_cb_t connect_callback, lv_event_cb_t input_callback,
    lv_event_cb_t keyboard_callback, panel_wifi_setup_handles_t *handles)
{
    lv_obj_t *screen = lv_scr_act();
    header(screen, true, back_callback, handles);
    panel_widget_page_heading(screen, LV_SYMBOL_EDIT "  NETWORK LOGIN",
                              "Enter the local Wi-Fi credentials");
    handles->ssid = input(screen, "Network name (SSID)", 132,
                          PANEL_WIFI_SSID_MAX_LEN, input_callback);
    if (ssid && ssid[0]) lv_textarea_set_text(handles->ssid, ssid);
    handles->password = input(screen, "Wi-Fi password", 196,
                              PANEL_WIFI_PASSWORD_MAX_LEN, input_callback);
    lv_textarea_set_password_mode(handles->password, true);
    lv_textarea_set_password_show_time(handles->password, 700);
    handles->status = status(screen, "Password is stored only after connection",
                             262);
    handles->connect = primary_button(screen, "CONNECT", 302,
                                      connect_callback);
    handles->keyboard = keyboard(screen, handles->password,
                                 keyboard_callback);
}

void panel_wifi_setup_view_create_progress(
    const char *ssid, lv_event_cb_t change_callback,
    panel_wifi_setup_handles_t *handles)
{
    lv_obj_t *screen = lv_scr_act();
    header(screen, false, NULL, handles);
    panel_widget_page_heading(screen, LV_SYMBOL_WIFI "  CONNECTING",
                              "The dashboard remains local to this network");
    lv_obj_t *network = label(screen, ssid && ssid[0] ? ssid : "Saved network",
                              &lv_font_montserrat_20, PANEL_COLOR_TEXT);
    lv_obj_set_pos(network, 22, 154);
    lv_obj_set_width(network, 436);
    lv_label_set_long_mode(network, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_align(network, LV_TEXT_ALIGN_CENTER, 0);
    handles->status = status(screen, "Waiting for an IP address", 202);
    handles->connect = button(screen, "CHANGE NETWORK", 270,
                              PANEL_COLOR_INFO, change_callback);
    panel_widget_footer_hint(screen,
        "Automatic retry continues until you choose another network");
}
