  set(SOURCES_LIST
        ${CMAKE_CURRENT_SOURCE_DIR}/entry.c
        ${CMAKE_CURRENT_SOURCE_DIR}/pwm.c
        ${CMAKE_CURRENT_SOURCE_DIR}/mpu6050_run.c
        ${CMAKE_CURRENT_SOURCE_DIR}/MPU6050.c
        ${CMAKE_CURRENT_SOURCE_DIR}/sle_uart.c
        ${CMAKE_CURRENT_SOURCE_DIR}/sle_uart_server.c
        ${CMAKE_CURRENT_SOURCE_DIR}/sle_uart_server_adv.c
        ${CMAKE_CURRENT_SOURCE_DIR}/control.c
        ${CMAKE_CURRENT_SOURCE_DIR}/button.c       
        ${CMAKE_CURRENT_SOURCE_DIR}/spl06.c        
        ${CMAKE_CURRENT_SOURCE_DIR}/dataTask.c     
        ${CMAKE_CURRENT_SOURCE_DIR}/gl9306.c     
    )

    set(PUBLIC_HEADER_LIST
        ${CMAKE_CURRENT_SOURCE_DIR}/mpu6050.h
        ${CMAKE_CURRENT_SOURCE_DIR}/sle_uart_server.h
        ${CMAKE_CURRENT_SOURCE_DIR}/sle_uart_server_adv.h
        ${CMAKE_CURRENT_SOURCE_DIR}/user_drone.h
        ${CMAKE_CURRENT_SOURCE_DIR}/spl06.h
    )

    set(SOURCES "${SOURCES_LIST}" PARENT_SCOPE)
    set(PUBLIC_HEADER "${PUBLIC_HEADER_LIST}" PARENT_SCOPE)