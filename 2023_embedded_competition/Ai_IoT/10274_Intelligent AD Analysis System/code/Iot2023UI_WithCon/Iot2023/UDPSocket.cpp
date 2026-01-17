// ******************************************************
// Author       : Joey Qiu
// Last modified: 2023-07-06 10:07
// Email        : 2650982628@qq.com
// Filename     : UDPSocket.cpp
// Description  : 
// ******************************************************

#include "UDPSocket.h"
#include <functional>
#include <iostream>
#include <string.h>
#include <string>
#include <winsock2.h>

#if defined(_MSC_VER)
typedef SSIZE_T ssize_t;
#endif

UDPSocket::UDPSocket(const std::string& addr) : m_addr(addr), m_func(nullptr), m_flag_if_init(false)
{
    static WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "Failed to initialize Winsock." << std::endl;
        exit(EXIT_FAILURE);
    }
}

bool UDPSocket::InitUdp(uint16_t port) {
    if (m_flag_if_init) return true;
    m_addr._port = port;
    // Create UDP socket
    m_sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (m_sockfd == INVALID_SOCKET) {
        std::cerr << "Failed to create socket: " << WSAGetLastError() << std::endl;
        WSACleanup();
        exit(EXIT_FAILURE);
    }

    // Set receive timeout to 1 second
    DWORD timeout = 1000;
    if (setsockopt(m_sockfd, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof(timeout)) == SOCKET_ERROR) {
        std::cerr << "Failed to set socket receive timeout: " << WSAGetLastError() << std::endl;
        closesocket(m_sockfd);
        WSACleanup();
        exit(EXIT_FAILURE);
    }

    bool bOpt = true;
    //打开广播选项
    setsockopt(m_sockfd, SOL_SOCKET, SO_BROADCAST, (char*)&bOpt, sizeof(bOpt));


    struct sockaddr_in Addr;
    // Set server address
    Addr.sin_family = AF_INET;
    Addr.sin_port = htons(m_addr._port);  // Let the system automatically assign a available port
    // Addr.sin_addr.s_addr = inet_addr(m_addr._ip.c_str());
    Addr.sin_addr.s_addr = INADDR_ANY;

    // Bind socket to address
    if (bind(m_sockfd, (struct sockaddr*)&Addr, sizeof(Addr)) == SOCKET_ERROR) {
        std::cerr << "Failed to bind socket: " << WSAGetLastError() << std::endl;
        closesocket(m_sockfd);
        WSACleanup();
        exit(EXIT_FAILURE);
    }
    Start();
    m_flag_if_init = true;
    return true;
}


void UDPSocket::DeInitUdp() {
    if (!m_flag_if_init) return;
    quit();
    closesocket(m_sockfd);
    m_flag_if_init = false;
}

int UDPSocket::sendTo(int socketfd, const std::string& addr, int port, const std::string& message) {
    if (!m_flag_if_init) return -1;
    struct sockaddr_in destAddr;
    destAddr.sin_family = AF_INET;
    destAddr.sin_port = htons(port);
    destAddr.sin_addr.s_addr = inet_addr(addr.c_str());
    // Send message
    int bytesSent = sendto(socketfd, message.c_str(), message.length(),
        0, (struct sockaddr*)&destAddr, sizeof(destAddr));
    if (bytesSent == SOCKET_ERROR) {
        std::cerr << "Failed to send message: " << WSAGetLastError() << std::endl;
        // closesocket(socketfd);
        // WSACleanup();
        return -1;
    }
    else {
        // std::cout << "Sent " << bytesSent << " bytes to "
        // << addr << ":" << port << std::endl;
        // closesocket(socketfd);
        // WSACleanup();
        return 0;
    }
}

std::string UDPSocket::receive() {
    char buffer[BUFFER_SIZE];
    sockaddr_in srcAddr{ 0 };
    int addrlen = sizeof(srcAddr);

    // Receive message
    ssize_t bytesReceived = recvfrom(m_sockfd, buffer, BUFFER_SIZE - 1, 0, (sockaddr*)&srcAddr, &addrlen);
    if (bytesReceived == SOCKET_ERROR) {
        int errorCode = WSAGetLastError();
        if (errorCode == WSAETIMEDOUT) {
            // std::cerr << "Receive timeout" << std::endl;
            return "";
        }
        else {
            std::cerr << "Failed to receive data: " << errorCode << std::endl;
        }
        return "";
    }

    buffer[bytesReceived] = '\0';
    std::string receivedMessage(buffer);
    //        std::cout << "Received " << bytesReceived << " bytes from " << inet_ntoa(srcAddr.sin_addr) << ":" << ntohs(srcAddr.sin_port) << std::endl;
    return receivedMessage;
}

void UDPSocket::run() {
    if (!m_flag_if_init) return;
    m_flag_if_stop = false;
    while (!m_flag_if_stop) {
        auto msg = receive();
        if (m_func && !msg.empty()) {
            m_func(msg);
        }
    }
}
