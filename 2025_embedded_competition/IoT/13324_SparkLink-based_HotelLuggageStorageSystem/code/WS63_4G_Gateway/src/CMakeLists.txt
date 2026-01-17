#===============================================================================
# @brief    cmake file
# Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
#===============================================================================
set(SOURCES "${SOURCES}"
    "${CMAKE_CURRENT_SOURCE_DIR}/main.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/gt_common.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/sle_uart.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/l610_uart.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/nv_data.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/component.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/sle_announce.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/sle_client.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/sle_component.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/Queue.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/secret.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/OTA.c"
    PARENT_SCOPE)
