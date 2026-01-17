#===============================================================================
# @brief    cmake file
# Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
#===============================================================================
add_subdirectory_if_exist(GmSSL_SM4)
add_subdirectory_if_exist(my_timer)
add_subdirectory_if_exist(my_gpio)
add_subdirectory_if_exist(my_secret)
add_subdirectory_if_exist(my_pwm)
add_subdirectory_if_exist(sle_protocol)
add_subdirectory_if_exist(low_power)
add_subdirectory_if_exist(main)
 

set(SOURCES "${SOURCES}" PARENT_SCOPE)
set(PUBLIC_HEADER "${PUBLIC_HEADER}" 
"${CMAKE_CURRENT_SOURCE_DIR}/inc"
"${CMAKE_CURRENT_SOURCE_DIR}/GmSSL_SM4"
"${CMAKE_CURRENT_SOURCE_DIR}/my_timer"
"${CMAKE_CURRENT_SOURCE_DIR}/my_gpio"
"${CMAKE_CURRENT_SOURCE_DIR}/my_secret"
"${CMAKE_CURRENT_SOURCE_DIR}/my_pwm"
"${CMAKE_CURRENT_SOURCE_DIR}/sle_protocol"
"${CMAKE_CURRENT_SOURCE_DIR}/low_power"
"${CMAKE_CURRENT_SOURCE_DIR}/main"
PARENT_SCOPE)