#pragma once

#ifdef __cplusplus
extern "C" {
#endif

/* Result of the last setup request, reported to the browser page and to the
 * phone app (GET /api/wifi/status). */
typedef enum {
    PANEL_PORTAL_READY = 0,
    PANEL_PORTAL_CONNECTING,
    PANEL_PORTAL_AUTH_FAILED,
    PANEL_PORTAL_CONNECT_FAILED,
    /* The requested network was joined; the AP stays up briefly so the phone
     * app can read this result before the panel closes it. */
    PANEL_PORTAL_CONNECTED,
    PANEL_PORTAL_NO_AP,
} panel_portal_status_t;

#ifdef __cplusplus
}
#endif
