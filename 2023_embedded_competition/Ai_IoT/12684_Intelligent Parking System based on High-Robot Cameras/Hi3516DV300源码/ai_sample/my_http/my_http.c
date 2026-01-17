#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <fcntl.h>

#include "common.h"
#include "my_http.h"
#include "tcp_client.h"


#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#define HTTP_GET        "GET /%s/%s HTTP/1.1\r\n"\
                        "Accept:text/html,application/xhtml+xml,application/xml;q=0.9,image/webp,*/*;q=0.8\r\n"\
                        "User-Agent:Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537(KHTML, like Gecko) Chrome/47.0.2526Safari/537.36\r\n"\
                        "Host:%s:%d\r\n"\
                        "Connection:close\r\n"\
                        "\r\n"

#define HTTP_POST       "POST /%s/ HTTP/1.1\r\n"\
                        "Host: %s\r\n"\
                        "User-Agent: Mozilla/5.0 (X11; Ubuntu; Linux i686; rv:59.0) Gecko/20100101 Firefox/59.0\r\n"\
                        "Accept: text/html,application/xhtml+xml,application/xml;q=0.9,*/*;q=0.8\r\n"\
                        "Accept-Language: en-US,en;q=0.5\r\n"\
                        "Accept-Encoding: gzip, deflate\r\n"\
                        "Content-Type: multipart/form-data; boundary=%s\r\n"\
                        "Content-Length: %ld\r\n"\
                        "Connection: close\r\n"\
                        "\r\n"

#define UPLOAD_REQUEST_IMAGE	"--%s\r\n"\
                                "Content-Disposition: form-data; name=\"parking_image\"; filename=\"snap_image.jpg\"\r\n"\
                                "Content-Type: image/png\r\n"\
                                "\r\n"
                        
#define UPLOAD_REQUEST_TXT     "--%s\r\n"\
                                "Content-Disposition: form-data; name=\"parking_info\"\r\n"\
                                "\r\n"

resp_header_def resp;//头信息
upload_buf upload;

static int http_tcpclient_create(const char *host, int port){
    int socket_fd;
    int ret;

    socket_fd = create_client_socket();
    ret = create_client_connect(socket_fd,host,port,10);
    if (ret < 0)
    {
        SAMPLE_PRT("create_client_connect error: %d\n",ret);
        return ret;
    }

    return socket_fd;
}

static void http_tcpclient_close(int socket){
    close(socket);
}

static int http_parse_url(const char *url,char *host,int *port,char *router,char *params)
{
    char *ptr_url,*ptr_host,*ptr_port,*ptr_route,*ptr_params;
    char cport[10] = {0};
    int len = 0;

    if(!url || !host || !port || !router || !params ){
        return -1;
    }
    ptr_url = (char *)url;
    
    if(!strncmp(ptr_url,"http://",strlen("http://"))){
        ptr_host = ptr_url + strlen("http://");
    }else{
        return -1;
    }

    //get host and ip
    ptr_port = strchr(ptr_host,':') + 1;

    if(*ptr_port){
        len = ptr_port - ptr_host - 1;
        memcpy(host, ptr_host, len);
        host[len] = '\0';

        //get port
        ptr_route = strchr(ptr_port,'/') + 1;
        if(*ptr_route){
            len = ptr_route - ptr_port - 1;
            memcpy(cport, ptr_port, len);
            cport[len] = '\0';
            *port = atoi(cport);
        }
    }else{
        ptr_route = strchr(ptr_host,'/') + 1;
        len = ptr_route - ptr_host - 1;
        memcpy(host, ptr_host, len);
        host[len] = '\0';
        //get port
        *port = MY_HTTP_DEFAULT_PORT;
    }

    ptr_route = strchr(ptr_port,'/') + 1;
    if (*ptr_route)
    {
        ptr_params = strchr(ptr_route,'/') + 1;
        if(*ptr_params){
            len = ptr_params - ptr_route - 1;
            memcpy(router, ptr_route, len);
            router[len] = '\0';

            len = strlen(ptr_params);
            memcpy(params, ptr_params, len);
            params[len] = '\0';
        }
        else if(strchr(ptr_params - 1,'/'))
        {
            len = strlen(ptr_route) - 1;
            memcpy(router, ptr_route, len);
            router[len] = '\0';
        }
    }
    return 0;
}

