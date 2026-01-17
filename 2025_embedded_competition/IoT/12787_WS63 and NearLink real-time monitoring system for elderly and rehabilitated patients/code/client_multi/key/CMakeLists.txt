set(KEY_SOURCES
    key_driver.c
)

set(KEY_HEADERS
    key_driver.h
)

# 将源文件添加到父目录的源文件列表
set(KEY_SOURCES ${KEY_SOURCES} PARENT_SCOPE)
set(KEY_HEADERS ${KEY_HEADERS} PARENT_SCOPE) 