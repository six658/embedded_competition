#include "fs_utils.h"
#include "log.h"
#include <string.h>

// 全局FatFs工作区对象
static FATFS g_fatfs;           // 文件系统对象
static bool g_fs_is_mounted = false; // 挂载状态标志

// 将FatFs错误码转换为我们自定义的文件系统错误码
static fs_result_t convert_fatfs_error(FRESULT fr) {
    switch (fr) {
        case FR_OK:
            return FS_OK;
        case FR_DISK_ERR:
        case FR_INT_ERR:
        case FR_INVALID_DRIVE:
        case FR_NOT_READY:
            return FS_ERR_MOUNT_FAILED;
        case FR_NO_FILE:
        case FR_NO_PATH:
            return FS_ERR_INVALID_PATH;
        case FR_DENIED:
        case FR_EXIST:
            return FS_ERR_FILE_OPEN;
        case FR_WRITE_PROTECTED:
        case FR_LOCKED:
            return FS_ERR_FILE_WRITE;
        case FR_INVALID_NAME:
            return FS_ERR_INVALID_PATH;
        case FR_MKFS_ABORTED:
            return FS_ERR_FORMAT_FAILED;
        case FR_NO_FILESYSTEM:
            return FS_ERR_MOUNT_FAILED;
        default:
            return FS_ERR_UNKNOWN;
    }
}

// 获取错误信息字符串
const char* fs_result_str(fs_result_t result) {
    switch (result) {
        case FS_OK:
            return "Success";
        case FS_ERR_MOUNT_FAILED:
            return "Mount failed";
        case FS_ERR_UNMOUNT_FAILED:
            return "Unmount failed";
        case FS_ERR_MKDIR_FAILED:
            return "Create directory failed";
        case FS_ERR_FILE_OPEN:
            return "File open failed";
        case FS_ERR_FILE_WRITE:
            return "File write failed";
        case FS_ERR_FILE_READ:
            return "File read failed";
        case FS_ERR_FILE_DELETE:
            return "File delete failed";
        case FS_ERR_DIR_OPEN:
            return "Directory open failed";
        case FS_ERR_INVALID_PATH:
            return "Invalid path";
        case FS_ERR_ALREADY_MOUNTED:
            return "File system already mounted";
        case FS_ERR_NOT_MOUNTED:
            return "File system not mounted";
        case FS_ERR_FORMAT_FAILED:
            return "Format failed";
        case FS_ERR_UNKNOWN:
            return "Unknown error";
        default:
            return "Undefined error";
    }
}

// 初始化文件系统
fs_result_t fs_init(void) {
    // FatFs不需要特别的初始化，这里主要是重置状态
    g_fs_is_mounted = false;
    LOG_INFO("File system utils initialized");
    return FS_OK;
}

// 挂载文件系统
fs_result_t fs_mount(bool format_if_needed) {
    FRESULT fr;

    // 检查是否已挂载
    if (g_fs_is_mounted) {
        LOG_INFO("File system already mounted");
        return FS_ERR_ALREADY_MOUNTED;
    }

    // 挂载文件系统
    LOG_INFO("Mounting file system...");
    fr = f_mount(&g_fatfs, "", 1); // 1表示立即挂载
    
    if (fr == FR_OK) {
        g_fs_is_mounted = true;
        LOG_INFO("File system mounted successfully");
        return FS_OK;
    } else {
        LOG_ERROR("File system mount failed, error code: %d", fr);

        // 如果挂载失败且错误是文件系统不存在，并且设置了格式化选项
        if (format_if_needed && fr == FR_NO_FILESYSTEM) {
            LOG_INFO("No file system detected, attempting to format SD card...");

#if FF_USE_MKFS
            BYTE work[FF_MAX_SS]; // 工作缓冲区
            fr = f_mkfs("", 0, work, sizeof(work));
            if (fr != FR_OK) {
                LOG_ERROR("SD card formatting failed, error code: %d", fr);
                return FS_ERR_FORMAT_FAILED;
            }
            LOG_INFO("SD card formatted successfully!");

            // 格式化后重新挂载
            fr = f_mount(&g_fatfs, "", 1);
            if (fr != FR_OK) {
                LOG_ERROR("Mount failed after formatting, error code: %d", fr);
                return FS_ERR_MOUNT_FAILED;
            }
            LOG_INFO("File system mounted successfully");
            g_fs_is_mounted = true;
            return FS_OK;
#else
            LOG_ERROR("Cannot format SD card, FF_USE_MKFS not enabled!");
            return FS_ERR_FORMAT_FAILED;
#endif
        }

        return convert_fatfs_error(fr);
    }
}

