set(SOURCES_LIST
    ${CMAKE_CURRENT_SOURCE_DIR}/sle_server.c
    ${CMAKE_CURRENT_SOURCE_DIR}/devices/sle_init.c
    ${CMAKE_CURRENT_SOURCE_DIR}/devices/sle_server_adv.c
    ${CMAKE_CURRENT_SOURCE_DIR}/devices/hal_bsp_ssd1306.c

)
set(HEADER_LIST 
    ${CMAKE_CURRENT_SOURCE_DIR}/devices                  
)

set(SOURCES "${SOURCES}" ${SOURCES_LIST} PARENT_SCOPE)
set(PUBLIC_HEADER "${PUBLIC_HEADER}" ${HEADER_LIST} PARENT_SCOPE)
