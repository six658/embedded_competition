if(DEFINED CONFIG_ENABLE_DRONES)
    add_subdirectory_if_exist(drones)
endif()

if(DEFINED CONFIG_ENABLE_REMOTE)
    add_subdirectory_if_exist(remote)
endif()


set(SOURCES "${SOURCES}" PARENT_SCOPE)
