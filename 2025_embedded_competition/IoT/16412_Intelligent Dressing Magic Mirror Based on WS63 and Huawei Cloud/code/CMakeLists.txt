set(SOURCES_LIST
    ${CMAKE_CURRENT_SOURCE_DIR}/wifi/hal_bsp_ssd1306.c
    ${CMAKE_CURRENT_SOURCE_DIR}/wifi/hal_bsp_sht20.c
    ${CMAKE_CURRENT_SOURCE_DIR}/wifi/hal_bsp_pcf8574.c
    ${CMAKE_CURRENT_SOURCE_DIR}/wifi/hal_bsp_dc.c
    ${CMAKE_CURRENT_SOURCE_DIR}/wifi/bsp_ina219.c
    ${CMAKE_CURRENT_SOURCE_DIR}/wifi/bsp_init.c
    ${CMAKE_CURRENT_SOURCE_DIR}/voice_car.c
    ${CMAKE_CURRENT_SOURCE_DIR}/wifi/wifi_connect.c
    ${CMAKE_CURRENT_SOURCE_DIR}/wifi_tcp_sample.c

    
)
set(HEADER_LIST ${CMAKE_CURRENT_SOURCE_DIR}/wifi)

set(SOURCES "${SOURCES}" ${SOURCES_LIST} PARENT_SCOPE)
set(PUBLIC_HEADER "${PUBLIC_HEADER}" ${HEADER_LIST} PARENT_SCOPE)






