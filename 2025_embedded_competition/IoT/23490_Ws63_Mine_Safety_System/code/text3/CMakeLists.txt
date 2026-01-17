if(DEFINED CONFIG_SAMPLE_SUPPORT_KERNEL_03_TASK)
    add_subdirectory_if_exist(1)
endif()

if(DEFINED CONFIG_SAMPLE_SUPPORT_server2_03_TASK)
    add_subdirectory_if_exist(server2)
endif()

set(SOURCES "${SOURCES}" PARENT_SCOPE)