set(SOURCES_LIST
    ${CMAKE_CURRENT_SOURCE_DIR}/wifi/weather.c
    ${CMAKE_CURRENT_SOURCE_DIR}/wifi/http.c
    ${CMAKE_CURRENT_SOURCE_DIR}/wifi/wifista.c
    ${CMAKE_CURRENT_SOURCE_DIR}/hal_bsp_lcd/bsp_ili9341_4line.c
    ${CMAKE_CURRENT_SOURCE_DIR}/hal_bsp_lcd/font.c
    ${CMAKE_CURRENT_SOURCE_DIR}/sht20/hal_bsp_sht20.c
    ${CMAKE_CURRENT_SOURCE_DIR}/sht20/bsp_init.c
    ${CMAKE_CURRENT_SOURCE_DIR}/sht20/hal_bsp_ssd1306.c
    ${CMAKE_CURRENT_SOURCE_DIR}/sle_uart_client_1/sle_uart_client.c
    ${CMAKE_CURRENT_SOURCE_DIR}/wifi_05_mqtt/mqtt_demo.c
    ${CMAKE_CURRENT_SOURCE_DIR}/wifi_05_mqtt/wifi/wifi_connect.c
    ${CMAKE_CURRENT_SOURCE_DIR}/main.c
    
)
set(HEADER_LIST 
    ${CMAKE_CURRENT_SOURCE_DIR}/hal_bsp_lcd
    ${CMAKE_CURRENT_SOURCE_DIR}/sht20
    ${CMAKE_CURRENT_SOURCE_DIR}/wifi
    ${CMAKE_CURRENT_SOURCE_DIR}/wifi_05_mqtt
    ${CMAKE_CURRENT_SOURCE_DIR}/wifi_05_mqtt/wifi
    ${CMAKE_CURRENT_SOURCE_DIR}/sle_uart_client_1
)
set(SOURCES "${SOURCES}" ${SOURCES_LIST} PARENT_SCOPE)
set(PUBLIC_HEADER "${PUBLIC_HEADER}" ${HEADER_LIST} PARENT_SCOPE)
