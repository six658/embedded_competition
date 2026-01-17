if(DEFINED CONFIG_SAMPLE_GREENHOUSE_TEST)
    add_subdirectory_if_exist(test1)
endif()

set(SOURCES "${SOURCES}" PARENT_SCOPE)