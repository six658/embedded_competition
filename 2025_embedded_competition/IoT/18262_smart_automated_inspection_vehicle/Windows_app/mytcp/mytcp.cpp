#include <stdio.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include "mytcp.h"

#pragma comment(lib, "ws2_32.lib")  // 链接Winsock库
bool g_received_stop_signal = false;  // 添加全局变量来标记是否收到停止信号

int initTcpClient() {
    WORD wVersionRequested = MAKEWORD(2, 2);
    WSADATA wsaData;

    int err = WSAStartup(wVersionRequested, &wsaData);
    if (err != 0) {
        printf("WSAStartup errorNum = %d\n", GetLastError());
        return err;
    }

    if (LOBYTE(wsaData.wVersion) != 2 || HIBYTE(wsaData.wVersion) != 2) {
        printf("LOBYTE errorNum = %d\n", GetLastError());
        WSACleanup();
        return -1;
    }

    return 0;
}

SOCKET connectToServer(const char* serverIP, int port) {
    SOCKET sockCli = socket(AF_INET, SOCK_STREAM, 0);
    if (sockCli == INVALID_SOCKET) {
        printf("socket errorNum = %d\n", GetLastError());
        return INVALID_SOCKET;
    }

    SOCKADDR_IN addrSrv;
    addrSrv.sin_addr.S_un.S_addr = inet_addr(serverIP);
    addrSrv.sin_family = AF_INET;
    addrSrv.sin_port = htons(port);

    if (SOCKET_ERROR == connect(sockCli, (SOCKADDR*)&addrSrv, sizeof(SOCKADDR))) {
        printf("connect errorno = %d\n", GetLastError());
        closesocket(sockCli);
        return INVALID_SOCKET;
    }

    return sockCli;
}

int sendData(SOCKET socket, const char* data, int length) {
    return send(socket, data, length, 0);
}

int receiveData(SOCKET socket, char* buffer, int bufferSize) {
    int received = recv(socket, buffer, bufferSize, 0);
    return received;
}

// 只关闭socket，不清理Winsock
void cleanupTcp(SOCKET socket) {
    if (socket != INVALID_SOCKET) {
        closesocket(socket);
    }
}
