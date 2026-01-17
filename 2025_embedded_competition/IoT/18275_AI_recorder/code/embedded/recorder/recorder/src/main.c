#include "recorder_includes.h"
uint8_t RECORDER_STATE = RECORDER_STATE_IDLE;
uint8_t sle_send_state = 0;
/**
 * @brief SD卡写入任务
 * 负责将录音数据写入SD卡
 * 优先级最高
 * @param arg 任务参数（未使用）
 */
static void sd_write_task(const char *arg)
{
    unused(arg);

    // 初始化按钮
    LOG_INFO("Initializing buttons...");
    button_init();
    uapi_watchdog_kick(); // 定期踢狗
    while (1)
    {
        if (RECORDER_STATE == 0)
        { 
            osal_kthread_lock();
            osal_msleep(50);
            uapi_watchdog_kick(); // 定期踢狗
            osal_kthread_unlock();
                // 初始值为0，按键中断修改为1
        }
        else if (RECORDER_STATE == 1)
        { // 准备写入录音数据阶段
            // 挂载文件系统，打开文件，创建wav文件头
            recorder_ready();
            RECORDER_STATE = 2;
        }
        else if (RECORDER_STATE == 2)
        {
            osal_msleep(10);//线程2开始执行
            uapi_i2s_read_start(SIO_BUS_0);
            RECORDER_STATE = 3;
        }
        else if (RECORDER_STATE == 3)
        {
            // 写入录音阶段
            // 按键中断修改为3
            osal_printk("Writing to SD card now\r\n");
            osal_msleep(500);
            osal_printk("i2s_dma_slave_task running...\r\n"); // 任务运行中
            osal_msleep(500);
            // uapi_watchdog_kick();
        }
        else if (RECORDER_STATE == 4)
        {
            // 结束写入，更新wav文件头，关闭文件。
            stop_i2s_task();//释放i2s资源
            recorder_end();
            RECORDER_STATE = 5;
            sle_send_state = 1;
        }
        else if (RECORDER_STATE == 5){
            osal_msleep(500);
        }
    }
}

/**
 * @brief I2S录音任务
 * 负责从I2S接口录制音频数据
 * 优先级第二
 * @param arg 任务参数（未使用）
 */
static void i2s_record_task(const char *arg)
{
    unused(arg);
    while (1)
    {
        if (RECORDER_STATE == 2)
        {
            i2s_task_init();
            break;
        }
        else{
            osal_msleep(50);
        }
    }
    while (1)
    {
        
        
        uapi_watchdog_kick(); // 踢狗
        if (RECORDER_STATE == 5)
        {
            osal_msleep(1000);
        }
        if (!(osal_event_read(&g_i2s_dma_id, I2S_DMA_TRANSFER_EVENT, 0x500,
                              OSAL_WAITMODE_AND | OSAL_WAITMODE_CLR)))
        {
            continue;
        }
        // 使用环形缓冲区管理器获取就绪的缓冲区
        uint32_t *buffer_ptr = NULL;
        uint32_t buffer_size = 0;
        int32_t buffer_index = i2s_ring_buffer_get_next_ready(&buffer_ptr, &buffer_size);
        
        if (buffer_index >= 0 && buffer_ptr != NULL) {
            // 写入文件
            osal_kthread_lock();
            errcode_t write_result = fs_write(&wav_file, buffer_ptr, buffer_size, &written);
            osal_kthread_unlock();
            
            // 标记缓冲区已处理
            i2s_ring_buffer_mark_processed(buffer_index);
            
            if (write_result != ERRCODE_SUCC) {
                osal_printk("Failed to write audio data to file, error: %d\r\n", write_result);
            } else {
                osal_printk("Successfully wrote buffer %d (%d bytes)\r\n", buffer_index, written);
            }
        }
    }
}

/**
 * @brief SLE上传任务
 * 负责通过SLE接口上传录音文件
 * 优先级最低
 * @param arg 任务参数（未使用）
 */