// 检查文件系统是否挂载
bool fs_is_mounted(void) {
    return g_fs_is_mounted;
}

// 卸载文件系统
fs_result_t fs_unmount(void) {
    if (!g_fs_is_mounted) {
        LOG_INFO("File system not mounted");
        return FS_ERR_NOT_MOUNTED;
    }

    LOG_INFO("Unmounting file system...");
    FRESULT fr = f_mount(0, "", 0);
    
    if (fr == FR_OK) {
        g_fs_is_mounted = false;
        LOG_INFO("File system unmounted");
        return FS_OK;
    } else {
        LOG_ERROR("Failed to unmount file system, error code: %d", fr);
        return FS_ERR_UNMOUNT_FAILED;
    }
}

// 格式化文件系统
fs_result_t fs_format(void) {
    // 确保文件系统已卸载
    if (g_fs_is_mounted) {
        LOG_INFO("Unmounting file system before format");
        fs_result_t result = fs_unmount();
        if (result != FS_OK) {
            return result;
        }
    }

    LOG_INFO("Formatting SD card...");

#if FF_USE_MKFS
    BYTE work[FF_MAX_SS]; // 工作缓冲区
    FRESULT fr = f_mkfs("", 0, work, sizeof(work));
    if (fr != FR_OK) {
        LOG_ERROR("SD card formatting failed, error code: %d", fr);
        return FS_ERR_FORMAT_FAILED;
    }
    LOG_INFO("SD card formatted successfully!");
    return FS_OK;
#else
    LOG_ERROR("Cannot format SD card, FF_USE_MKFS not enabled!");
    return FS_ERR_FORMAT_FAILED;
#endif
}

// 创建目录
fs_result_t fs_mkdir(const char *path) {
    if (!g_fs_is_mounted) {
        LOG_ERROR("File system not mounted");
        return FS_ERR_NOT_MOUNTED;
    }

    if (path == NULL || path[0] == '\0') {
        LOG_ERROR("Invalid directory path");
        return FS_ERR_INVALID_PATH;
    }

    LOG_DEBUG("Creating directory: %s", path);
    FRESULT fr = f_mkdir(path);
    
    // 如果目录已存在，也视为成功
    if (fr == FR_OK || fr == FR_EXIST) {
        LOG_DEBUG("Directory created or already exists: %s", path);
        return FS_OK;
    } else {
        LOG_ERROR("Failed to create directory: %s, error code: %d", path, fr);
        return FS_ERR_MKDIR_FAILED;
    }
}

