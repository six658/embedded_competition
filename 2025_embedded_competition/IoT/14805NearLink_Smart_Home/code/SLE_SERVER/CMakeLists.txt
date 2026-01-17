set(SOURCES_LIST
    ${CMAKE_CURRENT_SOURCE_DIR}/bsp/sle_server.c
    ${CMAKE_CURRENT_SOURCE_DIR}/bsp/sle_server_adv.c
    ${CMAKE_CURRENT_SOURCE_DIR}/my_sle_server.c
    ${CMAKE_CURRENT_SOURCE_DIR}/bsp/bsp_init.c
    ${CMAKE_CURRENT_SOURCE_DIR}/bsp/hal_bsp_ap3216.c
    ${CMAKE_CURRENT_SOURCE_DIR}/bsp/fingerprint_lock.c
    ${CMAKE_CURRENT_SOURCE_DIR}/bsp/hal_bsp_pcf8574.c
    ${CMAKE_CURRENT_SOURCE_DIR}/bsp/hal_bsp_sht20.c
    ${CMAKE_CURRENT_SOURCE_DIR}/bsp/hal_bsp_AGS10.c

)

set(HEADER_LIST 
    ${CMAKE_CURRENT_SOURCE_DIR}/bsp
)

set(SOURCES "${SOURCES}" ${SOURCES_LIST} PARENT_SCOPE)
set(PUBLIC_HEADER "${PUBLIC_HEADER}" ${HEADER_LIST} PARENT_SCOPE)