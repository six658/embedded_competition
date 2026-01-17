// tcp_temp.h: 标准系统包含文件的包含文件
// 或项目特定的包含文件。

#pragma once

#include <iostream>
#include <stdio.h>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

// TODO: 在此处引用程序需要的其他标头。

// 初始化TCP连接
int initTcpClient();

// 连接到服务器
SOCKET connectToServer(const char* serverIP, int port);

// 发送数据
int sendData(SOCKET socket, const char* data, int length);

// 接收数据
int receiveData(SOCKET socket, char* buffer, int bufferSize);

// 清理TCP连接
void cleanupTcp(SOCKET socket);

// 清理单个TCP连接
void cleanupTcp(SOCKET socket);
