#===============================================================================
# @brief    cmake file
# Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
#===============================================================================
set(SOURCES "${SOURCES}"
    "${CMAKE_CURRENT_SOURCE_DIR}/sle_announce.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/sle_client.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/sle_component.c"
    PARENT_SCOPE)
