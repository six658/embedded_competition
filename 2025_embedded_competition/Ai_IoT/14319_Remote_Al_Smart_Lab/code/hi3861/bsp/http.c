#include "http.h"

#define HTTPC_DEMO_RECV_BUFSIZE 512  // 接收缓冲区大小
#define MAX_FILE_SIZE 5120           // 文件数据缓冲区大小
#define HTTP_PORT 80               // 服务器端口号

const char *g_request_template = "GET %s HTTP/1.1\r\nHost: %s\r\nConnection: close\r\n\r\n";
static const char *g_request_template_1 = "GET %s HTTP/1.1\r\n"
                                        "Host: %s\r\n"
                                        "Connection: close\r\n"
                                        "\r\n";
int extract_data_field(const char *json, char *output, size_t output_size) {
    const char *data_key = "\"data\":";
    char *data_start = strstr(json, data_key);

    if (!data_start) {
        printf("未找到 \"data\" 字段\n");
        return -1;
    }

    data_start += strlen(data_key); // 跳过 "data": 部分

    // 跳过可能的空格
    while (*data_start == ' ' || *data_start == '\t') {
        data_start++;
    }

    // 判断是否为 null
    if (strncmp(data_start, "null", 4) == 0) {
        strncpy(output, "null", output_size - 1);
        output[output_size - 1] = '\0';
        return 0;
    }

    // 判断是否为字符串
    if (*data_start == '"') {
        data_start++; // 跳过第一个引号
        char *data_end = strchr(data_start, '"');
        if (!data_end) {
            printf("未找到字符串结束引号\n");
            return -1;
        }

        size_t data_length = data_end - data_start;
        if (data_length >= output_size) {
            printf("输出缓冲区不足\n");
            return -1;
        }

        strncpy(output, data_start, data_length);
        output[data_length] = '\0';
        return 0;
    }

    printf("未知的 \"data\" 字段格式\n");
    return -1;
}

/**
 * HTTP GET 请求函数
 * @param url 输入的完整 URL
 * @param output_url 输出的 URL，保存返回的 URL 或 null
 * @param output_size 输出缓冲区大小
 * @return 请求成功返回 0，失败返回 -1
 */
int http_server_get(const char *url, char *output_url, size_t output_size,char *file_data) {
    if (url == NULL) {
        printf("URL 为空\n");
        return -1;
    }

    // 解析 URL，提取主机地址和路径
    char host[128] = {0};
    char path[256] = {0};
    int port = 9999;  // 默认端口号

    // 解析带端口的 URL，例如 http://121.43.93.88:9999/success
    if (sscanf(url, "http://%127[^:/]:%d/%255[^\n]", host, &port, path) != 3) {
        printf("URL 解析失败\n");
        return -1;
    }

    printf("Host: %s\n", host);
    printf("Port: %d\n", port);
    printf("Path: /%s\n", path);

    // 创建 socket
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        printf("Socket 创建失败\n");
        return -1;
    }

    // 设置服务器地址结构
    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);

    // 将字符串形式的 IP 地址转换为网络字节序的二进制表示
    if (inet_pton(AF_INET, host, &server_addr.sin_addr) <= 0) {
        printf("无效的 IP 地址: %s\n", host);
        close(sock);
        return -1;
    }

    // 连接服务器
    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        printf("连接服务器失败\n");
        close(sock);
        return -1;
    }
    printf("连接成功\n");

    // 修正路径，确保以 '/' 开头
    char corrected_path[256] = {0};
    if (path[0] != '/') {
        snprintf(corrected_path, sizeof(corrected_path), "/%s", path);  // 如果路径不以 '/' 开头，则加上 '/'
    } else {
        strncpy(corrected_path, path, sizeof(corrected_path) - 1);  // 否则直接使用路径
    }

    // 构造 HTTP 请求
    char request[512] = {0};
    snprintf(request, sizeof(request), g_request_template, corrected_path, host);

    // 发送 HTTP 请求
    if (send(sock, request, strlen(request), 0) < 0) {
        printf("发送请求失败\n");
        close(sock);
        return -1;
    }
    printf("请求已发送:\n%s", request);

    // 接收 HTTP 响应
    char recv_buf[HTTPC_DEMO_RECV_BUFSIZE] = {0};
    char *header_end = NULL;
    int header_found = 0;
    size_t data_received = 0;

    while (1) {
        int r = recv(sock, recv_buf, sizeof(recv_buf) - 1, 0);  // 确保 recv_buf 以 '\0' 结尾
        if (r < 0) {
            printf("接收数据失败\n");
            close(sock);
            return -1;
        } else if (r == 0) {
            printf("接收完成\n");
            break;
        }

        recv_buf[r] = '\0';  // 确保缓冲区是一个字符串

        if (!header_found) {
            // 查找 HTTP 响应头部结束标志 "\r\n\r\n"
            header_end = strstr(recv_buf, "\r\n\r\n");
            if (header_end) {
                header_found = 1;

                // 计算正文数据的起始位置
                size_t header_length = header_end - recv_buf + 4;
                size_t body_length = r - header_length;

                // 将正文数据保存到数组
                if (body_length > 0) {
                    if (data_received + body_length > MAX_FILE_SIZE) {
                        printf("文件超过缓冲区大小\n");
                        close(sock);
                        return -1;
                    }
                    memcpy(file_data + data_received, recv_buf + header_length, body_length);
                    data_received += body_length;
                }
            }
        } else {
            // 已找到头部结束标志，直接存储正文数据
            if (data_received + r > MAX_FILE_SIZE) {
                printf("文件超过缓冲区大小\n");
                break;
            }
            memcpy(file_data + data_received, recv_buf, r);
            data_received += r;
        }
    }

    close(sock);

    // 确保 file_data 是字符串
    file_data[data_received] = '\0';

    // 提取 JSON 中的 "data" 字段
    if (extract_data_field(file_data, output_url, output_size) != 0) {
        printf("提取 \"data\" 字段失败\n");
        return -1;
    }

    printf("提取的 \"data\" 字段值: %s\n", output_url);
    return 0;
}


