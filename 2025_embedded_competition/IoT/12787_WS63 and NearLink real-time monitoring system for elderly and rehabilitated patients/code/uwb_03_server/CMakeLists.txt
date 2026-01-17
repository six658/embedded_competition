set(SOURCES_LIST
    "${CMAKE_CURRENT_SOURCE_DIR}/main.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/sle_server/uwb_sle_server.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/sle_server/uwb_sle_server_adv.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/uwb_receiver/uwb_receiver.c"
)

set(HEADER_LIST 
    ${CMAKE_CURRENT_SOURCE_DIR}/sle_server
    ${CMAKE_CURRENT_SOURCE_DIR}/uwb_receiver
)

set(SOURCES "${SOURCES}" ${SOURCES_LIST} PARENT_SCOPE)
set(PUBLIC_HEADER "${PUBLIC_HEADER}" ${HEADER_LIST} PARENT_SCOPE) 