#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <time.h>
#include <signal.h>
#include <syslog.h>
#include <dirent.h>
#include <libgen.h>

#define BUFFER_SIZE 1024
#define UPLOAD_INTERVAL 30
#define MAX_YUV_FILES 1000

volatile sig_atomic_t running = 1;

void handle_signal(int sig) {
    running = 0;
}

// 修改后的上传文件函数
int upload_file(int sock, const char *filename) {
    char buffer[BUFFER_SIZE] = {0};
    
    // 发送TYPE I命令切换到二进制模式
    if (send(sock, "TYPE I\r\n", 8, 0) < 0) {
        syslog(LOG_ERR, "Failed to send TYPE I command");
        return -1;
    }
    
    memset(buffer, 0, BUFFER_SIZE);
    if (read(sock, buffer, BUFFER_SIZE) <= 0) {
        syslog(LOG_ERR, "Failed to read TYPE I response");
        return -1;
    }
    
    // 打开文件
    FILE *file = fopen(filename, "rb");
    if (file == NULL) {
        syslog(LOG_ERR, "Error: Could not open file %s", filename);
        return -1;
    }

    // 获取文件大小
    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    // 获取纯文件名
    const char *filename_only = strrchr(filename, '/');
    filename_only = filename_only ? filename_only + 1 : filename;
    
    // 发送PUT命令
    snprintf(buffer, BUFFER_SIZE, "put %s\r\n", filename_only);  // 添加明确的结束符
    if (send(sock, buffer, strlen(buffer), 0) < 0) {
        syslog(LOG_ERR, "Failed to send PUT command");
        fclose(file);
        return -1;
    }
    
    // 等待服务器准备接收
    memset(buffer, 0, BUFFER_SIZE);
    if (read(sock, buffer, BUFFER_SIZE) <= 0) {
        syslog(LOG_ERR, "Failed to read server response");
        fclose(file);
        return -1;
    }
    if (strncmp(buffer, "150", 3) != 0) {
        syslog(LOG_ERR, "Server refused file transfer: %s", buffer);
        fclose(file);
        return -1;
    }
    // 发送文件内容
    size_t bytes_read;
    long total_sent = 0;
    // 在upload_file()函数中修改文件发送部分
    while ((bytes_read = fread(buffer, 1, BUFFER_SIZE, file)) > 0) {
        if (send(sock, buffer, bytes_read, 0) < 0) {
            syslog(LOG_ERR, "Failed to send file data");
            fclose(file);
            return -1;
        }
        total_sent += bytes_read;
        syslog(LOG_INFO, "Uploading %s: %.1f%%", filename, 100.0 * total_sent / file_size);
    }

    // 添加明确的传输结束标记
    const char *end_marker = "FILE_END_MARKER\r\n";
    if (send(sock, end_marker, strlen(end_marker), 0) < 0) {
        syslog(LOG_ERR, "Failed to send end marker");
        fclose(file);
        return -1;
    }
    
    fclose(file);
    // 等待传输完成确认
    memset(buffer, 0, BUFFER_SIZE);
    if (read(sock, buffer, BUFFER_SIZE) <= 0) {
        syslog(LOG_ERR, "Failed to read transfer confirmation");
        return -1;
    }
    if (strncmp(buffer, "226", 3) != 0) {
        syslog(LOG_ERR, "File transfer not confirmed by server: %s", buffer);
        return -1;
    }
    if (remove(filename) == 0) {
        syslog(LOG_INFO, "File %s uploaded and deleted successfully", filename);
    } else {
        syslog(LOG_ERR, "File %s uploaded but could not be deleted", filename);
        return -1;
    }
    
    return 0;
}