int http_client_get(const char *url,uint8_t *file_data) {
    if (url == NULL) {
        printf("URL 为空\n");
        return -1;
    }

    // 解析 URL，提取主机名和路径
    char host[128] = {0};
    char path[256] = {0};
    if (sscanf(url, "https://%127[^/]/%255[^\n]", host, path) != 2) {
        printf("URL 解析失败\n");
        return -1;
    }

    printf("Host: %s\n", host);
    printf("Path: /%s\n", path);

    // 域名解析
    struct hostent *h;
    h = gethostbyname(host);
    if (h == NULL) {
        printf("主机地址解析失败\n");
        return -1;
    }

    // 打印解析后的IP地址
    char ip[INET_ADDRSTRLEN] = {0};
    inet_ntop(AF_INET, h->h_addr, ip, sizeof(ip));
    printf("解析后的IP地址: %s\n", ip);

    // 创建 socket
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        printf("Socket 创建失败\n");
        return -1;
    }

    // 设置服务器地址结构
    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(HTTP_PORT);
    server_addr.sin_addr.s_addr = inet_addr(ip);

    // 连接服务器
    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        printf("连接服务器失败\n");
        close(sock);
        return -1;
    }
    printf("连接成功\n");

    // 修正路径，确保以 '/' 开头
    char corrected_path[256] = {0};
    if (path[0] != '/') {
        snprintf(corrected_path, sizeof(corrected_path), "/%s", path);  // 如果路径不以 '/' 开头，则加上 '/'
    } else {
        strncpy(corrected_path, path, sizeof(corrected_path) - 1);  // 否则直接使用路径
    }

    // 构造 HTTP 请求
    char request[512] = {0};
    snprintf(request, sizeof(request), g_request_template_1, corrected_path, host);

    // 发送 HTTP 请求
    if (send(sock, request, strlen(request), 0) < 0) {
        printf("发送请求失败\n");
        close(sock);
        return -1;
    }
    printf("请求已发送:\n%s", request);

    // 接收 HTTP 响应
    char recv_buf[HTTPC_DEMO_RECV_BUFSIZE] = {0};
    size_t data_received = 0; // 已接收的文件数据大小
    int header_found = 0;     // 是否找到头部结束标志
    char *header_end = NULL;  // 头部结束位置

    while (1) {
        int r = recv(sock, recv_buf, sizeof(recv_buf), 0);
        if (r < 0) {
            printf("接收数据失败\n");
            close(sock);
            return -1;
        } else if (r == 0) {
            printf("接收完成\n");
            break;
        }

        if (!header_found) {
            // 查找 HTTP 响应头部结束标志 "\r\n\r\n"
            header_end = strstr(recv_buf, "\r\n\r\n");
            if (header_end) {
                header_found = 1;

                // 计算正文数据的起始位置
                size_t header_length = header_end - recv_buf + 4;
                size_t body_length = r - header_length;

                // 将正文数据保存到数组
                if (body_length > 0) {
                    if (data_received + body_length > MAX_FILE_SIZE) {
                        printf("文件超过缓冲区大小\n");
                        close(sock);
                        return -1;
                    }
                    memcpy(file_data + data_received, recv_buf + header_length, body_length);
                    data_received += body_length;
                }
            }
        } else {
            // 已找到头部结束标志，直接存储正文数据
            if (data_received + r > MAX_FILE_SIZE) {
                printf("文件超过缓冲区大小\n");
                break;
            }
            memcpy(file_data + data_received, recv_buf, r);
            data_received += r;
        }
    }

    close(sock);
    printf("文件下载完成，大小: %zu 字节\n", data_received);

    // 这里可以对 file_data 数据进行进一步处理，例如打印前几字节内容
    printf("文件前16字节内容: ");
    for (size_t i = 0; i < (data_received > 16 ? 16 : data_received); ++i) {
        printf("%02X ", file_data[i]);
    }
    printf("\n");

    return 0;
}

