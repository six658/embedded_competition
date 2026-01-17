# 录音器项目源文件列表
set(SOURCES "${SOURCES}"
    "${CMAKE_CURRENT_SOURCE_DIR}/log.c"        # 日志系统实现
    "${CMAKE_CURRENT_SOURCE_DIR}/main.c"       # 主程序入口
    "${CMAKE_CURRENT_SOURCE_DIR}/spi_for_sd.c" # SPI通信接口实现
    "${CMAKE_CURRENT_SOURCE_DIR}/sd.c"         # SD卡操作实现
    "${CMAKE_CURRENT_SOURCE_DIR}/diskio.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/i2s_for_mic.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/log.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/my_button.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/notepad_app.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/fs_utils.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/wav_utils.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/recorder.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/server_adv.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/server.c"
    PARENT_SCOPE)