// 递归创建目录
fs_result_t fs_mkdir_recursive(const char *path) {
    if (!g_fs_is_mounted) {
        LOG_ERROR("File system not mounted");
        return FS_ERR_NOT_MOUNTED;
    }

    if (path == NULL || path[0] == '\0') {
        LOG_ERROR("Invalid directory path");
        return FS_ERR_INVALID_PATH;
    }

    char temp_path[FF_MAX_LFN + 1];
    char *p;
    FRESULT fr;
    fs_result_t result;

    // 拷贝路径以便修改
    strncpy(temp_path, path, sizeof(temp_path) - 1);
    temp_path[sizeof(temp_path) - 1] = '\0';
    
    // 确保以'/'开头
    if (temp_path[0] != '/') {
        LOG_ERROR("Path must start with '/'");
        return FS_ERR_INVALID_PATH;
    }

    // 逐段创建目录
    for (p = temp_path + 1; *p; p++) {
        if (*p == '/') {
            char temp = *p;  // 保存原始字符
            *p = '\0';       // 临时终止字符串
            
            // 创建中间目录
            LOG_DEBUG("Creating directory in recursive path: %s", temp_path);
            fr = f_mkdir(temp_path);
            
            // 恢复路径分隔符
            *p = temp;
            
            // 如果不是因为目录已存在导致的错误，则报错返回
            if (fr != FR_OK && fr != FR_EXIST) {
                LOG_ERROR("Failed to create intermediate directory: %s, error code: %d", temp_path, fr);
                return FS_ERR_MKDIR_FAILED;
            }
        }
    }
    
    // 创建最后一级目录
    result = fs_mkdir(path);
    return result;
}

// 检查文件或目录是否存在
bool fs_exists(const char *path) {
    if (!g_fs_is_mounted || path == NULL || path[0] == '\0') {
        return false;
    }

    FILINFO fno;
    FRESULT fr = f_stat(path, &fno);
    return (fr == FR_OK);
}

// 删除文件
fs_result_t fs_remove(const char *path) {
    if (!g_fs_is_mounted) {
        LOG_ERROR("File system not mounted");
        return FS_ERR_NOT_MOUNTED;
    }

    if (path == NULL || path[0] == '\0') {
        LOG_ERROR("Invalid file path");
        return FS_ERR_INVALID_PATH;
    }

    LOG_DEBUG("Deleting file: %s", path);
    FRESULT fr = f_unlink(path);
    
    if (fr == FR_OK) {
        LOG_DEBUG("File deleted successfully: %s", path);
        return FS_OK;
    } else {
        LOG_ERROR("Failed to delete file: %s, error code: %d", path, fr);
        return FS_ERR_FILE_DELETE;
    }
}

// 获取文件系统总容量(KB)
fs_result_t fs_get_total_space(uint32_t *total_kb) {
    if (!g_fs_is_mounted) {
        LOG_ERROR("File system not mounted");
        return FS_ERR_NOT_MOUNTED;
    }

    if (total_kb == NULL) {
        LOG_ERROR("Invalid parameter");
        return FS_ERR_INVALID_PATH;
    }

    DWORD free_clusters;
    FATFS *fs;
    FRESULT fr = f_getfree("", &free_clusters, &fs);
    
    if (fr == FR_OK) {
        // 总扇区 = (总簇数 - 2) * 每簇扇区数
        // 假设每个扇区为512字节
        *total_kb = ((fs->n_fatent - 2) * fs->csize) / 2;
        return FS_OK;
    } else {
        LOG_ERROR("Failed to get file system capacity, error code: %d", fr);
        return convert_fatfs_error(fr);
    }
}

// 获取文件系统可用空间(KB)
fs_result_t fs_get_free_space(uint32_t *free_kb) {
    if (!g_fs_is_mounted) {
        LOG_ERROR("File system not mounted");
        return FS_ERR_NOT_MOUNTED;
    }

    if (free_kb == NULL) {
        LOG_ERROR("Invalid parameter");
        return FS_ERR_INVALID_PATH;
    }

    DWORD free_clusters;
    FATFS *fs;
    FRESULT fr = f_getfree("", &free_clusters, &fs);
    
    if (fr == FR_OK) {
        // 可用扇区 = 可用簇数 * 每簇扇区数
        // 假设每个扇区为512字节
        *free_kb = (free_clusters * fs->csize) / 2;
        return FS_OK;
    } else {
        LOG_ERROR("Failed to get free space, error code: %d", fr);
        return convert_fatfs_error(fr);
    }
}

