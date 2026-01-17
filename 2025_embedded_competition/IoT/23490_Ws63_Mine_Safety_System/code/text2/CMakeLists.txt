if(DEFINED CONFIG_SAMPLE_SUPPORT_KERNEL_02_TASK)
    add_subdirectory_if_exist(1)
endif()

if(DEFINED CONFIG_SAMPLE_SUPPORT_client_02_TASK)
    add_subdirectory_if_exist(client)
endif()

set(SOURCES "${SOURCES}" PARENT_SCOPE)