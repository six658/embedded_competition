set(COMPONENT_NAME "wand")

set(C_SRCS
    ${CMAKE_CURRENT_SOURCE_DIR}/classifier/classifier.c
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/atk_ms6dsv/atk_ms6dsv.c
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/atk_ms6dsv/lsm6dsv16x_reg.c
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/ssd1306/ssd1306_fonts.c
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/ssd1306/ssd1306.c
    ${CMAKE_CURRENT_SOURCE_DIR}/button/button.c
    ${CMAKE_CURRENT_SOURCE_DIR}/task_main.c
)

set(CC_SRCS 
    ${CMAKE_CURRENT_SOURCE_DIR}/task_main.cc
)

add_subdirectory(nnom_lib)
add_subdirectory(mqtt)

message(STATUS " Wand C files: ${C_SRCS}")
message(STATUS " Wand CC files: ${CC_SRCS}")

set(SOURCES
    ${C_SRCS}
    ${SOURCES}
)

set(PUBLIC_HEADER
    ${PUBLIC_HEADER}
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/nnom_lib
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/ssd1306
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/atk_ms6dsv
)

set(PRIVATE_HEADER
)

set(PRIVATE_DEFINES
)

set(PUBLIC_DEFINES
)

# use this when you want to add ccflags like -include xxx
set(COMPONENT_PUBLIC_CCFLAGS
)

set(REWRITE_CCFLAGS false)

# 设置不显示不使用警告
set(COMPONENT_CCFLAGS
    -Wno-unused-variable
    -Wno-unused-parameter
    -Wno-error=unused-function
)

set(WHOLE_LINK
    true
)

set(MAIN_COMPONENT
    false
)

install_sdk("${CMAKE_CURRENT_SOURCE_DIR}/../samples/peripheral" "*")
install_sdk("${CMAKE_CURRENT_SOURCE_DIR}/../samples/products" "*")
install_sdk("${CMAKE_CURRENT_SOURCE_DIR}/../samples/wifi/sta_sample" "*")
install_sdk("${CMAKE_CURRENT_SOURCE_DIR}/../samples/wifi/softap_sample" "*")

build_component()
