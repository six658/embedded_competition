#ifndef NOTEPAD_APP_H
#define NOTEPAD_APP_H

#include "fatfs_ff.h"

// 定义常量
#define NOTEPAD_MAX_FILENAME_LEN    64
#define NOTEPAD_MAX_CONTENT_LEN     4096
#define NOTEPAD_MAX_LINE_LEN        256

/**
 * @brief 初始化记事本应用
 * 创建存储笔记的目录（如果不存在）
 * @return FRESULT FatFs操作结果
 */
FRESULT notepad_init(void);

/**
 * @brief 创建新笔记
 * @param filename 笔记文件名
 * @param content 笔记内容
 * @return FRESULT FatFs操作结果
 */
FRESULT notepad_create_note(const char *filename, const char *content);

/**
 * @brief 读取笔记内容
 * @param filename 笔记文件名
 * @param content 用于存储读取内容的缓冲区
 * @param content_len 缓冲区大小
 * @return FRESULT FatFs操作结果
 */
FRESULT notepad_read_note(const char *filename, char *content, UINT content_len);

/**
 * @brief 列出所有笔记文件
 * @return FRESULT FatFs操作结果
 */
FRESULT notepad_list_notes(void);

/**
 * @brief 删除笔记文件
 * @param filename 笔记文件名
 * @return FRESULT FatFs操作结果
 */
FRESULT notepad_delete_note(const char *filename);

/**
 * @brief 追加内容到已有笔记
 * @param filename 笔记文件名
 * @param content 要追加的内容
 * @return FRESULT FatFs操作结果
 */
FRESULT notepad_append_note(const char *filename, const char *content);

/**
 * @brief 记事本应用程序演示函数
 * 展示记事本的基本功能
 */
void notepad_demo(void);

#endif /* NOTEPAD_APP_H */ 