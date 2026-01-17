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
#include <dirent.h>
#include <ctype.h>

#define PORT 21
#define BUFFER_SIZE 1024

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <string.h>

// 如果系统没有memmem，提供兼容实现
#ifndef HAVE_MEMMEM
void *memmem(const void *haystack, size_t haystacklen, 
            const void *needle, size_t needlelen) {
    if (needlelen == 0) return (void *)haystack;
    if (haystacklen < needlelen) return NULL;
    
    const char *h = haystack;
    const char *n = needle;
    const char *end = h + haystacklen - needlelen + 1;
    
    for (; h < end; h++) {
        if (*h == *n && memcmp(h, n, needlelen) == 0) {
            return (void *)h;
        }
    }
    return NULL;
}
#endif

int main() {
    int server_fd, new_socket;
    struct sockaddr_in address;
    int opt = 1;
    int addrlen = sizeof(address);
    char buffer[BUFFER_SIZE] = {0};
    
    // 创建socket文件描述符
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }
    
    // 设置socket选项
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, &opt, sizeof(opt))) {
        perror("setsockopt");
        exit(EXIT_FAILURE);
    }
    
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);
    
    // 绑定socket到端口
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind failed");
        exit(EXIT_FAILURE);
    }
    
    // 监听连接
    if (listen(server_fd, 3) < 0) {
        perror("listen");
        exit(EXIT_FAILURE);
    }
    
    printf("FTP Server listening on port %d...\n", PORT);
    
    while(1) {
        // 接受连接
        if ((new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
            perror("accept");
            continue;
        }
        
        printf("New connection from %s\n", inet_ntoa(address.sin_addr));
        
        // 发送欢迎消息
        const char *welcome_msg = "220 Welcome to Simple FTP Server\r\n";
        send(new_socket, welcome_msg, strlen(welcome_msg), 0);
        
        // 处理客户端命令
        while(1) {
            memset(buffer, 0, BUFFER_SIZE);
            int valread = read(new_socket, buffer, BUFFER_SIZE);
            
            if (valread <= 0) {
                printf("Client disconnected\n");
                break;
            }
            
            printf("Received: %s", buffer);
            
            // 处理命令
            if (strncmp(buffer, "USER", 4) == 0) {
                const char *response = "331 User name okay, need password\r\n";
                send(new_socket, response, strlen(response), 0);
            }
            else if (strncmp(buffer, "PASS", 4) == 0) {
                const char *response = "230 User logged in, proceed\r\n";
                send(new_socket, response, strlen(response), 0);
            }
            else if (strncmp(buffer, "QUIT", 4) == 0) {
                const char *response = "221 Goodbye\r\n";
                send(new_socket, response, strlen(response), 0);
                break;
            }
            else if (strncmp(buffer, "TYPE I", 5) == 0) {
                const char *response = "200 Switching to Binary mode\r\n";
                send(new_socket, response, strlen(response), 0);
            }
            else if (strncmp(buffer, "put ", 4) == 0) {
                // 提取文件名
                char filename[100];
                sscanf(buffer + 4, "%s", filename);
                
                // 创建/打开文件
                char filepath[1024];
                snprintf(filepath, sizeof(filepath), "/www/wwwroot/AAAA/scanphotos/%s", filename);

                // 确保目录存在
                mkdir("/www/wwwroot/AAAA/scanphotos", 0755);

                FILE *file = fopen(filepath, "wb");
                if (file == NULL) {
                    perror("fopen failed");
                    const char *error = "550 Could not create file\r\n";
                    send(new_socket, error, strlen(error), 0);
                    continue;
                }

                // 发送准备接收的响应
                const char *response = "150 Opening data connection for file upload\r\n";
                send(new_socket, response, strlen(response), 0);

                // 替换原来的文件接收循环
                int bytes_received;
                long total_received = 0;
                int transfer_complete = 0;

                // 在文件接收循环中
                const char *end_marker = "FILE_END_MARKER\r\n";
                int marker_len = strlen(end_marker);

                while (1) {
                    bytes_received = read(new_socket, buffer, BUFFER_SIZE);
                    
                    if (bytes_received <= 0) {
                        if (bytes_received == 0) {
                            printf("Client closed connection\n");
                            transfer_complete = 1;
                        }
                        break;
                    }

                    // 检查结束标记
                    if (bytes_received >= marker_len && 
                        memmem(buffer, bytes_received, end_marker, marker_len) != NULL) {
                        // 提取结束标记前的数据
                        void *marker_pos = memmem(buffer, bytes_received, end_marker, marker_len);
                        size_t data_len = (char*)marker_pos - buffer;
                        fwrite(buffer, 1, data_len, file);
                        total_received += data_len;
                        transfer_complete = 1;
                        break;
                    }

                    fwrite(buffer, 1, bytes_received, file);
                    total_received += bytes_received;
                }

                fclose(file);

                if (transfer_complete) {
                    printf("Successfully received %ld bytes for %s\n", total_received, filename);
                    const char *response = "226 File transfer complete\r\n";
                    send(new_socket, response, strlen(response), 0);
                } else {
                    printf("File transfer failed or incomplete\n");
                    unlink(filepath); // 删除不完整的文件
                }
            }
            else {
                const char *response = "500 Command not recognized\r\n";
                send(new_socket, response, strlen(response), 0);
            }
        }
        
        close(new_socket);
    }
    
    close(server_fd);
    return 0;
}