

#include <stdio.h>
#include <unistd.h>
#include <netdb.h>
#include <string.h>
#include <stdlib.h>

#include "ohos_init.h"
#include "cmsis_os2.h"

#include "wifi_device.h"
#include "lwip/netifapi.h"
#include "lwip/api_shell.h"

#include "lwip/sockets.h"
#include "wifi_connect.h"


#include <stdio.h>
#include "oled_ssd1306.h"
#include <unistd.h>
#include <stdint.h>
#include <string.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio_ex.h"
#include "iot_gpio.h"
#include "iot_adc.h"
#include "hi_adc.h"
#include "iot_watchdog.h"
#include "iot_errno.h"
#include "iot_i2c.h"
#include "hi_errno.h"
#include "hi_i2c.h"
#include "ssd1306_fonts.h"



#define DELYA_MS    2000
#define CW2015_I2C_IDX 0
#define IOT_I2C_IDX_BAUDRATE (115200)
#define CW2015_WAKE_REGISTER  0x0A


#define TASK_STACK_SIZE (1024 * 10)
#define TASK_DELAY_10S 2
#define CONFIG_WIFI_SSID            "yujiebb"                            // 要连接的WiFi 热点账号
#define CONFIG_WIFI_PWD              "12345678"                            // 要连接的WiFi 热点密码
#define CONFIG_SERVER1_IP            "192.168.148.67"                     // 要连接的服务器IP1
#define CONFIG_SERVER1_PORT          65521                               // 要连接的服务器端口1
#define CONFIG_SERVER2_IP            "192.168.148.83"                     // 要连接的服务器IP2
#define CONFIG_SERVER2_PORT          65523                               // 要连接的服务器端口2



void CW2015Init(void)
{
    // 初始化I2C设备0，并指定波特率为400k
    IoTI2cInit(CW2015_I2C_IDX, IOT_I2C_IDX_BAUDRATE);
    //设置I2C设备0的波特率为400k
    IoTI2cSetBaudrate(CW2015_I2C_IDX, IOT_I2C_IDX_BAUDRATE);
    //设置GPIO13的管脚复用关系为I2C0_SDA
    IoSetFunc(IOT_IO_NAME_GPIO_13, IOT_IO_FUNC_GPIO_13_I2C0_SDA);
    //设置GPIO14的管脚复用关系为I2C0_SCL
    IoSetFunc(IOT_IO_NAME_GPIO_14, IOT_IO_FUNC_GPIO_14_I2C0_SCL);
}

static const char *send_data = "Hello! I'm BearPi-HM_Nano client,i love!\r\n";

static void tcpClientTask(void)
{
    // 在sock_fd 进行监听，在 new_fd 接收新的链接
    
    
    
    
    int sockfd1, sockfd2;
    struct sockaddr_in server_addr1, server_addr2;
    char buffer[1024];
    char bufffer[1024];
    CW2015Init();
    OledInit();
    OledFillScreen(0);


    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_9, IOT_GPIO_VALUE0);
    // 创建一个 socket 连接（与服务端1通信）
   if ((sockfd1 = socket(AF_INET, SOCK_STREAM, 0)) == -1) 
   {
        perror("create socket failed!\r\n"); 
    } 
    else{
        printf("成功");
    }
   
    // 配置服务端1的地址信息
    memset(&server_addr1, 0, sizeof(server_addr1));
    server_addr1.sin_family = AF_INET;
    server_addr1.sin_addr.s_addr = inet_addr(CONFIG_SERVER1_IP);
    server_addr1.sin_port = htons(CONFIG_SERVER1_PORT );
    // 连接Wifi
    WifiConnect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD);

     
        // 连接到服务端1
    if (connect(sockfd1, (struct sockadd *)&server_addr1, sizeof(server_addr1)) < 0) {
        perror("connect1");
    }
    else
    {
        printf("连接到1");
    }
    
    // 创建另一个 socket 连接（与服务端2通信）
    sockfd2 = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd2 < 0) 
    {
        perror("socket2");
    }
    else{
        printf("成功");
    } 

    // 配置服务端2的地址信息
    memset(&server_addr2, 0, sizeof(server_addr2));
    server_addr2.sin_family = AF_INET;
    server_addr2.sin_addr.s_addr = inet_addr(CONFIG_SERVER2_IP );
    server_addr2.sin_port = htons(CONFIG_SERVER2_PORT );

    // 连接到服务端2

    if (connect(sockfd2, (struct sockadd *)&server_addr2, sizeof(server_addr2)) < 0) 
    {
        perror("connect2");
    }
    else
    {
        printf("连接到2");
    }

    // 通过 sockfd1 向服务端1发送消息
    
    while (1) 
     {
        bzero(buffer, sizeof(buffer));
        memset(buffer, 0, sizeof(bufffer));

        // 发送数据到服务远端1
        send(sockfd1, send_data, strlen(send_data), 0);
        printf("成功发送到1");
        send(sockfd2, send_data, strlen(send_data), 0);
        printf("成功发送到2");

        // 线程休眠一段时间
        sleep(TASK_DELAY_10S);

        // 接收服务端返回的字符串
        recv(sockfd1, buffer, sizeof(buffer),0);
        printf("%s:%d=>%s\n", inet_ntoa(server_addr1.sin_addr), ntohs(server_addr1.sin_port), buffer);//打印边缘端1的数据

        OledShowString(3,1,buffer,1);
        


 
        sleep(TASK_DELAY_10S);
        recv(sockfd2, bufffer, sizeof(bufffer),0);
        printf("%s:%d=>%s\n", inet_ntoa(server_addr2.sin_addr), ntohs(server_addr2.sin_port), bufffer);//打印边缘端2的数据
         OledShowString(1,4,bufffer,1);
         OledShowString(1,6,"LUX,Hum,Tem",1);
        // 通过 sockfd2 向服务端2发送消息
       


     }
        // 关闭 socket 连接
        close(sockfd1);
        close(sockfd2);

        return 0;
}  



static void tcpClientDemo(void)
{


    osThreadAttr_t attr;

    attr.name = "tcpClientTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = TASK_STACK_SIZE;
    attr.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)tcpClientTask, NULL, &attr) == NULL) {
        printf("[tcpClientDemo] Failed to create tcpClientTask!\n");
    }

}

APP_FEATURE_INIT(tcpClientDemo);