// 列出目录中的所有文件和子目录
fs_result_t fs_list_dir(const char *path, fs_file_info_t *files, uint32_t max_count, uint32_t *count) {
    if (!g_fs_is_mounted) {
        LOG_ERROR("File system not mounted");
        return FS_ERR_NOT_MOUNTED;
    }

    if (path == NULL || path[0] == '\0' || files == NULL || count == NULL || max_count == 0) {
        LOG_ERROR("Invalid parameters");
        return FS_ERR_INVALID_PATH;
    }

    DIR dir;
    FILINFO fno;
    FRESULT fr;
    uint32_t file_count = 0;

    LOG_DEBUG("Listing directory contents: %s", path);
    fr = f_opendir(&dir, path);
    if (fr != FR_OK) {
        LOG_ERROR("Failed to open directory: %s, error code: %d", path, fr);
        return FS_ERR_DIR_OPEN;
    }

    while (1) {
        fr = f_readdir(&dir, &fno);
        if (fr != FR_OK || fno.fname[0] == 0) {
            break;  // 目录读取错误或结束
        }

        // 跳过"."和".."目录
        if (strcmp(fno.fname, ".") == 0 || strcmp(fno.fname, "..") == 0) {
            continue;
        }

        // 检查是否超出数组容量
        if (file_count >= max_count) {
            LOG_INFO("Directory entry count exceeds array capacity");
            break;
        }

        // 填充文件信息
        strncpy(files[file_count].name, fno.fname, sizeof(files[file_count].name) - 1);
        files[file_count].name[sizeof(files[file_count].name) - 1] = '\0'; // 确保字符串结束
        files[file_count].size = fno.fsize;
        files[file_count].is_dir = (fno.fattrib & AM_DIR) ? 1 : 0;
        files[file_count].raw_info = fno;
        file_count++;
    }

    f_closedir(&dir);
    *count = file_count;
    LOG_DEBUG("Found %d files/directories", file_count);
    return FS_OK;
}

// 创建或打开文件用于写入
fs_result_t fs_open_write(const char *path, FIL *file, bool append) {
    if (!g_fs_is_mounted) {
        LOG_ERROR("File system not mounted");
        return FS_ERR_NOT_MOUNTED;
    }

    if (path == NULL || path[0] == '\0' || file == NULL) {
        LOG_ERROR("Invalid parameters");
        return FS_ERR_INVALID_PATH;
    }

    BYTE mode = FA_WRITE;
    if (append) {
        // 追加模式：如果文件存在，打开并定位到末尾；如果不存在，创建新文件
        mode |= (FA_OPEN_ALWAYS);
    } else {
        // 覆盖模式：创建新文件，如果存在则清空
        mode |= (FA_CREATE_ALWAYS);
    }

    LOG_DEBUG("Opening file for writing: %s, mode: %s", path, append ? "append" : "overwrite");
    FRESULT fr = ff_open(file, path, mode);
    
    if (fr != FR_OK) {
        LOG_ERROR("Failed to open file: %s, error code: %d", path, fr);
        return FS_ERR_FILE_OPEN;
    }

    // 如果是追加模式，定位到文件末尾
    if (append) {
        fr = f_lseek(file, f_size(file));
        if (fr != FR_OK) {
            LOG_ERROR("Failed to seek to end of file, error code: %d", fr);
            f_close(file);
            return FS_ERR_FILE_OPEN;
        }
    }

    return FS_OK;
}

// 打开文件用于读取
fs_result_t fs_open_read(const char *path, FIL *file) {
    if (!g_fs_is_mounted) {
        LOG_ERROR("File system not mounted");
        return FS_ERR_NOT_MOUNTED;
    }

    if (path == NULL || path[0] == '\0' || file == NULL) {
        LOG_ERROR("Invalid parameters");
        return FS_ERR_INVALID_PATH;
    }

    LOG_DEBUG("Opening file for reading: %s", path);
    FRESULT fr = ff_open(file, path, FA_READ);
    
    if (fr != FR_OK) {
        LOG_ERROR("Failed to open file: %s, error code: %d", path, fr);
        return FS_ERR_FILE_OPEN;
    }

    return FS_OK;
}

