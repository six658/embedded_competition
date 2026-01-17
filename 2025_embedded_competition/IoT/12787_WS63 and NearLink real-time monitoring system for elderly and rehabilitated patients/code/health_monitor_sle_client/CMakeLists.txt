set(SOURCES_LIST
    "${CMAKE_CURRENT_SOURCE_DIR}/main.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/sle_client.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/ai_system.c"
    "${CMAKE_SOURCE_DIR}/application/samples/prj/health_monitor/hal_bsp_oled/hal_bsp_ssd1306.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/wifi/wifi_connect.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/mqtt/mqtt_client.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/su03t_uart.c"
)

set(HEADER_LIST 
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/application/samples/prj/health_monitor/hal_bsp_oled
    ${CMAKE_CURRENT_SOURCE_DIR}/wifi
    ${CMAKE_CURRENT_SOURCE_DIR}/mqtt
)

set(SOURCES "${SOURCES}" ${SOURCES_LIST} PARENT_SCOPE)
set(PUBLIC_HEADER "${PUBLIC_HEADER}" ${HEADER_LIST} PARENT_SCOPE) 