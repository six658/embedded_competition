/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <hi_early_debug.h>
#include <hi_task.h>
#include <hi_types_base.h>
#include <hi_spi.h>
#include <hi_time.h>
#include <../platform/drivers/spi/spi.h>
#include <hi_gpio.h>
#include <time.h>
#include <hi_i2c.h>
#include "hi_io.h"
#include "hi_gpio.h"
#include "math.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_gpio_ex.h"

#include "vs10xx.h"	
#include "recorder.h"
#include <hi_fs.h>

//wifi头文件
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
#include "hi_stdlib.h"
#include "lwip/sockets.h"
#include "lwip/netdb.h"
#define CONFIG_WIFI_SSID            "iQOO"                            // 要连接的WiFi 热点账号
#define CONFIG_WIFI_PWD             "123456789"                            // 要连接的WiFi 热点密码
static const char *g_request = "socket test tcp\r\n";

#include "iot_uart.h"
#include "hi_uart.h"
#include "iot_errno.h"

#define motor_gpio 6
#define motor_180_gpio 5
int motor_count = 0;
int on_motor_flag=0;//表示上舵机处于闭合状态
void motor_gpio_init(void)
{
    IoTGpioInit(motor_gpio);
    //IoSetFunc(10, 0); /* 将GPIO10定义为普通GPIO功能*/
    IoTGpioSetDir(motor_gpio, IOT_GPIO_DIR_OUT);
    IoTGpioSetOutputVal(motor_gpio, 0);

    IoTGpioInit(motor_180_gpio);
    //IoSetFunc(10, 0); /* 将GPIO10定义为普通GPIO功能*/
    IoTGpioSetDir(motor_180_gpio, IOT_GPIO_DIR_OUT);
    IoTGpioSetOutputVal(motor_180_gpio, 0);
}
void motor(int count)
{
    while (count)
    {
        IoTGpioSetOutputVal(motor_gpio, 1);
        hi_udelay(1160);
        IoTGpioSetOutputVal(motor_gpio, 0);
        hi_udelay(18840);
        hi_udelay(1000000);
        count--;
    }  
}
int get_motor_count(char data)
{
    int count=0;
    if(data=='0'){
        count = 0;
    }else if (data=='1'){
        count = 1;
    }else if (data=='2'){
        count = 2;
    }else if (data=='3'){
        count = 3;
    }else if (data=='4'){
        count = 4;
    }else if (data=='5'){
        count = 5;
    }else if (data=='6'){
        count = 6;
    }
    return count;
}
void motor_0(void)
{
    int count = 10;
    while (count)
    {
        IoTGpioSetOutputVal(motor_180_gpio, 1);
        hi_udelay(500);
        IoTGpioSetOutputVal(motor_180_gpio, 0);
        hi_udelay(19500);
        count--;
    }
}
void motor_90(void)
{
    int count = 10;
    while(count)
    {
        IoTGpioSetOutputVal(motor_180_gpio, 1);
        hi_udelay(1500);
        IoTGpioSetOutputVal(motor_180_gpio, 0);
        hi_udelay(18500);
        count--;
    }
}