// 关闭文件
fs_result_t fs_close(FIL *file) {
    if (!g_fs_is_mounted) {
        LOG_ERROR("File system not mounted");
        return FS_ERR_NOT_MOUNTED;
    }

    if (file == NULL) {
        LOG_ERROR("Invalid file object");
        return FS_ERR_INVALID_PATH;
    }

    LOG_DEBUG("Closing file");
    FRESULT fr = f_close(file);
    
    if (fr != FR_OK) {
        LOG_ERROR("Failed to close file, error code: %d", fr);
        return convert_fatfs_error(fr);
    }

    return FS_OK;
}

// 写入数据到文件
fs_result_t fs_write(FIL *file, const void *data, uint32_t size, uint32_t *written) {
    if (!g_fs_is_mounted) {
        LOG_ERROR("File system not mounted");
        return FS_ERR_NOT_MOUNTED;
    }

    if (file == NULL || data == NULL || written == NULL) {
        LOG_ERROR("Invalid parameters");
        return FS_ERR_INVALID_PATH;
    }

    LOG_DEBUG("Writing %u bytes to file", size);
    UINT bw;
    FRESULT fr = f_write(file, data, size, &bw);
    
    if (fr != FR_OK) {
        LOG_ERROR("Failed to write to file, error code: %d", fr);
        return FS_ERR_FILE_WRITE;
    }

    *written = bw;
    
    // 检查是否全部写入
    if (bw != size) {
        LOG_INFO("Could not write all data, requested: %u, written: %u", size, bw);
    }

    // 确保数据写入到存储设备
    f_sync(file);

    return FS_OK;
}
// 添加缓冲写入函数，减少同步频率
fs_result_t fs_write_buffered(FIL *file, const void *data, uint32_t size, uint32_t *written)
{
    if (!g_fs_is_mounted)
    {
        LOG_ERROR("File system not mounted");
        return FS_ERR_NOT_MOUNTED;
    }

    if (file == NULL || data == NULL || written == NULL)
    {
        LOG_ERROR("Invalid parameters");
        return FS_ERR_INVALID_PATH;
    }

    UINT bw;
    FRESULT fr = f_write(file, data, size, &bw);

    if (fr != FR_OK)
    {
        LOG_ERROR("Failed to write to file, error code: %d", fr);
        return FS_ERR_FILE_WRITE;
    }

    *written = bw;

    // 只在大块写入时同步，减少SD卡访问频率
    if (size >= 32768)
    { // 32KB以上才同步
        f_sync(file);
    }

    return FS_OK;
}

// 添加强制同步函数
fs_result_t fs_sync(FIL *file)
{
    if (!g_fs_is_mounted || file == NULL)
    {
        return FS_ERR_NOT_MOUNTED;
    }

    FRESULT fr = f_sync(file);
    return (fr == FR_OK) ? FS_OK : FS_ERR_FILE_WRITE;
}
// 读取文件数据
fs_result_t fs_read(FIL *file, void *data, uint32_t size, uint32_t *read) {
    if (!g_fs_is_mounted) {
        LOG_ERROR("File system not mounted");
        return FS_ERR_NOT_MOUNTED;
    }

    if (file == NULL || data == NULL || read == NULL) {
        LOG_ERROR("Invalid parameters");
        return FS_ERR_INVALID_PATH;
    }

    LOG_DEBUG("Reading %u bytes from file", size);
    UINT br;
    FRESULT fr = f_read(file, data, size, &br);
    
    if (fr != FR_OK) {
        LOG_ERROR("Failed to read from file, error code: %d", fr);
        return FS_ERR_FILE_READ;
    }

    *read = br;
    
    // 如果读取的字节数小于请求字节数，可能是到达了文件末尾
    if (br < size) {
        LOG_DEBUG("Incomplete file read, possibly reached EOF, requested: %u, read: %u", size, br);
    }

    return FS_OK;
}

// 获取文件大小
uint32_t fs_get_file_size(FIL *file) {
    if (!g_fs_is_mounted || file == NULL) {
        return 0;
    }
    
    return f_size(file);
} 