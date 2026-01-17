#ifndef FS_UTILS_H
#define FS_UTILS_H

#include "main.h"
#include "fatfs_ff.h"

/**
 * 文件系统操作结果代码
 */
typedef enum {
    FS_OK = 0,              // 操作成功
    FS_ERR_MOUNT_FAILED,    // 挂载失败
    FS_ERR_UNMOUNT_FAILED,  // 卸载失败
    FS_ERR_MKDIR_FAILED,    // 创建目录失败
    FS_ERR_FILE_OPEN,       // 文件打开失败
    FS_ERR_FILE_WRITE,      // 文件写入失败
    FS_ERR_FILE_READ,       // 文件读取失败
    FS_ERR_FILE_DELETE,     // 文件删除失败
    FS_ERR_DIR_OPEN,        // 目录打开失败
    FS_ERR_INVALID_PATH,    // 无效路径
    FS_ERR_ALREADY_MOUNTED, // 文件系统已挂载
    FS_ERR_NOT_MOUNTED,     // 文件系统未挂载
    FS_ERR_FORMAT_FAILED,   // 格式化失败
    FS_ERR_UNKNOWN          // 未知错误
} fs_result_t;

/**
 * 文件信息结构体
 */
typedef struct {
    char name[FF_MAX_LFN + 1];  // 文件名
    uint32_t size;              // 文件大小(字节)
    uint8_t is_dir;             // 是否为目录
    FILINFO raw_info;           // 原始FatFS文件信息
} fs_file_info_t;

/**
 * @brief 初始化文件系统
 * 主要进行初始化操作，但不挂载文件系统
 * 
 * @return fs_result_t 操作结果
 */
fs_result_t fs_init(void);

/**
 * @brief 挂载文件系统
 * 
 * @param format_if_needed 如果需要则格式化
 * @return fs_result_t 操作结果
 */
fs_result_t fs_mount(bool format_if_needed);

/**
 * @brief 卸载文件系统
 * 
 * @return fs_result_t 操作结果
 */
fs_result_t fs_unmount(void);

/**
 * @brief 检查文件系统是否已挂载
 * 
 * @return bool 如果已挂载返回true，否则false
 */
bool fs_is_mounted(void);

/**
 * @brief 格式化文件系统
 * 
 * @return fs_result_t 操作结果
 */
fs_result_t fs_format(void);

/**
 * @brief 创建目录
 * 
 * @param path 目录路径 (例如: "/music")
 * @return fs_result_t 操作结果
 */
fs_result_t fs_mkdir(const char *path);

/**
 * @brief 创建目录(递归)
 * 如果父目录不存在则创建
 * 
 * @param path 目录路径 (例如: "/music/2023/01")
 * @return fs_result_t 操作结果
 */
fs_result_t fs_mkdir_recursive(const char *path);

/**
 * @brief 检查文件或目录是否存在
 * 
 * @param path 文件或目录路径
 * @return bool 如果存在返回true，否则false
 */
bool fs_exists(const char *path);

/**
 * @brief 删除文件
 * 
 * @param path 文件路径
 * @return fs_result_t 操作结果
 */
fs_result_t fs_remove(const char *path);

/**
 * @brief 获取文件系统的总容量
 * 
 * @param total_kb 总容量(KB)
 * @return fs_result_t 操作结果
 */
fs_result_t fs_get_total_space(uint32_t *total_kb);

/**
 * @brief 获取文件系统的可用空间
 * 
 * @param free_kb 可用空间(KB)
 * @return fs_result_t 操作结果
 */
fs_result_t fs_get_free_space(uint32_t *free_kb);

/**
 * @brief 列出目录中的所有文件和子目录
 * 
 * @param path 目录路径
 * @param files 文件信息数组
 * @param max_count 数组最大容量
 * @param count 返回的文件和目录数量
 * @return fs_result_t 操作结果
 */
fs_result_t fs_list_dir(const char *path, fs_file_info_t *files, uint32_t max_count, uint32_t *count);

/**
 * @brief 创建或打开文件用于写入
 * 
 * @param path 文件路径
 * @param file 文件对象指针
 * @param append 是否追加模式(true: 追加, false: 覆盖)
 * @return fs_result_t 操作结果
 */
fs_result_t fs_open_write(const char *path, FIL *file, bool append);

/**
 * @brief 打开文件用于读取
 * 
 * @param path 文件路径
 * @param file 文件对象指针
 * @return fs_result_t 操作结果
 */
fs_result_t fs_open_read(const char *path, FIL *file);

/**
 * @brief 关闭文件
 * 
 * @param file 文件对象指针
 * @return fs_result_t 操作结果
 */
fs_result_t fs_close(FIL *file);

/**
 * @brief 写入数据到文件
 * 
 * @param file 文件对象指针
 * @param data 数据缓冲区
 * @param size 数据大小(字节)
 * @param written 实际写入的字节数
 * @return fs_result_t 操作结果
 */
fs_result_t fs_write(FIL *file, const void *data, uint32_t size, uint32_t *written);

/**
 * @brief 读取文件数据
 * 
 * @param file 文件对象指针
 * @param data 数据缓冲区
 * @param size 要读取的字节数
 * @param read 实际读取的字节数
 * @return fs_result_t 操作结果
 */
fs_result_t fs_read(FIL *file, void *data, uint32_t size, uint32_t *read);

/**
 * @brief 获取文件大小
 * 
 * @param file 文件对象指针
 * @return uint32_t 文件大小(字节)
 */
uint32_t fs_get_file_size(FIL *file);

/**
 * @brief 获取错误信息字符串
 * 
 * @param result 文件系统操作结果代码
 * @return const char* 错误信息字符串
 */
const char* fs_result_str(fs_result_t result);
fs_result_t fs_write_buffered(FIL *file, const void *data, uint32_t size, uint32_t *written);
#endif /* FS_UTILS_H */