void test(int client)
{
    uint16_t count=0;
    // __WaveHeader *wavhead=0;
    __WaveHeader wavhead;
	uint32_t sectorsize=250;  
    uint8_t recbuf[512];						//数据内存	 
 	uint16_t w;
	uint16_t idx=0;	   
    uint8_t recagc=4;					//默认增益为4
 
    VS_HD_Reset();   //硬件复位
    printf("aaa\r\n");
    printf("test====%x\r\n",VS_Ram_Test());//测试SPI通信是否正常，正常的时候打印0X83FF
    VS_Sine_Test();
    VS_HD_Reset();
    VS_Soft_Reset();
    recoder_enter_rec_mode(1024*recagc);
    printf("bbbb\r\n");	
    			
   	while(VS_RD_Reg(SPI_HDAT1)>>8);//printf("read====%d\r\n",VS_RD_Reg(SPI_HDAT1)>>8);			//等到buf 较为空闲再开始  
    if (lwip_write(client, "hello.wav", sizeof("hello.wav")-1) < 0) {
       printf("send failed\r\n");
    }
    printf("begin to luzhi\r\n");
    // //recoder_wav_init(wavhead);              //初始化wav数据
    wavhead.riff.ChunkID=0X46464952;	//"RIFF"
	wavhead.riff.ChunkSize=0;			//还未确定,最后需要计算
	wavhead.riff.Format=0X45564157; 	//"WAVE"
	wavhead.fmt.ChunkID=0X20746D66; 	//"fmt "
	wavhead.fmt.ChunkSize=16; 			//大小为16个字节
	wavhead.fmt.AudioFormat=0X01; 		//0X01,表示PCM;0X01,表示IMA ADPCM
 	wavhead.fmt.NumOfChannels=1;		//单声道
 	wavhead.fmt.SampleRate=8000;		//8Khz采样率 采样速率
 	wavhead.fmt.ByteRate=wavhead.fmt.SampleRate*2;//16位,即2个字节
 	wavhead.fmt.BlockAlign=2;			//块大小,2个字节为一个块
 	wavhead.fmt.BitsPerSample=16;		//16位PCM
  	wavhead.data.ChunkID=0X61746164;	//"data"
 	wavhead.data.ChunkSize=0;			//数据大小,还需要计算  
    printf("test\r\n");
    wavhead.riff.ChunkSize=sectorsize*512+36;	//整个文件的大小-8;
	wavhead.data.ChunkSize=sectorsize*512;		//数据大小
    printf("head_len==%d\r\n",sizeof(__WaveHeader));
    //先发送WAV头数据
    printf("test11\r\n");
   if (lwip_write(client, (char *)&wavhead, sizeof(__WaveHeader)) < 0) {
       printf("send failed\r\n");
   }
    printf("test22\r\n");
    uint8_t temp;
    while(sectorsize>0)
	{
		w=VS_RD_Reg(SPI_HDAT1);	
        printf("ww=%d\r\n",w);
        printf("sectorsize=%d\r\n",sectorsize);
		if((w>=256)&&(w<896)){
            printf("test44\r\n");
			idx=0;				   	 
		  	while(idx<512) 	//一次读取512字节
			{	
				w=VS_RD_Reg(SPI_HDAT0);	   	    
		 		recbuf[idx++]=w&0XFF;
				recbuf[idx++]=w>>8;
			}	
            //发送到服务器  		 
            if (lwip_write(client, (char *)&recbuf,512) < 0) {
                count++;//发送失败计数
            }
			sectorsize--;//扇区数增加1,约为32ms
		}		
	}
    osDelay(200);
    printf("luzhi end\r\n");
    printf("failed count==%d\r\n",count);
    if (lwip_write(client, "end", sizeof("end")-1) < 0) {
        printf("send failed\r\n");
    }
    

}


