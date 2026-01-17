set(SOURCES_LIST
    "${CMAKE_CURRENT_SOURCE_DIR}/main.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/sle_server.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/sle_server_adv.c"
    "${CMAKE_SOURCE_DIR}/application/samples/prj/health_monitor/hal_bsp_max30102/hal_bsp_max30102.c"
    "${CMAKE_SOURCE_DIR}/application/samples/prj/health_monitor/hal_bsp_mk0805/mk0805.c"
    "${CMAKE_SOURCE_DIR}/application/samples/prj/health_monitor/hal_bsp_oled/hal_bsp_ssd1306.c"
    "${CMAKE_SOURCE_DIR}/application/samples/prj/health_monitor/hal_bsp_imu660ra/hal_bsp_imu660ra.c"
)

set(HEADER_LIST 
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/application/samples/prj/health_monitor/hal_bsp_max30102
    ${CMAKE_SOURCE_DIR}/application/samples/prj/health_monitor/hal_bsp_mk0805
    ${CMAKE_SOURCE_DIR}/application/samples/prj/health_monitor/hal_bsp_oled
    ${CMAKE_SOURCE_DIR}/application/samples/prj/health_monitor/hal_bsp_imu660ra
)

set(SOURCES "${SOURCES}" ${SOURCES_LIST} PARENT_SCOPE)
set(PUBLIC_HEADER "${PUBLIC_HEADER}" ${HEADER_LIST} PARENT_SCOPE)