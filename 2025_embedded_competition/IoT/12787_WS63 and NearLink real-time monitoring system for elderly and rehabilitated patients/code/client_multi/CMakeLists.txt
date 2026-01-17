set(SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/main.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/sle_client.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/wifi/wifi_connect.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/mqtt/mqtt_client.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/ai_system.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/su03t_uart.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/test_su03t_alerts.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/hal_lcd/bsp_ili9341_4line.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/hal_lcd/font.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/key/key_driver.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/pic/first.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/pic/second.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/pic/second_1.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/pic/third.c"
)

set(PUBLIC_HEADER
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/wifi
    ${CMAKE_CURRENT_SOURCE_DIR}/mqtt
    ${CMAKE_CURRENT_SOURCE_DIR}/hal_lcd   
    ${CMAKE_CURRENT_SOURCE_DIR}/pic
    ${CMAKE_CURRENT_SOURCE_DIR}/key
)

set(SOURCES "${SOURCES}" PARENT_SCOPE)
set(PUBLIC_HEADER "${PUBLIC_HEADER}" PARENT_SCOPE) 