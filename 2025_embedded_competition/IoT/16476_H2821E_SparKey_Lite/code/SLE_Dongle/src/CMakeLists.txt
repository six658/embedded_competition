#===============================================================================
# @brief    cmake file
# Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
#===============================================================================
set(SOURCES "${SOURCES}"
    "${CMAKE_CURRENT_SOURCE_DIR}/main.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/keyscan_init.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/usb_init_keyboard_app.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/surface_dial_hid.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/sle_uart_client.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/cmd_queue.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/judge.c"
    PARENT_SCOPE)
