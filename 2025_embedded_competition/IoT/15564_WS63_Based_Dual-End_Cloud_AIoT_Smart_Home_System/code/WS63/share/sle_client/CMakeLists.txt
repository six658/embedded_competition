set(SOURCES_LIST
    ${CMAKE_CURRENT_SOURCE_DIR}/sle_client.c
    ${CMAKE_CURRENT_SOURCE_DIR}/devices/sle_client_init.c
    ${CMAKE_CURRENT_SOURCE_DIR}/devices/hal_bsp_sc12b.c
    ${CMAKE_CURRENT_SOURCE_DIR}/devices/bsp_st7789_4line.c
    
)
set(HEADER_LIST 
    ${CMAKE_CURRENT_SOURCE_DIR}/devices                  
)

set(SOURCES "${SOURCES}" ${SOURCES_LIST} PARENT_SCOPE)
set(PUBLIC_HEADER "${PUBLIC_HEADER}" ${HEADER_LIST} PARENT_SCOPE)