void test11(int client)
{
    uint16_t count=0;
    // __WaveHeader *wavhead=0;
    __WaveHeader wavhead;
	uint32_t sectorsize=250;
    uint8_t recbuf[512];						//数据内存	 
 	uint16_t w;
	uint16_t idx=0;	   
    uint8_t recagc=4;					//默认增益为4
 
    VS_HD_Reset();   //硬件复位
    printf("aaa\r\n");
    printf("test====%x\r\n",VS_Ram_Test());//测试SPI通信是否正常，正常的时候打印0X83FF
    VS_Sine_Test();
    VS_HD_Reset();
    VS_Soft_Reset();
    recoder_enter_rec_mode(1024*recagc);
    printf("bbbb\r\n");	
    			
   	// while(VS_RD_Reg(SPI_HDAT1)>>8);//printf("read====%d\r\n",VS_RD_Reg(SPI_HDAT1)>>8);			//等到buf 较为空闲再开始  
    // if (lwip_write(client, "hello.wav", sizeof("hello.wav")-1) < 0) {
    //    printf("send failed\r\n");
    // }
    printf("begin to luzhi\r\n");
    // //recoder_wav_init(wavhead);              //初始化wav数据
    wavhead.riff.ChunkID=0X46464952;	//"RIFF"
	wavhead.riff.ChunkSize=0;			//还未确定,最后需要计算
	wavhead.riff.Format=0X45564157; 	//"WAVE"
	wavhead.fmt.ChunkID=0X20746D66; 	//"fmt "
	wavhead.fmt.ChunkSize=16; 			//大小为16个字节
	wavhead.fmt.AudioFormat=0X01; 		//0X01,表示PCM;0X01,表示IMA ADPCM
 	wavhead.fmt.NumOfChannels=1;		//单声道
 	wavhead.fmt.SampleRate=8000;		//8Khz采样率 采样速率
 	wavhead.fmt.ByteRate=wavhead.fmt.SampleRate*2;//16位,即2个字节
 	wavhead.fmt.BlockAlign=2;			//块大小,2个字节为一个块
 	wavhead.fmt.BitsPerSample=16;		//16位PCM
  	wavhead.data.ChunkID=0X61746164;	//"data"
 	wavhead.data.ChunkSize=0;			//数据大小,还需要计算  
    printf("test\r\n");
    wavhead.riff.ChunkSize=sectorsize*512+36;	//整个文件的大小-8;
	wavhead.data.ChunkSize=sectorsize*512;		//数据大小
    printf("head_len==%d\r\n",sizeof(__WaveHeader));
    //先发送WAV头数据
    printf("test11\r\n");
   if (lwip_write(client, (char *)&wavhead, sizeof(__WaveHeader)) < 0) {
       printf("send failed\r\n");
   }
    printf("test22\r\n");
    uint8_t temp;
    while(sectorsize>0)
	{
		w=VS_RD_Reg(SPI_HDAT1);	
        printf("ww=%d\r\n",w);
        printf("sectorsize=%d\r\n",sectorsize);
		if((w>=256)&&(w<896)){
            printf("test44\r\n");
			idx=0;				   	 
		  	while(idx<512) 	//一次读取512字节
			{	
				w=VS_RD_Reg(SPI_HDAT0);	   	    
		 		recbuf[idx++]=w&0XFF;
				recbuf[idx++]=w>>8;
			}	
            //发送到服务器  		 
            if (lwip_write(client, (char *)&recbuf,512) < 0) {
                count++;//发送失败计数
            }
			sectorsize--;//扇区数增加1,约为32ms
		}		
	}
    osDelay(200);
    printf("luzhi end\r\n");
    printf("failed count==%d\r\n",count);
    if (lwip_write(client, "end", sizeof("end")-1) < 0) {
        printf("send failed\r\n");
    }
    

}

//按键1中断回调函数
static volatile int key1_sta = 0;
static void Key1Pressed(void)
{
    key1_sta = 1;
}

//按键2中断回调函数
static volatile int key2_sta = 0;
static void Key2Pressed(void)
{
    if (key2_sta==0){
        key2_sta = 1;//代表请求播放
    } 
    else if(key2_sta == 2){//注意为2时代表正在播放
        key2_sta = 3;//停止播放
    }
    else key2_sta = 0;
}

//按键初始化函数及配置中断函数
void key_gpioinit(void)
{
    IoTGpioInit(2);
    hi_io_set_func(2, 0);
    IoTGpioSetDir(2, IOT_GPIO_DIR_IN);
    hi_io_set_pull(2, 1);//上拉

    IoTGpioInit(8);
    hi_io_set_func(8, 0);
    IoTGpioSetDir(8, IOT_GPIO_DIR_IN);
    hi_io_set_pull(8, 1);//上拉
    
    //配置中断
    IoTGpioRegisterIsrFunc(IOT_IO_NAME_GPIO_2, IOT_INT_TYPE_EDGE,
        IOT_GPIO_EDGE_FALL_LEVEL_LOW,
        Key1Pressed, NULL);

    IoTGpioRegisterIsrFunc(IOT_IO_NAME_GPIO_8, IOT_INT_TYPE_EDGE,
        IOT_GPIO_EDGE_FALL_LEVEL_LOW,
        Key2Pressed, NULL);
}


