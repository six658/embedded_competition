#ifndef RECORDER_INCLUDES_H
#define RECORDER_INCLUDES_H

/**
 * Recorder Application - 集中包含头文件
 * 
 * 此文件集中管理整个录音机应用的头文件依赖关系
 * 可以包含在需要访问多个组件的文件中，简化包含管理
 */

// 基础头文件
#include "main.h"

// 日志系统
#include "log.h"

// 应用状态
#include "recorder_state.h"

// 文件系统工具
#include "fs_utils.h"

// WAV文件处理
#include "wav_utils.h"

// 硬件抽象
#include "spi_for_sd.h"  // SPI接口
#include "sd.h"         // SD卡操作
#include "i2s_for_mic.h" // I2S麦克风接口

// 功能模块
#include "my_button.h"   // 按钮处理
#include "notepad_app.h" // 记事本应用
#include "watchdog.h"    // 用于看门狗函数
#include "recorder.h"
#include "server.h"
#include "server_adv.h"
// 标准库（已在main.h中包含）
// #include <stdint.h>
// #include <stdbool.h>
// #include <string.h>
// #include <stdlib.h>
// #include <stdio.h>

#endif /* RECORDER_INCLUDES_H */ 