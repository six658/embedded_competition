#include <stdio.h>
#include <unistd.h>
#include <stdint.h>

#include "ohos_init.h"
#include "cmsis_os2.h"

#include "bsp_led.h"
#include "bsp_wifi.h"
#include "hi_stdlib.h"
#include "lwip/sockets.h"
#include "lwip/netdb.h"

#include "isp.h"
#include "mfrc522.h"
#include "bsp_oled.h"
#include "los_task_pri.h"
#include <stdbool.h>
#include "http.h"
#include "bsp_uart.h"
#define sector 1 
#define WIFI_SSID "vivo S16"
#define WIFI_PAWD "ccx123456"
unsigned char BLOCK_ADDR = 0x04;
unsigned char auth_mode = 0x60; // 0x60 = 密钥A，0x61 = 密钥B
unsigned char buf[20];              // 目标扇区
unsigned char keyA[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
unsigned char snr[4];                   // 卡片序列号（需先读取）

#define HTTPC_DEMO_RECV_BUFSIZE 512  // 接收缓冲区大小
#define MAX_FILE_SIZE 4500           // 文件最大大小
#define HTTP_PORT 80                 // HTTP默认端口

uint8_t str[] = "NO DOWNLOAD";
uint8_t str2[] = "START USEING";
uint8_t str3[] = "WIFIDOWNLOADING";
typedef enum {
    MODE_DOWNLOAD,
    MODE_INTERACTIVE
} system_mode_t;
char status;		//返回符
char count = 0;
char first_count = 0;
char second_count = 0;
system_mode_t current_mode = MODE_DOWNLOAD;		
unsigned int temp,i;

// 保存文件数据的数组
char file_data_2[1024] = {0};                                              //此处有更改
static uint8_t file_data_1[MAX_FILE_SIZE] = {0};

// HTTP请求头模板

const char *server_ip = "121.41.93.88"; // 替换为您的公网 IP
int port = 9999;                        // 替换为您的服务器端口号
const char *path = "/send";   // 替换为您的请求路径和查询参数
bool bool1 = true;                      // 第一个布尔值 (true)
bool bool2 = true;                      // 第二个布尔值 (false)
uint8_t received_len;
uint8_t recbuf[5];
uint8_t actual_digit=10;
int download_flag=0;

void receive_digit(void) {
    // 从串口接收一个字节
    memset(recbuf, 0, 5);
    received_len = uart0_read_data(recbuf,5);
    printf("接收ai结果传来消息长度%d , 内容：%d\n", received_len, recbuf[0]);
    actual_digit = recbuf[0] - '0';
}

osThreadId_t WIFI_Task_ID;
void WIFI_Task(void)
{
    WifiErrorCode result;
    WiFi_connectHotspots(WIFI_SSID, WIFI_PAWD);
    const char *url = "http://121.41.93.88:9999/success";
    const char *url1 = "http://121.41.93.88:9999/delete";
    char output_url[120] = {0};
    char *url_test;
    while (1) 
    {
        if (http_server_get(url, output_url, sizeof(output_url),file_data_2) == 0) {
            url_test = output_url;
            printf("最终保存的 URL: %s\n", url_test);
            int result = http_client_get(url_test,file_data_1);
            if (result == 0) {
                printf("文件储存数组成功\n");
                http_server_get(url1, output_url, sizeof(output_url),file_data_2);
                download_flag = 1;
            } else {
                printf("无文件储存数组\n");
                download_flag = 0;
            }
        } else {
            printf("请求失败\n");
        }
        sleep(1); // 1s
    }
}
void wifi_task_create(void)
{
    osThreadAttr_t taskOptions;
    taskOptions.name = "wifiTask";       // 任务的名字
    taskOptions.attr_bits = 0;               // 属性位
    taskOptions.cb_mem = NULL;               // 堆空间地址
    taskOptions.cb_size = 1024*8;                 // 堆空间大小
    taskOptions.stack_mem = NULL;            // 栈空间地址
    taskOptions.stack_size = 1024*8;           // 栈空间大小 单位:字节
    taskOptions.priority = osPriorityAboveNormal; // 任务的优先级

    WIFI_Task_ID = osThreadNew((osThreadFunc_t)WIFI_Task, NULL, &taskOptions); // 创建任务
    if (WIFI_Task_ID != NULL)
    {
        printf("ID = %d, WIFI_Task_ID Create OK!\n", WIFI_Task_ID);
    }
}

osThreadId_t ISP_Task_ID;
void ISP_Task(void)
{
    int num_elements=0;  
    while (1) 
    {
        if(download_flag == 1) {
            // // actual_digit=10;
            num_elements = sizeof(file_data_1) / sizeof(file_data_1[0]);
            oled_clear();
            oled_showstring(0,15,"WIFI",24);
            oled_refresh_gram();
            usleep(200*1000);
            printf("download_flag=%d\n", download_flag);
            isp_enter();
            stm32isp_sync();
            stm32isp_erase_all();
            stm32isp_write_bin(file_data_1,  num_elements);
            isp_finish();
            oled_clear();
            oled_showstring(0,15,"NODOWNLOAD",24);
            oled_refresh_gram();
            download_flag = 0;
            // receive_digit();
            // printf("ai%d\n", actual_digit);
            // if(received_len ==0) {
            //     printf("return\n");
            // }
            // if(actual_digit == 0) {
            bool1 = true;
            bool2 = false;
            // }
            // else{
            //     bool1 = false;
            //     bool2 = false;
            // }
            http_client_post(server_ip, port, path, bool1, bool2);
        }
        usleep(100*1000);
    }
}

void isp_task_create(void)
{
    osThreadAttr_t taskOptions;
    taskOptions.name = "ispTask";       // 任务的名字
    taskOptions.attr_bits = 0;               // 属性位
    taskOptions.cb_mem = NULL;               // 堆空间地址
    taskOptions.cb_size = 1024*10;                 // 堆空间大小
    taskOptions.stack_mem = NULL;            // 栈空间地址
    taskOptions.stack_size = 1024*10;           // 栈空间大小 单位:字节
    taskOptions.priority = osPriorityAboveNormal1; // 任务的优先级

    ISP_Task_ID = osThreadNew((osThreadFunc_t)ISP_Task, NULL, &taskOptions); // 创建任务
    if (ISP_Task_ID != NULL)
    {
        printf("ID = %d, ISP_Task_ID Create OK!\n", ISP_Task_ID);
    }
}

osThreadId_t RFID_Task_ID;
void RFID_Task(void)
{
    
    while (1) 
    {
        status = MFRC522_Request(PICC_REQALL, snr);//寻卡
			if (status != MI_OK)
			{    
                
					MFRC522_Reset();
					MFRC522_AntennaOff(); 
					MFRC522_AntennaOn(); 
                    usleep(100*1000);
					continue;
                    
			}
			status = MFRC522_Anticoll(snr);//防冲突
			if (status != MI_OK)
			{    
                usleep(100*1000);
						continue;  
                        
			}
			
			////////以下为超级终端打印出的内容////////////////////////
			printf("MFRC522,卡序列号：\n");	//超级终端显示,
			for(i=0;i<4;i++)
			{
					temp=snr[i];
					printf("MFRC522,%X\n",temp);

			}
            if((snr[0]==0x16) || (snr[0]==0xF3) || (snr[0]==0xB1)|| (snr[0]==0x39) ) {
                current_mode = MODE_INTERACTIVE;
                printf("MFRC522:登陆成功\n");
                count++;
            }
            else {
                printf("MFRC522:登陆失败，无此人信息\n");
                usleep(100*1000);
                continue;  
            }
            
            usleep(2000*1000); // 500ms
    }
}

void rfid_task_create(void)
{
    osThreadAttr_t taskOptions;
    taskOptions.name = "rfidTask";       // 任务的名字
    taskOptions.attr_bits = 0;               // 属性位
    taskOptions.cb_mem = NULL;               // 堆空间地址
    taskOptions.cb_size = 1024*2;                 // 堆空间大小
    taskOptions.stack_mem = NULL;            // 栈空间地址
    taskOptions.stack_size = 1024*5;           // 栈空间大小 单位:字节
    taskOptions.priority = osPriorityNormal; // 任务的优先级

    RFID_Task_ID = osThreadNew((osThreadFunc_t)RFID_Task, NULL, &taskOptions); // 创建任务
    if (RFID_Task_ID != NULL)
    {
        printf("ID = %d, RFID_Task_ID Create OK!\n", RFID_Task_ID);
    }
}

osThreadId_t MAIN_Task_ID;

void MAIN_Task(void) {
    
    // 创建初始下载任务（优先级2）
    
    while(1) {
        // 阻塞等待RFID事件
            if(current_mode == MODE_INTERACTIVE && count==1) {
                // 模式切换：下载 → 交互
                first_count ++ ;

                osThreadSuspend(ISP_Task_ID);// 挂起下载任务

                if(first_count == 1) {
                    isp_enter();
        
                    stm32isp_sync();
                
                    stm32isp_erase_all();
                    oled_clear();
                    oled_showstring(0,15,"USEING",24);
                    oled_refresh_gram();
                    bool1 = false;
                    bool2 = true;
                    http_client_post(server_ip, port, path, bool1, bool2);
                }
                isp_finish();
                second_count=0;
            } else {
                // 模式切换：交互 → 下载
                count = 0;
                current_mode = MODE_DOWNLOAD;
                if(second_count == 0) {
                    bool1 = true;
                    bool2 = true;
                    oled_clear();
                    oled_showstring(0,15,"NODOWNLOAD",24);
                    oled_refresh_gram();
                    http_client_post(server_ip, port, path, bool1, bool2);
                }
                first_count=0;
                second_count=1;
                if (osThreadGetState(ISP_Task_ID) == 3 ) {
                osThreadResume(ISP_Task_ID);
                }          
            }
            usleep(500*1000); // 500ms
    }
}
void main_task_create(void)
{
    osThreadAttr_t taskOptions;
    taskOptions.name = "mainTask";       // 任务的名字
    taskOptions.attr_bits = 0;               // 属性位
    taskOptions.cb_mem = NULL;               // 堆空间地址
    taskOptions.cb_size = 1024*2;                 // 堆空间大小
    taskOptions.stack_mem = NULL;            // 栈空间地址
    taskOptions.stack_size = 1024*3;           // 栈空间大小 单位:字节
    taskOptions.priority = osPriorityNormal; // 任务的优先级

    MAIN_Task_ID = osThreadNew((osThreadFunc_t)MAIN_Task, NULL, &taskOptions); // 创建任务
    if (MAIN_Task_ID != NULL)
    {
        printf("ID = %d, MAIN_Task_ID Create OK!\n", MAIN_Task_ID);
    }
}

static void template_demo(void)
{
    hi_gpio_init(); 
    isp_init();
    isp_enter();
    MFRC522_Init();
    uart1_init(115200);
    oled_init();
    oled_clear();
    printf("普中-Hi3861开发板--远程开发实验\r\n");
    oled_clear();
    oled_showstring(0,15,"NODOWNLOAD",24);
    oled_refresh_gram();
    
    wifi_task_create();
    isp_task_create();
    rfid_task_create();
    main_task_create();
}
SYS_RUN(template_demo);