#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "panel_portal_status.h"
#include "panel_portal_form.h"

#ifdef __cplusplus
extern "C" {
#endif

/* JSON setup API shared with EasyIot boards, so the OnOfre apps can reuse
 * their access-point setup flow (GET /api/info, GET /api/scan,
 * POST /api/wifi, GET /api/wifi/status). */

enum {
    PANEL_PORTAL_JSON_MAX = 512,
    /* https://cloudio.bhonofre.pt/painel#s=<ssid>&c=<code>, percent-encoded. */
    PANEL_PORTAL_QR_PAYLOAD_MAX = 160,
};

typedef enum {
    PANEL_PORTAL_JSON_OK = 0,
    PANEL_PORTAL_JSON_INVALID_BODY,
    PANEL_PORTAL_JSON_INVALID_SSID,
    PANEL_PORTAL_JSON_INVALID_PASSWORD,
} panel_portal_json_result_t;

/* Parses {"ssid":"...","password":"..."}. Extra fields (name, template) sent
 * by the apps to boards are ignored. An empty or absent password means an
 * open network; otherwise WPA rules apply (8..63 characters, or 64 hex). */
panel_portal_json_result_t panel_portal_parse_json(
    const char *body, size_t length, panel_portal_credentials_t *credentials);

/* Error code returned to the app in {"error":"..."} for a 400 answer. */
const char *panel_portal_json_error_code(panel_portal_json_result_t result);

/* Wi-Fi state string the apps already understand from boards. */
const char *panel_portal_api_state(panel_portal_status_t status);

/* Builds the deep link shown as a QR code on the panel. Returns false when
 * either value is missing or the result would not fit. */
bool panel_portal_build_qr_payload(const char *ssid, const char *code,
                                   char *output, size_t output_size);

/* Escapes a value for inclusion inside a JSON string literal. */
bool panel_portal_json_escape(const char *input, char *output,
                              size_t output_size);

#ifdef __cplusplus
}
#endif
