    set(SOURCES_LIST
        ${CMAKE_CURRENT_SOURCE_DIR}/fingerprint_lock.c
        ${CMAKE_CURRENT_SOURCE_DIR}/AS/bsp_init.c
        ${CMAKE_CURRENT_SOURCE_DIR}/AS/hal_bsp_aw2013.c
        ${CMAKE_CURRENT_SOURCE_DIR}/AS/hal_bsp_pcf8574.c
        ${CMAKE_CURRENT_SOURCE_DIR}/AS/hal_bsp_ssd1306.c
        #sle
    #${CMAKE_CURRENT_SOURCE_DIR}/sle/sle_uart_server_adv.c
    #${CMAKE_CURRENT_SOURCE_DIR}/sle/sle_uart_server.c
   # ${CMAKE_CURRENT_SOURCE_DIR}/sle/sle_uart_client.c
    #${CMAKE_CURRENT_SOURCE_DIR}/sle/sle_uart.c

    # ${CMAKE_CURRENT_SOURCE_DIR}/huawei_iot/huawei_iot.c
   # ${CMAKE_CURRENT_SOURCE_DIR}/huawei_iot/wifi_connect.c
   # ${CMAKE_CURRENT_SOURCE_DIR}/sg90/sht30.c
    )

    set(PUBLIC_HEADER_LIST
   # ${CMAKE_CURRENT_SOURCE_DIR}/sle
    ${CMAKE_CURRENT_SOURCE_DIR}/AS
   # ${CMAKE_CURRENT_SOURCE_DIR}/huawei_iot
    ${CMAKE_CURRENT_SOURCE_DIR}/SHT30
       
      
    )

    set(SOURCES "${SOURCES_LIST}" PARENT_SCOPE)
    set(PUBLIC_HEADER "${PUBLIC_HEADER_LIST}" PARENT_SCOPE)
