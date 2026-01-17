set(SOURCES_LIST
    ${CMAKE_CURRENT_SOURCE_DIR}/main.c
    ${CMAKE_CURRENT_SOURCE_DIR}/devices/wifi_connect.c
    ${CMAKE_CURRENT_SOURCE_DIR}/devices/bsp.c
    ${CMAKE_CURRENT_SOURCE_DIR}/devices/mqtt_user.c
    ${CMAKE_CURRENT_SOURCE_DIR}/devices/ble_init.c
    ${CMAKE_CURRENT_SOURCE_DIR}/devices/ble_server_adv.c
    ${CMAKE_CURRENT_SOURCE_DIR}/devices/sle_init.c
    ${CMAKE_CURRENT_SOURCE_DIR}/devices/sle_server_adv.c
    ${CMAKE_CURRENT_SOURCE_DIR}/devices/TCP.c
    ${CMAKE_CURRENT_SOURCE_DIR}/devices/hal_bsp_sht20.c
    ${CMAKE_CURRENT_SOURCE_DIR}/devices/step_motor.c
    ${CMAKE_CURRENT_SOURCE_DIR}/devices/hal_bsp_ap3216.c
    ${CMAKE_CURRENT_SOURCE_DIR}/devices/DC_motor.c
    ${CMAKE_CURRENT_SOURCE_DIR}/devices/hal_bsp_aw2013.c
    ${CMAKE_CURRENT_SOURCE_DIR}/devices/hal_bsp_ssd1306.c
    ${CMAKE_CURRENT_SOURCE_DIR}/devices/uart_yuy.c
   

)
set(HEADER_LIST 
    ${CMAKE_CURRENT_SOURCE_DIR}/wifi
    ${CMAKE_CURRENT_SOURCE_DIR}/devices                  
)

set(SOURCES "${SOURCES}" ${SOURCES_LIST} PARENT_SCOPE)
set(PUBLIC_HEADER "${PUBLIC_HEADER}" ${HEADER_LIST} PARENT_SCOPE)