int http_client_post(const char *server_ip, int port, const char *path, bool bool1, bool bool2) {
    if (server_ip == NULL || path == NULL) {
        printf("服务器 IP 或路径为空\n");
        return -1;
    }

    printf("Server IP: %s\n", server_ip);
    printf("Port: %d\n", port);
    printf("Path: %s\n", path);

    // 创建 socket
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        printf("Socket 创建失败\n");
        return -1;
    }

    // 设置服务器地址结构
    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    if (inet_pton(AF_INET, server_ip, &server_addr.sin_addr) <= 0) {
        printf("无效的服务器 IP 地址\n");
        close(sock);
        return -1;
    }

    // 连接服务器
    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        printf("连接服务器失败\n");
        close(sock);
        return -1;
    }
    printf("连接成功\n");



    // 构造 HTTP POST 请求
    char json_data[128];
    int json_len = snprintf(json_data, sizeof(json_data),
            "{\"items\":[%s, %s]}",
            bool1 ? "true" : "false",
            bool2 ? "true" : "false");
    
    if (json_len < 0 || json_len >= sizeof(json_data)) {
        printf("JSON数据构造失败\n");
        close(sock);
        return -1;
    }

    // 构造Content-Length
    char content_length_header[32];
    snprintf(content_length_header, sizeof(content_length_header),
             "Content-Length: %d\r\n", json_len);

    // 构造HTTP请求（移除了不必要的Content-Type）
    char request[512] = {0};
    snprintf(request, sizeof(request),
             "POST %s HTTP/1.1\r\n"
             "Host: %s:%d\r\n"
             "Content-Type: application/json\r\n"
             "%s"
             "Connection: close\r\n\r\n"
             "%s",  // 注意这里直接包含JSON体
             path, server_ip, port, 
             content_length_header,
             json_data);

    // 发送整个请求（包含头部和主体）
    if (send(sock, request, strlen(request), 0) < 0) {
        printf("请求发送失败\n");
        close(sock);
        return -1;
    }

    // 接收 HTTP 响应
    char recv_buf[HTTPC_DEMO_RECV_BUFSIZE] = {0};
    while (1) {
        int r = recv(sock, recv_buf, sizeof(recv_buf), 0);
        if (r < 0) {
            printf("接收数据失败\n");
            close(sock);
            return -1;
        } else if (r == 0) {
            printf("接收完成\n");
            break;
        }

        // 打印收到的响应
        printf("%.*s", r, recv_buf);
    }

    close(sock);
    printf("POST 请求处理完成\n");

    return 0;
}