static void sle_upload_task(const char *arg)
{
    unused(arg);
    //sle server初始化
    while(1){
        if (sle_send_state == 1)
        {
            break;
        }
        else{
            osal_msleep(50);
        }
    }
        sle_my_server_init(ssaps_server_read_request_cbk, ssaps_server_write_request_cbk);
        sle_my_server_adv_announce_init();
        //uart例程那边还有个重连机制的

        // 初始化文件系统并挂载
        fs_result_t fs_result = fs_init();
        if (fs_result != FS_OK) {
            osal_printk("File system init failed: %s\r\n", fs_result_str(fs_result));
            return;
        }
        
        fs_result = fs_mount(false);
        if (fs_result != FS_OK) {
            osal_printk("File system mount failed: %s\r\n", fs_result_str(fs_result));
            return;
        }
        
        // 打开录音文件进行读取
        FIL audio_file;
        fs_result = fs_open_read("test_audio.wav", &audio_file);
        if (fs_result != FS_OK) {
            osal_printk("Failed to open audio file: %s\r\n", fs_result_str(fs_result));
            fs_unmount();
            return;
        }
        
        uint32_t file_size = fs_get_file_size(&audio_file);
        osal_printk("Audio file size: %d bytes\r\n", file_size);
        
        uint8_t audio_buffer[512];
        uint32_t bytes_read = 0;
        uint32_t total_sent = 0;
        errcode_t ret;
        
        osal_msleep(60);
        
        while(1)
        {
            if(!sle_my_client_is_connected()){
                osal_printk("client not connected...\r\n");
                server_send_time = 0;
                osal_msleep(200);
                continue;
            }
            
            // 读取音频文件数据
            fs_result = fs_read(&audio_file, audio_buffer, sizeof(audio_buffer), &bytes_read);
            if (fs_result != FS_OK) {
                osal_printk("Failed to read audio file: %s\r\n", fs_result_str(fs_result));
                break;
            }
            
            // 如果读取到数据末尾，文件传输完成
             if (bytes_read == 0) {
                 osal_printk("File transmission completed, total sent: %d bytes\r\n", total_sent);
                 break;
             }
            
            // 发送音频数据
            ret = sle_server_send_report_by_handle(audio_buffer, bytes_read);
            if(ret == ERRCODE_SUCC){
                total_sent += bytes_read;
                osal_printk("server send time:%d, sent %d bytes, total: %d\r\n", 
                           ++server_send_time, bytes_read, total_sent);
            }
            else{
                osal_printk("send fail errcode:%08x\r\n",ret);
            }
            
            osal_msleep(5);//系统休眠一下，另外另一边的连接间隔是12.5ms，也就是1s发80次,这里算是再验证一下21这边的底层
        }
        
        // 清理资源
        fs_close(&audio_file);
        fs_unmount();
    
}

/**
 * @brief 录音器入口函数
 * 创建并启动录音器相关的多个任务：SD卡写入、I2S录音、SLE上传
 */
static void recorder_entry(void)
{
    osal_task *sd_write_task_handle = NULL;
    osal_task *i2s_record_task_handle = NULL;
    osal_task *sle_upload_task_handle = NULL;
    
    osal_kthread_lock();

    // 创建SD卡写入任务
    sd_write_task_handle = osal_kthread_create((osal_kthread_handler)sd_write_task, 0, "SDWriteTask", SD_WRITE_TASK_STACK_SIZE);
    if (sd_write_task_handle != NULL) {
        osal_kthread_set_priority(sd_write_task_handle, SD_WRITE_TASK_PRIO);
    }

    // 创建I2S录音任务
    i2s_record_task_handle = osal_kthread_create((osal_kthread_handler)i2s_record_task, 0, "I2SRecordTask", I2S_RECORD_TASK_STACK_SIZE);
    if (i2s_record_task_handle != NULL) {
        osal_kthread_set_priority(i2s_record_task_handle, I2S_RECORD_TASK_PRIO);
    }

    // 创建SLE上传任务
    sle_server_dev_register_cbks();
    sle_upload_task_handle = osal_kthread_create((osal_kthread_handler)sle_upload_task, 0, "SLEUploadTask", SLE_UPLOAD_TASK_STACK_SIZE);
    if (sle_upload_task_handle != NULL) {
        osal_kthread_set_priority(sle_upload_task_handle, SLE_UPLOAD_TASK_PRIO);
    }

    osal_kthread_unlock();
}

// 运行录音器入口函数
app_run(recorder_entry);