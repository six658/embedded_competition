#===============================================================================
# @brief    cmake file
# Copyright (c) CompanyNameMagicTag 2023-2023. All rights reserved.
#===============================================================================
set(SOURCES_LIST
    ${CMAKE_CURRENT_SOURCE_DIR}/main.c
    ${CMAKE_CURRENT_SOURCE_DIR}/mqtt_client.c
    ${CMAKE_CURRENT_SOURCE_DIR}/ssd1306_fonts.c
    ${CMAKE_CURRENT_SOURCE_DIR}/ssd1306.c
    ${CMAKE_CURRENT_SOURCE_DIR}/MAX.c
    ${CMAKE_CURRENT_SOURCE_DIR}/algorithm.c
)

# 修正 HEADER_LIST 的语法和路径
set(HEADER_LIST
    ${CMAKE_CURRENT_SOURCE_DIR} # 包含当前目录的头文件
    ${CMAKE_SOURCE_DIR}/include/middleware/services/bts/sle # 修正拼写错误并使用 CMAKE_SOURCE_DIR
)

set(SOURCES "${SOURCES}" ${SOURCES_LIST} PARENT_SCOPE)
set(PUBLIC_HEADER "${PUBLIC_HEADER}" ${HEADER_LIST} PARENT_SCOPE)