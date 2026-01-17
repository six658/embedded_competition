if(DEFINED CONFIG_SAMPLE_SUPPORT_fire_sle_client_01_TASK)
    add_subdirectory_if_exist(test)
endif()

set(SOURCES "${SOURCES}" PARENT_SCOPE)