int upload_yuv_files(int sock, const char *dir_path) {
    DIR *dir;
    struct dirent *entry;
    int count = 0;
    
    if ((dir = opendir(dir_path)) == NULL) {
        syslog(LOG_ERR, "Could not open directory %s", dir_path);
        return -1;
    }
    
    while ((entry = readdir(dir)) != NULL && count < MAX_YUV_FILES) {
        if (strstr(entry->d_name, "yuv_frame_") == entry->d_name) {
            char filepath[1024];
            snprintf(filepath, sizeof(filepath), "%s/%s", dir_path, entry->d_name);
            
            if (upload_file(sock, filepath) == 0) {
                count++;
            }
        }
    }
    
    closedir(dir);
    return count;
}

int main(int argc, char const *argv[]) {
    // 设置为守护进程
    pid_t pid = fork();
    if (pid < 0) {
        exit(EXIT_FAILURE);
    }
    if (pid > 0) {
        exit(EXIT_SUCCESS);
    }
    
    if (setsid() < 0) {
        exit(EXIT_FAILURE);
    }
    
    signal(SIGTERM, handle_signal);
    signal(SIGINT, handle_signal);
    
    openlog("ftp_uploader", LOG_PID, LOG_DAEMON);
    
    if (argc != 5) {
        syslog(LOG_ERR, "Usage: %s <server_ip> <port> <txt_file_path> <yuv_files_directory>", argv[0]);
        return -1;
    }
    
    const char *txt_file = argv[3];
    const char *yuv_dir = argv[4];
    
    while (running) {
        int sock = 0;
        struct sockaddr_in serv_addr;
        
        if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
            syslog(LOG_ERR, "Socket creation error");
            sleep(UPLOAD_INTERVAL);
            continue;
        }
        
        serv_addr.sin_family = AF_INET;
        serv_addr.sin_port = htons(atoi(argv[2]));
        
        if (inet_pton(AF_INET, argv[1], &serv_addr.sin_addr) <= 0) {
            syslog(LOG_ERR, "Invalid address/ Address not supported");
            close(sock);
            sleep(UPLOAD_INTERVAL);
            continue;
        }
        
        if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
            syslog(LOG_ERR, "Connection Failed");
            close(sock);
            sleep(UPLOAD_INTERVAL);
            continue;
        }
        
        char buffer[BUFFER_SIZE] = {0};
        if (read(sock, buffer, BUFFER_SIZE) <= 0) {
            syslog(LOG_ERR, "Failed to read welcome message");
            close(sock);
            sleep(UPLOAD_INTERVAL);
            continue;
        }
        
        // 认证
        snprintf(buffer, BUFFER_SIZE, "USER anonymous\r\n");
        send(sock, buffer, strlen(buffer), 0);
        read(sock, buffer, BUFFER_SIZE);
        
        snprintf(buffer, BUFFER_SIZE, "PASS anonymous@\r\n");
        send(sock, buffer, strlen(buffer), 0);
        read(sock, buffer, BUFFER_SIZE);
        
        // 上传TXT文件
        if (access(txt_file, F_OK) == 0) {
            if (upload_file(sock, txt_file) < 0) {
                syslog(LOG_ERR, "Failed to upload txt file");
            }
        } else {
            syslog(LOG_WARNING, "Txt file %s does not exist", txt_file);
        }
        
        // 上传YUV文件
        int uploaded_yuv_count = upload_yuv_files(sock, yuv_dir);
        if (uploaded_yuv_count > 0) {
            syslog(LOG_INFO, "Successfully uploaded %d YUV files", uploaded_yuv_count);
        } else if (uploaded_yuv_count == 0) {
            syslog(LOG_INFO, "No YUV files found to upload");
        } else {
            syslog(LOG_ERR, "Error occurred while uploading YUV files");
        }
        
        close(sock);
        
        int remaining_time = UPLOAD_INTERVAL;
        while (remaining_time > 0 && running) {
            sleep(1);
            remaining_time--;
        }
    }
    
    syslog(LOG_INFO, "FTP uploader shutting down");
    closelog();
    return 0;
}