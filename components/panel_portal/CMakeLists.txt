idf_component_register(
    SRCS "panel_portal.c" "panel_portal_access.c" "panel_portal_dns.c"
         "panel_portal_form.c" "panel_portal_html.c"
         "panel_portal_api.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_app_format esp_http_server esp_hw_support esp_netif freertos json lwip)
