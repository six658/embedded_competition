set(SOURCES_LIST
    ${CMAKE_CURRENT_SOURCE_DIR}/bsp/hal_bsp_nfc_to_wifi.c
    ${CMAKE_CURRENT_SOURCE_DIR}/bsp/hal_bsp_ssd1306.c
    ${CMAKE_CURRENT_SOURCE_DIR}/bsp/hal_bsp_ap3216.c
    ${CMAKE_CURRENT_SOURCE_DIR}/bsp/oled_show_log.c
    ${CMAKE_CURRENT_SOURCE_DIR}/bsp/wifi_connect.c
    ${CMAKE_CURRENT_SOURCE_DIR}/bsp/hal_bsp_bmps.c
    ${CMAKE_CURRENT_SOURCE_DIR}/bsp/hal_bsp_nfc.c
    ${CMAKE_CURRENT_SOURCE_DIR}/bsp/bsp_init.c
    ${CMAKE_CURRENT_SOURCE_DIR}/smart_security.c
    ${CMAKE_CURRENT_SOURCE_DIR}/bsp/mqtt.c
    ${CMAKE_CURRENT_SOURCE_DIR}/bsp/hal_bsp_sht20.c
    ${CMAKE_CURRENT_SOURCE_DIR}/bsp/voice_module.c
    ${CMAKE_CURRENT_SOURCE_DIR}/bsp/hal_bsp_aw2013.c
    ${CMAKE_CURRENT_SOURCE_DIR}/steam/steam_sensor.c
    ${CMAKE_CURRENT_SOURCE_DIR}/flame/flame_sensor.c
    ${CMAKE_CURRENT_SOURCE_DIR}/flame/smoke_sensor.c
    ${CMAKE_CURRENT_SOURCE_DIR}/bsp/servo.c
    ${CMAKE_CURRENT_SOURCE_DIR}/bsp/sle_server.c
    ${CMAKE_CURRENT_SOURCE_DIR}/bsp/sle_server_adv.c
)
set(HEADER_LIST 
    ${CMAKE_CURRENT_SOURCE_DIR}/bsp
    ${CMAKE_CURRENT_SOURCE_DIR}/steam
    ${CMAKE_CURRENT_SOURCE_DIR}/flame
)

set(SOURCES "${SOURCES}" ${SOURCES_LIST} PARENT_SCOPE)
set(PUBLIC_HEADER "${PUBLIC_HEADER}" ${HEADER_LIST} PARENT_SCOPE)
