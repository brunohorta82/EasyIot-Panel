#include "panel_portal_api.h"

#include <stdio.h>
#include <string.h>

#include "cJSON.h"

/* Custom scheme already registered by both OnOfre apps (like onofre://qr-login),
 * so the phone camera opens the app directly. An https link would open the
 * browser unless its path is declared as a Universal Link / App Link. */
static const char QR_PREFIX[] = "onofre://painel?s=";

static bool is_hex(char value)
{
    return (value >= '0' && value <= '9') || (value >= 'a' && value <= 'f') ||
           (value >= 'A' && value <= 'F');
}

static bool printable(const char *value)
{
    for (const unsigned char *byte = (const unsigned char *)value; *byte;
         ++byte) {
        /* Control bytes are never valid in an SSID or passphrase sent by the
         * apps and would make later logging/escaping ambiguous. */
        if (*byte < 0x20 || *byte == 0x7f) return false;
    }
    return true;
}

static bool password_valid(const char *password)
{
    const size_t length = strlen(password);
    if (length == 0) return true;
    if (length >= 8 && length <= 63) return true;
    if (length != 64) return false;
    for (size_t index = 0; index < length; ++index)
        if (!is_hex(password[index])) return false;
    return true;
}

panel_portal_json_result_t panel_portal_parse_json(
    const char *body, size_t length, panel_portal_credentials_t *credentials)
{
    if (!credentials) return PANEL_PORTAL_JSON_INVALID_BODY;
    panel_portal_clear_credentials(credentials);
    if (!body || length == 0 || length > PANEL_PORTAL_JSON_MAX)
        return PANEL_PORTAL_JSON_INVALID_BODY;

    cJSON *root = cJSON_ParseWithLength(body, length);
    if (!cJSON_IsObject(root)) {
        cJSON_Delete(root);
        return PANEL_PORTAL_JSON_INVALID_BODY;
    }

    panel_portal_json_result_t result = PANEL_PORTAL_JSON_OK;
    const cJSON *ssid = cJSON_GetObjectItemCaseSensitive(root, "ssid");
    const cJSON *password =
        cJSON_GetObjectItemCaseSensitive(root, "password");
    if (!cJSON_IsString(ssid) || !ssid->valuestring ||
        ssid->valuestring[0] == '\0' ||
        strlen(ssid->valuestring) > PANEL_PORTAL_SSID_MAX ||
        !printable(ssid->valuestring)) {
        result = PANEL_PORTAL_JSON_INVALID_SSID;
    } else if (password && !cJSON_IsNull(password) &&
               (!cJSON_IsString(password) || !password->valuestring ||
                strlen(password->valuestring) > PANEL_PORTAL_PASSWORD_MAX ||
                !printable(password->valuestring) ||
                !password_valid(password->valuestring))) {
        result = PANEL_PORTAL_JSON_INVALID_PASSWORD;
    } else {
        strlcpy(credentials->ssid, ssid->valuestring,
                sizeof(credentials->ssid));
        if (cJSON_IsString(password) && password->valuestring)
            strlcpy(credentials->password, password->valuestring,
                    sizeof(credentials->password));
    }

    /* cJSON copied the password into heap strings; wipe them before freeing. */
    if (cJSON_IsString(password) && password->valuestring) {
        volatile char *bytes = password->valuestring;
        for (size_t index = 0; bytes[index]; ++index) bytes[index] = 0;
    }
    cJSON_Delete(root);
    if (result != PANEL_PORTAL_JSON_OK)
        panel_portal_clear_credentials(credentials);
    return result;
}

const char *panel_portal_json_error_code(panel_portal_json_result_t result)
{
    switch (result) {
    case PANEL_PORTAL_JSON_INVALID_SSID: return "invalid_ssid";
    case PANEL_PORTAL_JSON_INVALID_PASSWORD: return "invalid_password";
    case PANEL_PORTAL_JSON_OK: return "";
    case PANEL_PORTAL_JSON_INVALID_BODY:
    default: return "invalid_request";
    }
}

const char *panel_portal_api_state(panel_portal_status_t status)
{
    switch (status) {
    case PANEL_PORTAL_CONNECTING: return "connecting";
    case PANEL_PORTAL_CONNECTED: return "connected";
    case PANEL_PORTAL_AUTH_FAILED: return "wrong_password";
    case PANEL_PORTAL_NO_AP: return "no_ap";
    case PANEL_PORTAL_CONNECT_FAILED: return "failed";
    case PANEL_PORTAL_READY:
    default: return "idle";
    }
}

static bool append_encoded(const char *value, char *output, size_t output_size,
                           size_t *used)
{
    static const char hex[] = "0123456789ABCDEF";
    for (const unsigned char *byte = (const unsigned char *)value; *byte;
         ++byte) {
        const bool plain = (*byte >= 'A' && *byte <= 'Z') ||
                           (*byte >= 'a' && *byte <= 'z') ||
                           (*byte >= '0' && *byte <= '9') || *byte == '-' ||
                           *byte == '_' || *byte == '.' || *byte == '~';
        const size_t needed = plain ? 1 : 3;
        if (*used + needed >= output_size) return false;
        if (plain) {
            output[(*used)++] = (char)*byte;
        } else {
            output[(*used)++] = '%';
            output[(*used)++] = hex[*byte >> 4];
            output[(*used)++] = hex[*byte & 0x0f];
        }
    }
    output[*used] = '\0';
    return true;
}

bool panel_portal_build_qr_payload(const char *ssid, const char *code,
                                   char *output, size_t output_size)
{
    if (!output || output_size == 0) return false;
    output[0] = '\0';
    if (!ssid || !ssid[0] || !code || !code[0]) return false;
    size_t used = strlcpy(output, QR_PREFIX, output_size);
    if (used >= output_size) goto invalid;
    if (!append_encoded(ssid, output, output_size, &used)) goto invalid;
    if (used + 3 >= output_size) goto invalid;
    memcpy(output + used, "&c=", 4);
    used += 3;
    if (!append_encoded(code, output, output_size, &used)) goto invalid;
    return true;

invalid:
    memset(output, 0, output_size);
    return false;
}

bool panel_portal_json_escape(const char *input, char *output,
                              size_t output_size)
{
    if (!input || !output || output_size == 0) return false;
    size_t used = 0;
    for (const unsigned char *byte = (const unsigned char *)input; *byte;
         ++byte) {
        char escaped[7];
        int length;
        if (*byte == '"' || *byte == '\\') {
            length = snprintf(escaped, sizeof(escaped), "\\%c", *byte);
        } else if (*byte < 0x20) {
            length = snprintf(escaped, sizeof(escaped), "\\u%04x", *byte);
        } else {
            escaped[0] = (char)*byte;
            escaped[1] = '\0';
            length = 1;
        }
        if (length <= 0 || used + (size_t)length >= output_size) {
            output[0] = '\0';
            return false;
        }
        memcpy(output + used, escaped, (size_t)length);
        used += (size_t)length;
    }
    output[used] = '\0';
    return true;
}
