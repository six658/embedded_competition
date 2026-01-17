#include <string.h>
#include <stdio.h>
#include "soc_osal.h"
#include "fatfs_ff.h"

// 定义常量
#define NOTEPAD_MAX_FILENAME_LEN    64
#define NOTEPAD_MAX_CONTENT_LEN     4096
#define NOTEPAD_MAX_LINE_LEN        256

// 记事本文件存储的基本路径
#define NOTEPAD_BASE_PATH           "/NOTES"

/**
 * @brief 初始化记事本应用
 * 创建存储笔记的目录（如果不存在）
 * @return FRESULT FatFs操作结果
 */
FRESULT notepad_init(void)
{
    FRESULT fr;
    
    // 1. 确保基本目录存在
    fr = f_mkdir(NOTEPAD_BASE_PATH);
    if (fr == FR_OK || fr == FR_EXIST) {
        osal_printk("[Notepad] 初始化成功，笔记存储目录: %s\r\n", NOTEPAD_BASE_PATH);
        return FR_OK;
    } else {
        osal_printk("[Notepad] 错误: 无法创建笔记存储目录! 错误码: %d\r\n", fr);
        return fr;
    }
}

/**
 * @brief 创建新笔记
 * @param filename 笔记文件名
 * @param content 笔记内容
 * @return FRESULT FatFs操作结果
 */
FRESULT notepad_create_note(const char *filename, const char *content)
{
    FRESULT fr;
    FIL file;
    UINT bw;
    char filepath[NOTEPAD_MAX_FILENAME_LEN];
    
    if (strlen(filename) == 0) {
        osal_printk("[Notepad] 错误: 文件名不能为空!\r\n");
        return FR_INVALID_NAME;
    }
    
    // 构建完整的文件路径
    snprintf(filepath, sizeof(filepath), "%s/%s.txt", NOTEPAD_BASE_PATH, filename);
    
    // 创建并打开文件
    fr = ff_open(&file, filepath, FA_CREATE_ALWAYS | FA_WRITE);
    if (fr != FR_OK) {
        osal_printk("[Notepad] 错误: 无法创建笔记文件! 错误码: %d\r\n", fr);
        return fr;
    }
    
    // 写入内容
    fr = f_write(&file, content, strlen(content), &bw);
    if (fr != FR_OK || bw != strlen(content)) {
        osal_printk("[Notepad] 错误: 写入笔记内容失败! 错误码: %d\r\n", fr);
        f_close(&file);
        return fr;
    }
    
    // 关闭文件
    f_close(&file);
    osal_printk("[Notepad] 笔记已保存: %s\r\n", filepath);
    
    return FR_OK;
}

/**
 * @brief 读取笔记内容
 * @param filename 笔记文件名
 * @param content 用于存储读取内容的缓冲区
 * @param content_len 缓冲区大小
 * @return FRESULT FatFs操作结果
 */
FRESULT notepad_read_note(const char *filename, char *content, UINT content_len)
{
    FRESULT fr;
    FIL file;
    UINT br;
    char filepath[NOTEPAD_MAX_FILENAME_LEN];
    
    if (content == NULL || content_len == 0) {
        osal_printk("[Notepad] 错误: 无效的内容缓冲区!\r\n");
        return FR_INVALID_PARAMETER;
    }
    
    // 清空内容缓冲区
    memset(content, 0, content_len);
    
    // 构建完整的文件路径
    snprintf(filepath, sizeof(filepath), "%s/%s.txt", NOTEPAD_BASE_PATH, filename);
    
    // 打开文件
    fr = ff_open(&file, filepath, FA_READ);
    if (fr != FR_OK) {
        osal_printk("[Notepad] 错误: 无法打开笔记文件! 错误码: %d\r\n", fr);
        return fr;
    }
    
    // 读取内容
    fr = f_read(&file, content, content_len - 1, &br);
    if (fr != FR_OK) {
        osal_printk("[Notepad] 错误: 读取笔记内容失败! 错误码: %d\r\n", fr);
        f_close(&file);
        return fr;
    }
    
    // 确保字符串以NULL结尾
    content[br] = '\0';
    
    // 关闭文件
    f_close(&file);
    osal_printk("[Notepad] 笔记已读取: %s (%u 字节)\r\n", filepath, br);
    
    return FR_OK;
}