static int http_tcpclient_recv(int socket,char **lpbuff,unsigned long bufsize){
    int recvnum = 0;
    int i = 0;
    recvnum = socket_client_recv(socket, lpbuff,bufsize,10);

    return recvnum;
}

static int http_tcpclient_send(int socket,char *buff,unsigned long size){
    int sentnum=0;

    sentnum = socket_client_send(socket,buff,size,10);

    return sentnum;
}

//获取回复头的信息
static int http_get_resp_header(const char *response, resp_header_def *resp)
{
    //查找HTTP/
    char *pos = strstr((char *)response, "HTTP/");
    if (pos)
        sscanf(pos, "%*s %d", &resp->status_code);//返回状态码

    pos = strstr((char *)response, "Content-Type:");//返回内容类型
    if (pos)
        sscanf(pos, "%*s %s", resp->content_type);

    pos = strstr((char *)response, "Content-Length:");//内容的长度(字节)
    if (pos)
        sscanf(pos, "%*s %ld", &resp->content_length);

    return 0;
}

static int http_get_response(int socket,char *buff,int size)
{
    int len = 0, lencnt  = 0;
    char *response = NULL;

    memset(buff,0,size);
    while((len = http_tcpclient_recv(socket,&response, 1)) != 0)
    {
        if((lencnt + len) > size)//判断缓存是否超限
        {
            SAMPLE_PRT("lencnt %d   size %d\n",lencnt,size);
            return -1;
        }
        strcat(buff, response);
        //找到响应头的头部信息, 两个"\n\r"为分割点
        int flag = 0;
        int i = strlen(buff) - 1;
        for (; buff[i] == '\n' || buff[i] == '\r';i--, flag++);
        {
            if (flag == 4)//最多找4次，没找到
                break;
        }

        lencnt += len;
    }

    free(response);
    return lencnt;
}

static int http_get_content(int socket,char *content)
{
    int content_len = 0;
    int recive_len = 0;
    int mem_size = 4096;
    int content_size = resp.content_length;

    //申请4k缓存
    char *buf = NULL;

    //读取文件
    while ((recive_len = http_tcpclient_recv(socket, &buf, mem_size)) != 0 && content_len < content_size)
    {
        memcpy(content + content_len, buf, recive_len);
        memset(buf,0,strlen(buf));
        content_len += recive_len;
    }

    if (content_len != content_size)
    {
        SAMPLE_PRT("\nFinished length:%d,resp.content_length:%d\n",content_len, content_size);
        return -1;
    }

    return 0;
}

static int http_upload_readfile(char *url,char *filename,IMGFile *imagefile,JSONFile *json_info,upload_buf *upload_test)
{
    char header[BUFFER_SIZE]={0};
    char send_image_request[BUFFER_SIZE]={0};
    char send_info_request[BUFFER_SIZE]={0};
    char send_end[BUFFER_SIZE]={0};
    char http_boundary[64]={0};

    char *filebuf;
    char *infobuf;
    char *buff;

    long long int timestamp;
	struct timeval tv;

    unsigned long totalsize = 0,filesize = 0,infosize = 0,request_image_len = 0,end_len = 0, request_info_len = 0;
    unsigned long head_len = 0;

    int i;
    //获取毫秒级的时间戳用于boundary的值
	gettimeofday(&tv,NULL);
	timestamp = (long long int)tv.tv_sec * 1000 + tv.tv_usec;
	snprintf(http_boundary,64,"---------------------------%lld",timestamp);

    //文件大小
    filesize = imagefile->size;
    filebuf = imagefile->content;

    infosize = json_info->size;
    infobuf = json_info->content;

	request_image_len = snprintf(send_image_request,BUFFER_SIZE,UPLOAD_REQUEST_IMAGE,http_boundary); //请求信息
    request_info_len = snprintf(send_info_request,BUFFER_SIZE,UPLOAD_REQUEST_TXT,http_boundary); //请求信息

    end_len = snprintf(send_end,BUFFER_SIZE,"\r\n--%s--\r\n",http_boundary); //结束信息
    totalsize = filesize + request_image_len + infosize + request_info_len + end_len;
    head_len = snprintf(header,BUFFER_SIZE,HTTP_POST,filename,url,http_boundary,totalsize); //头信息
    totalsize += head_len;

    buff = (char *)malloc(totalsize);
    memset(buff,0,totalsize);

    // http头信息
    strcat(buff,header);  									

    // 图像信息
    strcat(buff,send_image_request);
    memcpy(buff+head_len+request_image_len,filebuf,filesize);

    // 停车信息
    strcat(buff+head_len+request_image_len+filesize,send_info_request);
    memcpy(buff+head_len+request_image_len+filesize+request_info_len, infobuf, infosize);

    // http结束信息
    memcpy(buff+head_len+request_image_len+filesize+request_info_len+infosize,send_end,end_len);

    upload_test->buf = (char *)malloc(sizeof(char) * totalsize);
    memset(upload_test->buf,0,totalsize);
    memcpy(upload_test->buf,buff,totalsize);
    upload_test->buf_len = totalsize;

    free(buff);
    buff = NULL;

    return 0;
}

