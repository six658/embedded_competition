if(DEFINED CONFIG_ENABLE_SLE)
add_subdirectory_if_exist(sle)
endif()

if(DEFINED CONFIG_ENABLE_CLOUD)
add_subdirectory_if_exist(huawei_iot_cloud)
endif()

if(DEFINED CONFIG_ENABLE_LD6002)
add_subdirectory_if_exist(ld6002)
endif()

set(SOURCES "${SOURCES}" "${CMAKE_CURRENT_SOURCE_DIR}/main.c" PARENT_SCOPE)
set(PUBLIC_HEADER "${PUBLIC_HEADER}" ${HEADER_LIST} PARENT_SCOPE)
set(LIBS "${LIBS}" PARENT_SCOPE)
set(PUBLIC_HEADER "${PUBLIC_HEADER}" ${HEADER_LIST} PARENT_SCOPE)