#include "stdio.h"
#include "string.h"
#include <sys/socket.h>
#include <opencv2/core.hpp>
#include <opencv2/videoio.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/core/types_c.h>
#include <netinet/in.h>
#include <iostream>
#include <arpa/inet.h>
#include <unistd.h>
using namespace cv;

FILE *fp,*fimage;
char buffer[255];
int imgSize = 640*480*3;
int sockfd;
const int PORT = 8001; 
const char *IP = "43.138.106.234"; 
struct sockaddr_in server_addr;

void SendImage(const Mat &img,int sockfd,int imgSize)
{
    char *pos = (char*)img.data;
    int total = 0;
    static int save_num = 0;
    char image_name[25] = {0};
    printf ("Image start send! \n");
    while (total < imgSize)
    {
        int sizelen = send(sockfd, pos+total, imgSize-total, 0);  
        total = total + sizelen;    //发送成功，但是一次无法全部发送完，则通过while循环发送
    }
    printf ("Image has been send! \n");
}
static int socket_init(void)
{
    int  len;
    struct sockaddr_in  servaddr;
    FILE *fq;

    if( (sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0){
        printf("create socket error: %s(errno: %d)\n", strerror(errno),errno);
        return 0;
    }
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(PORT);
    //servaddr.sin_addr.s_addr = inet_addr("43.138.106.234");
    servaddr.sin_addr.s_addr = inet_addr(IP);
     
    if( connect(sockfd, (struct sockaddr*)&servaddr, sizeof(servaddr)) < 0){
        printf("connect error: %s(errno: %d)\n",strerror(errno),errno);
        return 0;
    }
     
     printf ("connect success!\n");
}


int main()
{  
  int num = 0,socket_status = 0;
  char image[20];
  printf("start\n");
   while(1)
   { 
     fp = fopen("../reupload.txt","r");
     fgets(buffer,255,fp);
     num = buffer[0]-0x30;
     if(num != 0)    //有图片没有上传而被保存在本地
     {   //send image
        socket_status = socket_init();    //重新连接网络
         if(socket_status != 0)
         {
            for(int i=0;i<num;i++)   //循环发送
            {              
                //std::string fimage = "image.jpg";
                // cv::Mat img = cv::imread(fimage);   
                sprintf(image,"image%d.jpg",i+1);
                cv::Mat img = cv::imread(image);  
                SendImage(img,sockfd,imgSize);  //上传
                sleep(1);
                remove(image);
            }
            fp = fopen("../reupload.txt","w");
            fprintf(fp,"%d",0);
         }
         else printf("no network connected\n");
        //send image
     }
     fclose(fp);
   }
  
}