int http_post(const char *url,IMGFile *imagefile,JSONFile *json_info)
{
    int ret;
    char post[BUFFER_SIZE] = {'\0'};
    int socket_fd = -1;
    char lpbuf[BUFFER_SIZE*4] = {'\0'};
    char host_addr[BUFFER_SIZE] = {'\0'};
    char route[BUFFER_SIZE] = {'\0'};
    char params[BUFFER_SIZE] = {'\0'};
    unsigned long uploadlen = 0;
    int port = 0;
    int len=0;
	char *response = NULL;

    if(!url){
        SAMPLE_PRT("failed!\n");
        return -1;
    }

    if(http_parse_url(url,host_addr,&port,route,params)){
        SAMPLE_PRT("http_parse_url failed!\n");
        return -1;
    }

    socket_fd = http_tcpclient_create(host_addr,port);
    if(socket_fd < 0){
        SAMPLE_PRT("http_tcpclient_create failed\n");
        return -1;
    }

    upload_buf upload_test;
    if(http_upload_readfile(host_addr,route,imagefile,json_info,&upload_test) < 0){
        SAMPLE_PRT("http_upload_readfile failed..\n");
        return -1;
    }

    if(http_tcpclient_send(socket_fd,upload_test.buf,upload_test.buf_len) < 0){
        SAMPLE_PRT("http_tcpclient_send failed..\n");
        return -1;
    }

    if(http_get_response(socket_fd,lpbuf,BUFFER_SIZE*4) <= 0){
        SAMPLE_PRT("http_get_response failed\n");
        return -1;
    }

    ret = http_get_resp_header(lpbuf,&resp);
    if (resp.status_code != 200)
    {
        SAMPLE_PRT("resp status error code:%d\n",resp.status_code);
        return -1;
    }

    http_tcpclient_close(socket_fd);

    return 0;
}

int http_get(const char *url,char **content)
{
    int ret;
    int socket_fd = -1;
    char lpbuf[BUFFER_SIZE*4] = {'\0'};
    char host[BUFFER_SIZE] = {'\0'};
    char route[BUFFER_SIZE] = {'\0'};
    char params[BUFFER_SIZE] = {'\0'};
    int port = 0;

    if(!url){
        SAMPLE_PRT("url error!\n");
        return -1;
    }
    
    if(http_parse_url(url,host,&port,route,params)){
        SAMPLE_PRT("http_parse_url failed!\n");
        return -1;
    }

    socket_fd =  http_tcpclient_create(host,port);
    if(socket_fd < 0){
        SAMPLE_PRT("http_tcpclient_create failed\n");
        return -1;
    }
    
    sprintf(lpbuf,HTTP_GET,route,params,host,port);
    if(http_tcpclient_send(socket_fd,lpbuf,strlen(lpbuf)) < 0){
        SAMPLE_PRT("http_tcpclient_send failed..\n");
        return -1;
    }

    if(http_get_response(socket_fd,lpbuf,BUFFER_SIZE*4) <= 0){
        SAMPLE_PRT("http_get_response failed\n");
        return -1;
    }
    
    ret = http_get_resp_header(lpbuf,&resp);
    if (resp.status_code != 200)
    {
        SAMPLE_PRT("resp status error code:%d\n",resp.status_code);
        return -1;
    }

    *content = (char *)malloc(resp.content_length * sizeof(char));
    memset(*content,0,resp.content_length);
    ret = http_get_content(socket_fd,*content);
    if (ret != 0)
    {
        SAMPLE_PRT("http_get_content failed\n");
        return -1;
    }

    http_tcpclient_close(socket_fd);

    return 0;
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
