# Local CA override: ROUTER_DASH_CA_PEM=<path> or certs/local_ca.pem.
# No tracked/personal CA is embedded. If absent, an empty placeholder is
# embedded and verified connections fail closed at runtime.
# An explicit ROUTER_DASH_CA_PEM (set in the environment) must exist
# and hold a certificate; never silently embed an empty placeholder
# for a bad explicit path. Only the default certs/local_ca.pem may
# be absent, in which case an empty placeholder is embedded.
if(DEFINED ENV{ROUTER_DASH_CA_PEM})
    set(ROUTER_DASH_CA_PEM "$ENV{ROUTER_DASH_CA_PEM}")
    set(ROUTER_DASH_CA_EXPLICIT TRUE)
else()
    set(ROUTER_DASH_CA_PEM "${CMAKE_CURRENT_SOURCE_DIR}/../certs/local_ca.pem")
    set(ROUTER_DASH_CA_EXPLICIT FALSE)
endif()
set(ROUTER_DASH_EMBEDDED_CA "${CMAKE_CURRENT_BINARY_DIR}/embedded_ca.pem")
if(EXISTS "${ROUTER_DASH_CA_PEM}")
    file(READ "${ROUTER_DASH_CA_PEM}" _router_dash_ca_content)
    if(_router_dash_ca_content MATCHES "PRIVATE KEY")
        message(FATAL_ERROR "ROUTER_DASH_CA_PEM contains a private key; supply a certificate-only PEM")
    endif()
    if(NOT _router_dash_ca_content MATCHES "BEGIN CERTIFICATE")
        message(FATAL_ERROR "ROUTER_DASH_CA_PEM (${ROUTER_DASH_CA_PEM}) contains no certificate; supply a certificate-only PEM")
    endif()
    configure_file("${ROUTER_DASH_CA_PEM}" "${ROUTER_DASH_EMBEDDED_CA}" COPYONLY)
elseif(ROUTER_DASH_CA_EXPLICIT)
    message(FATAL_ERROR "ROUTER_DASH_CA_PEM file not found: ${ROUTER_DASH_CA_PEM}; refusing to embed an empty CA")
else()
    file(WRITE "${ROUTER_DASH_EMBEDDED_CA}" "")
endif()

idf_component_register(
    SRCS
        "../src/main.c"
        "../src/app/app_state.c"
        "../src/app/heap_monitor.c"
        "../src/app/settings.c"
        "../src/data/mikrotik_data.c"
        "../src/data/mock_data.c"
        "../src/dsp/signal_processing.c"
        "../src/hal/esp32c6_hal.c"
        "../src/net/api_codec.c"
        "../src/net/mikrotik_api.c"
        "../src/net/wifi_manager.c"
        "../src/net/api_task.c"
        "../src/net/tls_policy.c"
        "../src/ui/dashboard.c"
        "../src/ui/ui_task.c"
        "../src/ui/fonts/lv_font_roboto_42_ascii.c"
        "../src/ui/fonts/lv_font_roboto_22_ascii.c"
        "../src/ui/fonts/lv_font_roboto_26_ascii.c"
        "../src/ui/fonts/lv_font_roboto_20_ascii.c"
        "../src/ui/wifi_status.c"
    INCLUDE_DIRS
        "../include"
    EMBED_TXTFILES
        "${ROUTER_DASH_EMBEDDED_CA}"
    REQUIRES
        esp-tls
        driver
        esp_event
        esp_netif
        esp_timer
        esp_lcd
        esp_lcd_gc9a01
        esp_wifi
        lvgl
        nvs_flash
)
