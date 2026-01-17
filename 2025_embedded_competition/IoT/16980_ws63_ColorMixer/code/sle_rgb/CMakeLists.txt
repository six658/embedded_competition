#===============================================================================
# @brief    cmake file
# Copyright (c) CompanyNameMagicTag 2023-2023. All rights reserved.
#===============================================================================
if(DEFINED CONFIG_SAMPLE_SUPPORT_SLE_SERVER_RGB)
    add_subdirectory_if_exist(sle_rgb_server)
elseif(DEFINED CONFIG_SAMPLE_SUPPORT_SLE_CLIENT_RGB)
    add_subdirectory_if_exist(sle_rgb_client)
endif()

set(SOURCES "${SOURCES}" PARENT_SCOPE)
set(PUBLIC_HEADER "${PUBLIC_HEADER}" PARENT_SCOPE)