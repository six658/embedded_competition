# 录音器项目CMake配置文件
# 添加源代码子目录
add_subdirectory(src)
add_subdirectory(fatfs)
# 设置源文件和头文件路径到父作用域
set(SOURCES "${SOURCES}" PARENT_SCOPE)
set(PUBLIC_HEADER "${PUBLIC_HEADER}" "${CMAKE_CURRENT_SOURCE_DIR}/inc"  PARENT_SCOPE)
