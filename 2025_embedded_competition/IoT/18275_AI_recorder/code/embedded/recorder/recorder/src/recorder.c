
#include "recorder.h"

fs_result_t result;
FIL wav_file;
wav_header_t wav_header;
uint32_t written, read;

/**
 * @brief 测试WAV文件工具功能。
 * 创建WAV文件，写入样本数据，更新头部，并读取数据。
 * @return errcode_t 成功返回ERRCODE_SUCC，否则返回错误代码。
 */
errcode_t recorder_ready(void)
{
    // LOG_INFO("1. Initializing file system...");
    uapi_watchdog_kick(); // 定期踢狗
    result = fs_init();
    if (result != FS_OK)
    {
        LOG_ERROR("File system initialization failed: %s", fs_result_str(result));
        return ERRCODE_FAIL;
    }

    // 2. 挂载文件系统
    // LOG_INFO("2. Mounting SD card file system...");
    uapi_watchdog_kick(); // 定期踢狗
    result = fs_mount(true);
    if (result != FS_OK)
    {
        LOG_ERROR("File system mount failed: %s", fs_result_str(result));
        return ERRCODE_FAIL;
    }

    // 3. 创建第一个WAV文件
    uapi_watchdog_kick(); // 定期踢狗
    // LOG_INFO("3. Creating first WAV file (test_audio.wav)...");
    result = wav_create_file("test_audio", &wav_file, &wav_header);
    if (result != FS_OK)
    {
        LOG_ERROR("Failed to create WAV file: %s", fs_result_str(result));
        fs_unmount();
        return ERRCODE_FAIL;
    }
    return ERRCODE_SUCC;
}

//result = fs_write(&wav_file, audio_samples, 4000 * sizeof(int16_t), &written);

errcode_t recorder_end(void)
{
    
    // 6. 用正确的大小更新WAV头部
    uapi_watchdog_kick(); // 定期踢狗
    LOG_INFO("6. Updating WAV header...");
    result = wav_update_header(&wav_file, &wav_header);
    // if (result != FS_OK)
    // {
    //     LOG_ERROR("Failed to update WAV header: %s", fs_result_str(result));
    //     fs_close(&wav_file);
    //     fs_unmount();
    //     return ERRCODE_FAIL;
    // }

    // 7. 关闭文件
    LOG_INFO("7. Closing WAV file...");
    uapi_watchdog_kick(); // 定期踢狗
    result = fs_close(&wav_file);
    if (result != FS_OK)
    {
        // Failed to
        LOG_ERROR("Close WAV file: %s", fs_result_str(result));
        fs_unmount();
        return ERRCODE_FAIL;
    }

    // 14. 卸载文件系统
    LOG_INFO("14. Unmounting file system");
    uapi_watchdog_kick(); // 定期踢狗
    result = fs_unmount();
    if (result != FS_OK)
    {
        // Failed to: %s", fs_result_str(result)
        LOG_ERROR("Unmount file system");
        return ERRCODE_FAIL;
    }

    return ERRCODE_SUCC;
}