void GyroTask(void)
{
    IoTWatchDogDisable();//关闭看门狗
    VS_Init();	  				//初始化VS1053
    key_gpioinit();   //初始化中断引脚
    motor_gpio_init();  //初始化舵机控制引脚

    // 在sock_fd 进行监听，在 new_fd 接收新的链接
    int sock_fd;
    // 服务器的地址信息
    struct sockaddr_in send_addr;
    socklen_t addr_length = sizeof(send_addr);
    char recvBuf[1024];
    // 连接Wifi
    WifiConnect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD);
    printf("hello socket test\r\n");
    struct sockaddr_in addr = {0};
    int s, r,client;
    char recv_buf[64];
    addr.sin_family = AF_INET;
    addr.sin_port = PP_HTONS(5000);
    addr.sin_addr.s_addr = inet_addr("192.168.165.111");
    s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) {
        return 1;
    }
    printf("... allocated socket\r\n");
    if (( client= connect(s, (struct sockaddr*)&addr, sizeof(addr)) ) != 0) {
        printf("... socket connect failed errno=%d", errno);
        lwip_close(s);
        return 1;
    }
    printf("... connected\r\n");

    if (lwip_write(client, "process1:12345", strlen("process1:12345")) < 0) {//发送用户名
        lwip_close(s);
        return 1;
    }
    printf("... socket send success\r\n");

    //test(client);


    fd_set read_fds;
    static int flag=0;
    char buf[1024]={0};
    static int paly_flag=0;
    uint16_t i=0;

    while (1) {

        // //按键判断操作
        // if (key1_sta==1){//开始录制语音发送到服务器
        //     printf("key1 press\r\n");
        //     VS_SPK_Set(0);
        //     test(client);
        //     key1_sta = 0;
        // }
        // if (key2_sta==1){//请求播放下发的语音
        //     printf("key2 press#######\r\n");
        //     key2_sta = 2;//为2时代表正在播放
        //     if (lwip_write(client, "play", sizeof("play")-1) < 0) {
        //         printf("send failed\r\n");
        //     }
        // }
        // if (key2_sta==3){
        //     printf("key2 press\r\n");
        //     key2_sta = 0;//代表回到初始状态
        //     if (lwip_write(client, "tingzhi", sizeof("tingzhi")-1) < 0) {
        //         printf("send failed\r\n");
        //     }
        //     paly_flag = 0;
        // }
        

        //process select监听，接收下发的语音文件并播放
        FD_ZERO(&read_fds);
        FD_SET(client,&read_fds);
        struct timeval timeout;
        timeout.tv_sec = 0;
        timeout.tv_usec = 0;
        if (select(client + 1, &read_fds, NULL, NULL, &timeout) < 0) {
            printf("select error\r\n");
        }
        if (FD_ISSET(client, &read_fds)) {
            ssize_t recv_size = recv(client,buf,sizeof(buf),0);
            printf("len==%d\r\n",recv_size);
            if(recv_size>0){
                //printf("recv data is :%s\r\n", buf);
                if(strncmp(buf,"play",4)==0){
                    printf("play begin\r\n");
                    VS_HD_Reset();		   	//硬复位
		            VS_Soft_Reset();  		//软复位 
		            VS_Set_Vol(254);		//设置音量  				 
		            VS_Reset_DecodeTime();	//复位解码时间
                    VS_SPI_SpeedHigh();	//高速
                    paly_flag = 1;
                }
                else if(strncmp(buf,"end",3)==0){
                    printf("play end\r\n");
                    paly_flag = 0;
                    key2_sta = 0;
                    VS_SPK_Set(0);	//关闭板载喇叭
                }
                else if(strncmp(buf,"control:", 8)==0){
                    printf("recv data is :%s\r\n", buf);
                    motor_count = get_motor_count(buf[8]);
                    motor(motor_count);
                    if(on_motor_flag==0){
                        motor_90(); //开上舵机
                        on_motor_flag=1;
                    }
                }
                else if(strncmp(buf,"reset:", 6)==0){
                    motor_0();
                    on_motor_flag = 0;
                    printf("recv data is :%s\r\n", buf);
                    motor_count = get_motor_count(buf[6]);
                    motor(motor_count);
                }
                else if(strncmp(buf,"luzhi", 5)==0){  //语音控制开始录音
                    printf("luzhi\r\n");
                    VS_SPK_Set(0);
                    test11(client);
                } 
                
                if (paly_flag==1){
                    i = 0;
                   do{//主播放循环 
                        if(VS_Send_MusicData(buf+i)==0)i+=32;//给VS10XX发送音频数据
				 	    // else recoder_show_time(VS_Get_DecodeTime());//显示播放时间	   	    
				    }while(i<1024);//循环发送4096个字节
                }   
                memset(buf,0,strlen(buf));
            }
            // memset(buf,0,strlen(buf));
        }
        usleep(10);
    }
}

static void GyroControlTask(void)
{
    osThreadAttr_t attr;

    attr.name = "GyroCntrolDemo";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024 * 10; // 堆栈大小为1024 stack size 1024 * 5
    attr.priority = 25; // 优先级25
    if (osThreadNew((osThreadFunc_t)GyroTask, NULL, &attr) == NULL) {
        printf("[GyroExample] Failed to create GyroTask!\n");
    }
}

APP_FEATURE_INIT(GyroControlTask);

