if(DEFINED CONFIG_SAMPLE_SUPPORT_HEALTH_MONITOR)
    add_subdirectory_if_exist(health_monitor)
endif()

if(DEFINED CONFIG_SAMPLE_SUPPORT_HEALTH_MONITOR_SLE_SERVER)
    add_subdirectory_if_exist(health_monitor_sle_server)
endif()

if(DEFINED CONFIG_SAMPLE_SUPPORT_HEALTH_MONITOR_SLE_CLIENT)
    add_subdirectory_if_exist(health_monitor_sle_client)
endif()

if(DEFINED CONFIG_SAMPLE_SUPPORT_VEST_SLE_02_SERVER)
    add_subdirectory_if_exist(vest_sle_02_server)
endif()

if(DEFINED CONFIG_SAMPLE_SUPPORT_CLIENT_MULTI)
    add_subdirectory_if_exist(client_multi)
endif()

if(DEFINED CONFIG_SAMPLE_SUPPORT_UWB_03_SERVER)
    add_subdirectory_if_exist(uwb_03_server)
endif()

set(SOURCES "${SOURCES}" PARENT_SCOPE) 
set(PUBLIC_HEADER "${PUBLIC_HEADER}" PARENT_SCOPE)

