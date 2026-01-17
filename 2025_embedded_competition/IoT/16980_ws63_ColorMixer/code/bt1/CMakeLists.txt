#===============================================================================
# @brief    cmake file
# Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
#===============================================================================

# 检查是否已经定义了这些源文件，避免重复编译
if(NOT DEFINED BT_SOURCES_DEFINED)
    set(BT_SOURCES_DEFINED TRUE)
    
    set(SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/main.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ble_rgb_display.c
        ${CMAKE_CURRENT_SOURCE_DIR}/sle_rgb_receiver.c
        ${CMAKE_CURRENT_SOURCE_DIR}/oled_driver.c
        ${CMAKE_CURRENT_SOURCE_DIR}/oledfont.c
        ${CMAKE_CURRENT_SOURCE_DIR}/key_test.c
        ${CMAKE_CURRENT_SOURCE_DIR}/menu.c
        ${CMAKE_CURRENT_SOURCE_DIR}/menu_app.c
        ${CMAKE_CURRENT_SOURCE_DIR}/tb6612.c
        PARENT_SCOPE)
endif()

