if(DEFINED CONFIG_SAMPLE_SUPPORT_KERNEL_01_TASK)
    add_subdirectory_if_exist(1)
endif()

if(DEFINED CONFIG_SAMPLE_SUPPORT_server_01_TASK)
    add_subdirectory_if_exist(server)
endif()

set(SOURCES "${SOURCES}" PARENT_SCOPE)