/**
 * @brief 列出所有笔记文件
 * @return FRESULT FatFs操作结果
 */
FRESULT notepad_list_notes(void)
{
    FRESULT fr;
    DIR dir;
    FILINFO fno;
    int note_count = 0;
    
    osal_printk("[Notepad] 笔记列表:\r\n");
    osal_printk("----------------------------------------\r\n");
    
    // 打开笔记目录
    fr = f_opendir(&dir, NOTEPAD_BASE_PATH);
    if (fr != FR_OK) {
        osal_printk("[Notepad] 错误: 无法打开笔记目录! 错误码: %d\r\n", fr);
        return fr;
    }
    
    // 逐个读取目录项
    while (1) {
        fr = f_readdir(&dir, &fno);
        if (fr != FR_OK || fno.fname[0] == 0) break;
        
        // 跳过子目录，只显示文件
        if (!(fno.fattrib & AM_DIR)) {
            // 获取文件的创建日期和时间
            WORD created_date = fno.fdate;
            WORD created_time = fno.ftime;
            
            int year = ((created_date >> 9) & 0x7F) + 1980;
            int month = (created_date >> 5) & 0x0F;
            int day = created_date & 0x1F;
            
            int hour = (created_time >> 11) & 0x1F;
            int minute = (created_time >> 5) & 0x3F;
            
            osal_printk("  [%02d-%02d-%04d %02d:%02d] %s (%lu 字节)\r\n", 
                      day, month, year, hour, minute,
                      fno.fname, fno.fsize);
            
            note_count++;
        }
    }
    
    f_closedir(&dir);
    
    if (note_count == 0) {
        osal_printk("  (无笔记)\r\n");
    }
    
    osal_printk("----------------------------------------\r\n");
    osal_printk("共 %d 个笔记文件\r\n", note_count);
    
    return FR_OK;
}

/**
 * @brief 删除笔记文件
 * @param filename 笔记文件名
 * @return FRESULT FatFs操作结果
 */
FRESULT notepad_delete_note(const char *filename)
{
    FRESULT fr;
    char filepath[NOTEPAD_MAX_FILENAME_LEN];
    
    // 构建完整的文件路径
    snprintf(filepath, sizeof(filepath), "%s/%s.txt", NOTEPAD_BASE_PATH, filename);
    
    // 删除文件
    fr = f_unlink(filepath);
    if (fr != FR_OK) {
        osal_printk("[Notepad] 错误: 无法删除笔记文件! 错误码: %d\r\n", fr);
        return fr;
    }
    
    osal_printk("[Notepad] 笔记已删除: %s\r\n", filepath);
    return FR_OK;
}

/**
 * @brief 追加内容到已有笔记
 * @param filename 笔记文件名
 * @param content 要追加的内容
 * @return FRESULT FatFs操作结果
 */
