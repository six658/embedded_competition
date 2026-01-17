if(DEFINED CONFIG_SAMPLE_SUPPORT_door_01_TASK)
    add_subdirectory_if_exist(test)
endif()

set(SOURCES "${SOURCES}" PARENT_SCOPE)