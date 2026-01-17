if(DEFINED CONFIG_SAMPLE_SUPPORT_SLE_SERVER)
    add_subdirectory_if_exist(sle_server)
endif()

if(DEFINED CONFIG_SAMPLE_SUPPORT_SLE_CLIENT)
    add_subdirectory_if_exist(sle_client)
endif()

if(DEFINED CONFIG_SAMPLE_SUPPORT_MAIN)
    add_subdirectory_if_exist(main)
endif()

set(SOURCES "${SOURCES}" PARENT_SCOPE)