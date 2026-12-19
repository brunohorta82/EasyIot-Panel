#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "panel_portal_api.h"

static void require(bool condition, const char *message)
{
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::exit(1);
    }
}

static panel_portal_json_result_t parse(const char *body,
                                        panel_portal_credentials_t *out)
{
    return panel_portal_parse_json(body, std::strlen(body), out);
}

int main()
{
    panel_portal_credentials_t credentials{};
    require(parse("{\"ssid\":\"Office WiFi\",\"password\":\"example-pass\","
                  "\"name\":\"ignored\",\"template\":3}",
                  &credentials) == PANEL_PORTAL_JSON_OK,
            "the body the apps send to boards must parse");
    require(std::strcmp(credentials.ssid, "Office WiFi") == 0,
            "ssid must be copied");
    require(std::strcmp(credentials.password, "example-pass") == 0,
            "password must be copied");

    require(parse("{\"ssid\":\"Caf\\u00e9 \\\"5G\\\"\",\"password\":\"\"}",
                  &credentials) == PANEL_PORTAL_JSON_OK,
            "JSON escapes and an open network must parse");
    require(std::strcmp(credentials.ssid, "Caf\xc3\xa9 \"5G\"") == 0,
            "escaped characters must decode to UTF-8");
    require(credentials.password[0] == '\0', "open network has no password");
    require(parse("{\"ssid\":\"Open\"}", &credentials) ==
                PANEL_PORTAL_JSON_OK,
            "an absent password means an open network");

    require(parse("{\"ssid\":\"Home\",\"password\":\"short\"}",
                  &credentials) == PANEL_PORTAL_JSON_INVALID_PASSWORD,
            "a WPA password shorter than 8 characters is rejected");
    require(credentials.ssid[0] == '\0',
            "a rejected body must not leave a partial credential");
    require(parse("{\"ssid\":\"Home\",\"password\":"
                  "\"0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdeg\"}",
                  &credentials) == PANEL_PORTAL_JSON_INVALID_PASSWORD,
            "a 64-character password must be hexadecimal");
    require(parse("{\"ssid\":\"Home\",\"password\":"
                  "\"0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef\"}",
                  &credentials) == PANEL_PORTAL_JSON_OK,
            "a 64-character hexadecimal PSK is accepted");
    require(parse("{\"ssid\":\"\",\"password\":\"example-pass\"}",
                  &credentials) == PANEL_PORTAL_JSON_INVALID_SSID,
            "an empty ssid is rejected");
    require(parse("{\"ssid\":\"123456789012345678901234567890123\"}",
                  &credentials) == PANEL_PORTAL_JSON_INVALID_SSID,
            "an ssid longer than 32 bytes is rejected");
    require(parse("{\"ssid\":\"Bad\\u0001\"}", &credentials) ==
                PANEL_PORTAL_JSON_INVALID_SSID,
            "control characters are rejected");
    require(parse("{\"ssid\":42}", &credentials) ==
                PANEL_PORTAL_JSON_INVALID_SSID,
            "a non-string ssid is rejected");
    require(parse("ssid=Home", &credentials) ==
                PANEL_PORTAL_JSON_INVALID_BODY,
            "a form body is not JSON");
    require(parse("[]", &credentials) == PANEL_PORTAL_JSON_INVALID_BODY,
            "only an object is accepted");
    std::string large(PANEL_PORTAL_JSON_MAX + 1, ' ');
    require(panel_portal_parse_json(large.c_str(), large.size(),
                                    &credentials) ==
                PANEL_PORTAL_JSON_INVALID_BODY,
            "oversized bodies are rejected before parsing");

    require(std::strcmp(panel_portal_json_error_code(
                            PANEL_PORTAL_JSON_INVALID_PASSWORD),
                        "invalid_password") == 0,
            "the apps map invalid_password to a wrong-password message");
    require(std::strcmp(panel_portal_api_state(PANEL_PORTAL_CONNECTED),
                        "connected") == 0,
            "connected state");
    require(std::strcmp(panel_portal_api_state(PANEL_PORTAL_AUTH_FAILED),
                        "wrong_password") == 0,
            "authentication failures use the board state name");
    require(std::strcmp(panel_portal_api_state(PANEL_PORTAL_NO_AP),
                        "no_ap") == 0,
            "missing network state");
    require(std::strcmp(panel_portal_api_state(PANEL_PORTAL_CONNECT_FAILED),
                        "failed") == 0,
            "generic failure state");
    require(std::strcmp(panel_portal_api_state(PANEL_PORTAL_READY), "idle") ==
                0,
            "idle before any request");

    char payload[PANEL_PORTAL_QR_PAYLOAD_MAX];
    require(panel_portal_build_qr_payload("EasyIot-Panel-AB12", "CODE234567",
                                          payload, sizeof(payload)),
            "a normal QR payload must fit");
    require(std::strcmp(payload,
                        "https://cloudio.bhonofre.pt/painel#s=EasyIot-Panel-"
                        "AB12&c=CODE234567") == 0,
            "QR payload format");
    require(panel_portal_build_qr_payload("A B&c", "x#y", payload,
                                          sizeof(payload)),
            "reserved characters must be encoded");
    require(std::strcmp(payload, "https://cloudio.bhonofre.pt/painel#s=A%20B%"
                                 "26c&c=x%23y") == 0,
            "percent encoding of reserved characters");
    require(!panel_portal_build_qr_payload("", "CODE", payload,
                                           sizeof(payload)) &&
                payload[0] == '\0',
            "missing ssid yields no payload");
    char small[40];
    require(!panel_portal_build_qr_payload("EasyIot-Panel-AB12", "CODE234567",
                                           small, sizeof(small)) &&
                small[0] == '\0',
            "a truncated payload is never returned");

    char escaped[32];
    require(panel_portal_json_escape("a\"b\\c", escaped, sizeof(escaped)) &&
                std::strcmp(escaped, "a\\\"b\\\\c") == 0,
            "quotes and backslashes are escaped");
    require(!panel_portal_json_escape("0123456789", escaped, 8),
            "escape must report overflow");
    return 0;
}
