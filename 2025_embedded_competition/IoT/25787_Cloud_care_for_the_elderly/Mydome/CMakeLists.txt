
if(DEFINED CONFIG_SAMPLE_SUPPORT_HOST)

set(SOURCES_LIST
    ${CMAKE_CURRENT_SOURCE_DIR}/Host/Mymain.c 
    ${CMAKE_CURRENT_SOURCE_DIR}/Host/My_uart.c 
    ${CMAKE_CURRENT_SOURCE_DIR}/Host/My_function.c 
    ${CMAKE_CURRENT_SOURCE_DIR}/Host/Sle_client.c 
    ${CMAKE_CURRENT_SOURCE_DIR}/common/common.c 
    ${CMAKE_CURRENT_SOURCE_DIR}/Host/wifi/wifi_connect.c 
    ${CMAKE_CURRENT_SOURCE_DIR}/Host/mqtt/mqtt_init.c 
    ${CMAKE_CURRENT_SOURCE_DIR}/Host/cjson/cjson_demo.c 
)
set(HEADER_LIST
    ${CMAKE_CURRENT_SOURCE_DIR}
     ${CMAKE_CURRENT_SOURCE_DIR}/common
     ${CMAKE_CURRENT_SOURCE_DIR}/Host/cjson
     ${CMAKE_CURRENT_SOURCE_DIR}/Host/wifi
     ${CMAKE_CURRENT_SOURCE_DIR}/Host/mqtt
     ${CMAKE_CURRENT_SOURCE_DIR}/Slave1_Anfang
     ${CMAKE_CURRENT_SOURCE_DIR}/Slave2_Sleep
)

elseif(DEFINED CONFIG_SAMPLE_SUPPORT_SLAVE1_ANFANG)

set(SOURCES_LIST
    ${CMAKE_CURRENT_SOURCE_DIR}/common/common.c 
    ${CMAKE_CURRENT_SOURCE_DIR}/Slave1_Anfang/Mq.c 
    ${CMAKE_CURRENT_SOURCE_DIR}/Slave1_Anfang/Mymain.c 
    ${CMAKE_CURRENT_SOURCE_DIR}/Slave1_Anfang/sle_uart_server.c 
    ${CMAKE_CURRENT_SOURCE_DIR}/Slave1_Anfang/sle_uart_server_adv.c 
)
set(HEADER_LIST
    ${CMAKE_CURRENT_SOURCE_DIR}/Slave1_Anfang
    ${CMAKE_CURRENT_SOURCE_DIR}/common
)

elseif(DEFINED CONFIG_SAMPLE_SUPPORT_SLAVE2_SLEEP)

set(SOURCES_LIST
    ${CMAKE_CURRENT_SOURCE_DIR}/Host/cjson/cjson_demo.c 
    ${CMAKE_CURRENT_SOURCE_DIR}/Slave2_Sleep/Mymain.c 
    ${CMAKE_CURRENT_SOURCE_DIR}/common/common.c 
    ${CMAKE_CURRENT_SOURCE_DIR}/Slave2_Sleep/R60ABD1.c 
    ${CMAKE_CURRENT_SOURCE_DIR}/Slave1_Anfang/sle_uart_server.c 
    ${CMAKE_CURRENT_SOURCE_DIR}/Slave1_Anfang/sle_uart_server_adv.c 
)
set(HEADER_LIST
    ${CMAKE_CURRENT_SOURCE_DIR}/Slave2_Sleep
    ${CMAKE_CURRENT_SOURCE_DIR}/Slave1_Anfang
     ${CMAKE_CURRENT_SOURCE_DIR}/common
     ${CMAKE_CURRENT_SOURCE_DIR}/Host/cjson
)
endif()



set(SOURCES "${SOURCES}" ${SOURCES_LIST} PARENT_SCOPE)
set(PUBLIC_HEADER "${PUBLIC_HEADER}" ${HEADER_LIST} PARENT_SCOPE)

