#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <netdb.h>

#include "common.h"
#include "tcp_client.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

/**
  * @name: create_client_socket
  * @description: 创建客户端socket
  * @note
  * @return 套接�?
  */
int create_client_socket(void)
{
	int mysfd = socket(AF_INET, SOCK_STREAM, 0);
	if(mysfd < 0){
		SAMPLE_PRT("create_client_socket error = %d\r\n", mysfd);
		return ERROR;
	}

	return mysfd;
}

/**
  * @name: create_client_connect
  * @description: Tcp连接
  * @note: 传入的必须为ip，没有做域名解析
  * @param sockfd ：网络�?�接�?
  * @param host   ：ip
  * @param port   ：�??�?
  * @param timeout   ：超时时间，按照秒进行�?�算
  * @return -1:错�?? -2超时 大于0正常
  */
int create_client_connect(int sockfd, const char *host, int port, int stimeout)
{
    struct hostent *he;
	struct sockaddr_in sAddr;
	struct timeval timeout;
	fd_set fdr, fdw;
    int  rc;
    int flags;


    // 设置非阻�?
    flags = fcntl(sockfd, F_GETFL, 0);
    if(flags < 0){
        SAMPLE_PRT("Get flags error:%d\n", errno);
        return ERROR;
    }

    flags |= O_NONBLOCK;
    if(fcntl(sockfd, F_SETFL, flags) < 0){
        SAMPLE_PRT("Set flags error:%d\n", errno);
        return ERROR;
    }

	//建立连接
    if((he = gethostbyname(host))==NULL){
        SAMPLE_PRT("gethostbyname error\n");
        return -1;
    }

    memset(&sAddr, 0, sizeof(struct sockaddr));
    sAddr.sin_family = AF_INET;
    sAddr.sin_port = htons(port);
    sAddr.sin_addr = *((struct in_addr *)he->h_addr);

    // 客户�?连接,如果大于0表示已经连接成功了，此时不需要做超时判断
    rc = connect(sockfd, (struct sockaddr *)&sAddr, sizeof(sAddr));
    if(rc >= 0){
        goto SUCCESS;
    }else{
        if(errno == EINPROGRESS)
        {
            FD_ZERO(&fdr);
            FD_ZERO(&fdw);
            FD_SET(sockfd, &fdr);
            FD_SET(sockfd, &fdw);
            
            if (stimeout < 0)
            {
                rc = select(sockfd+1, &fdr, &fdw, NULL, NULL);
            }
            else
            {
                timeout.tv_sec = stimeout;
                timeout.tv_usec = 0; 
                rc = select(sockfd+1, &fdr, &fdw, NULL, &timeout);
            }

            if(rc > 0)
            {
                //判断套接字是否可�?
                if(!FD_ISSET(sockfd, &fdr) && FD_ISSET(sockfd, &fdw)){
                    //SAMPLE_PRT("http connect ok\r\n");
                    goto SUCCESS;
                }

                else if(FD_ISSET(sockfd, &fdr) && FD_ISSET(sockfd, &fdw))
                {
                    socklen_t len = sizeof(rc);
                    if(getsockopt(sockfd, SOL_SOCKET, SO_ERROR, &rc, &len) < 0){
                        SAMPLE_PRT("getsockopt error\r\n");
                        return ERROR;
                    }
                    if(rc == 0){
                        goto SUCCESS;
                    }
                    else{
                        SAMPLE_PRT("http timeout,rc:%d\r\n", rc);
                        return TIMEOUT;
                    }
                }

            }
            else if(rc == -2){
                //返回-2代表连接超时
                SAMPLE_PRT("http connect timeout\r\n");
                return TIMEOUT;
            }
            else{
                SAMPLE_PRT("http select error\r\n");
                return ERROR;
            }



        }
    }

SUCCESS:
    //设置套接字为阻�??
    flags = fcntl(sockfd, F_GETFL, 0);
    if(flags < 0){
        SAMPLE_PRT("Get flags error:%d\n", errno);
        return ERROR;
    }
    flags &= ~O_NONBLOCK;
    if(fcntl(sockfd, F_SETFL, flags) < 0){
        SAMPLE_PRT("Set flags error:%d\n", errno);
        return ERROR;
    }

    return rc;
}


/**
  * @name: socket_client_send
  * @description: tcp�?持发送超�?
  * @note:
  * @param sockfd : socket 套接�?
  * @param data : 需要发送的数据
  * @param len : 需要发送数�?的长�?
  * @param stimeout : 设置超时时间按�??
  * @return 发送了多少�?字节
  */
int socket_client_send(int sockfd, char *data, unsigned long len, int stimeout)
{
    //传参判断

    int rc = 0;
    fd_set write_fds;
    struct timeval timeout;

    FD_ZERO(&write_fds);
    FD_SET(sockfd, &write_fds);

    if (stimeout < 0)
    {
        rc = select(sockfd+1, NULL, &write_fds, NULL, NULL);
    }
    else
    {
        timeout.tv_sec = stimeout;
        timeout.tv_usec = 0; 
        rc = select(sockfd+1, NULL, &write_fds, NULL, &timeout);
    }

    if(rc <= 0)
    {
        if(rc == 0)
        {
            SAMPLE_PRT("send select timeout\n");
            return TIMEOUT;
        }
        else
        {
            SAMPLE_PRT("send select error %d\n", rc);
            return ERROR;
        }
    }
    if(rc > 0)
    {
        if(FD_ISSET(sockfd, &write_fds))
        {
            rc = send(sockfd, data, len, 0);
            if(rc < 0)
            {
                SAMPLE_PRT("socket send error %d\n", rc);
                return ERROR;
            }
        }
        else
        {
            SAMPLE_PRT("FD_ISSET error\n");
            return ERROR;
        }
    }
    return rc;
}

/**
  * @name: socket_client_recv
  * @description: tcp�?持接收超�?
  * @note:
  * @param sockfd : socket 套接�?
  * @param data : 接收数据的缓冲区
  * @param len : 接收数据缓冲区的长度
  * @param stimeout : 设置超时时间按�??
  * @return {type}
  */
int socket_client_recv(int sockfd, char **response, int len ,int stimeout)
{

    int rc = 0;
    fd_set read_fds;
    struct timeval timeout;
    char *recv_buf = (char *)malloc(len * sizeof(char));

    FD_ZERO(&read_fds);
    FD_SET(sockfd, &read_fds);

    if (stimeout < 0)
    {
        rc = select(sockfd+1, &read_fds, NULL, NULL, NULL);
    }
    else
    {
        timeout.tv_sec = stimeout;
        timeout.tv_usec = 0; 
        rc = select(sockfd+1, &read_fds, NULL, NULL, &timeout);
    }

    if(rc <= 0)
    {
        if(rc == 0)
        {
            SAMPLE_PRT("recv select timeout\n");
            return TIMEOUT;
        }
        else
        {
            SAMPLE_PRT("recv select error\n");
            return ERROR;
        }
    }

    if(rc > 0)
    {
        if(FD_ISSET(sockfd, &read_fds))
        {
            rc = recv(sockfd, recv_buf, len, 0);
            if(rc < 0){
                SAMPLE_PRT("recv error %d\n",rc);
                return ERROR;
            }
            else
            {
                recv_buf[rc] = '\0';
                *response = (char *)malloc(rc+1 * sizeof(char));
                memset(*response,0,rc+1);
                memcpy(*response,recv_buf,rc+1);
            }
        }
        else
        {
            SAMPLE_PRT("FD_ISSET error\n");
            return ERROR;
        }
    }

    return rc;
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