FRESULT notepad_append_note(const char *filename, const char *content)
{
    FRESULT fr;
    FIL file;
    UINT bw;
    char filepath[NOTEPAD_MAX_FILENAME_LEN];
    
    // 构建完整的文件路径
    snprintf(filepath, sizeof(filepath), "%s/%s.txt", NOTEPAD_BASE_PATH, filename);
    
    // 以追加模式打开文件
    fr = ff_open(&file, filepath, FA_OPEN_APPEND | FA_WRITE);
    if (fr != FR_OK) {
        osal_printk("[Notepad] 错误: 无法打开笔记文件进行追加! 错误码: %d\r\n", fr);
        return fr;
    }
    
    // 追加换行符和内容
    const char *newline = "\r\n";
    fr = f_write(&file, newline, strlen(newline), &bw);
    if (fr != FR_OK) {
        f_close(&file);
        return fr;
    }
    
    // 写入内容
    fr = f_write(&file, content, strlen(content), &bw);
    if (fr != FR_OK || bw != strlen(content)) {
        osal_printk("[Notepad] 错误: 追加笔记内容失败! 错误码: %d\r\n", fr);
        f_close(&file);
        return fr;
    }
    
    // 关闭文件
    f_close(&file);
    osal_printk("[Notepad] 内容已追加到笔记: %s\r\n", filepath);
    
    return FR_OK;
}

/**
 * @brief 记事本应用程序演示函数
 * 展示记事本的基本功能
 */
void notepad_demo(void)
{
    FRESULT fr;
    char buffer[NOTEPAD_MAX_CONTENT_LEN];
    
    osal_printk("\r\n========== 记事本应用程序演示 ==========\r\n\r\n");
    
    // 初始化记事本应用
    fr = notepad_init();
    if (fr != FR_OK) {
        osal_printk("[Notepad Demo] 记事本初始化失败，无法继续演示!\r\n");
        return;
    }
    
    // 1. 创建一个笔记
    osal_printk("\r\n[步骤 1] 创建一个新笔记\r\n");
    fr = notepad_create_note("meeting", "项目会议记录：\r\n1. 讨论了SD卡文件系统实现\r\n2. 计划开发记事本应用\r\n3. 安排下周任务");
    if (fr != FR_OK) return;
    
    // 2. 列出所有笔记
    osal_printk("\r\n[步骤 2] 列出现有笔记\r\n");
    fr = notepad_list_notes();
    if (fr != FR_OK) return;
    
    // 3. 读取刚创建的笔记
    osal_printk("\r\n[步骤 3] 读取刚创建的笔记\r\n");
    fr = notepad_read_note("meeting", buffer, sizeof(buffer));
    if (fr != FR_OK) return;
    osal_printk("笔记内容:\r\n----------------------------------------\r\n%s\r\n----------------------------------------\r\n", buffer);
    
    // 4. 再创建一个新笔记
    osal_printk("\r\n[步骤 4] 创建第二个笔记\r\n");
    fr = notepad_create_note("todo", "待办事项：\r\n- 完成SD卡驱动\r\n- 实现文件系统\r\n- 开发应用程序");
    if (fr != FR_OK) return;
    
    // 5. 追加内容到第一个笔记
    osal_printk("\r\n[步骤 5] 向第一个笔记追加内容\r\n");
    fr = notepad_append_note("meeting", "4. 讨论了存储空间优化");
    if (fr != FR_OK) return;
    
    // 6. 再次读取第一个笔记，验证内容已追加
    osal_printk("\r\n[步骤 6] 再次读取第一个笔记，验证内容已追加\r\n");
    fr = notepad_read_note("meeting", buffer, sizeof(buffer));
    if (fr != FR_OK) return;
    osal_printk("笔记内容:\r\n----------------------------------------\r\n%s\r\n----------------------------------------\r\n", buffer);
    
    // 7. 列出所有笔记
    osal_printk("\r\n[步骤 7] 列出所有笔记\r\n");
    fr = notepad_list_notes();
    if (fr != FR_OK) return;
    
    // 8. 删除第二个笔记
    osal_printk("\r\n[步骤 8] 删除第二个笔记\r\n");
    fr = notepad_delete_note("todo");
    if (fr != FR_OK) return;
    
    // 9. 再次列出所有笔记，验证删除成功
    osal_printk("\r\n[步骤 9] 再次列出笔记，验证删除成功\r\n");
    fr = notepad_list_notes();
    if (fr != FR_OK) return;
    
    osal_printk("\r\n========== 记事本演示完成 ==========\r\n");
} 