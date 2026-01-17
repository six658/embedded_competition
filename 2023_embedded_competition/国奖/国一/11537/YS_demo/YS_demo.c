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

#include "lwip/netifapi.h"
#include "lwip/sockets.h"

#include <hi_io.h>
#include <hi_gpio.h>
#include <hi_task.h>
#include <hi_watchdog.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "udp_config.h"
#include "iot_uart.h"
#include "iot_gpio_ex.h"
#include "jy901.h"
#include "YS_demo.h"
#include "PCA9555.h"
#include "PCA9685.h"
#include "iot_errno.h"
#include "hi_types_base.h"
#include "hi_i2c.h"
#include "hi_time.h"
#include "iot_pwm.h"
#include "capture.h"
#include "pwm_control.h"

#include <string.h>
#include <errno.h>
#include <stdlib.h>
#include <stdio.h>

struct STime		stcTime;
struct SAcc 		stcAcc;
struct SGyro 		stcGyro;
struct SAngle 		stcAngle;
struct SMag 		stcMag;
struct SDStatus 	stcDStatus;
struct SPress 		stcPress;
struct SLonLat 		stcLonLat;
struct SGPSV 		stcGPSV;
struct SQ       	stcQ;

char ACCCALSW[5] = {0XFF,0XAA,0X01,0X01,0X00};//进入加速度校准模式
char SAVACALSW[5]= {0XFF,0XAA,0X00,0X00,0X00};//保存当前配置
int16_t speed_right, speed_left;        //电机测速
int16_t speed_right_teager = 500;
int Servo_duty = 315;              //舵机
int servo_given=0;

static int timer_10_Flag = 0;
int time_one =0;

extern PID_STRUCT pid_motor_r,pid_motor_angle,pid_motor_gyro,pid_servo_gyro,pid_servo_angle;      //PID

unsigned char uartWriteBuff[10] = {0};
unsigned char uartReadBuff[256] = {0};

unsigned char uartReadBuff_1[10] = {0};

FunctionCallback g_gfnCallback;

int  DeviceMsgCallback(FnMsgCallBack msgCallBack)
{
    g_gfnCallback.msgCallBack = msgCallBack;
    return 0;
}

int UdpTransportInit(struct sockaddr_in serAddr, struct sockaddr_in remoteAddr)
{
    int sServer = socket(AF_INET, SOCK_DGRAM, 0);
    if (sServer == INVAILD_SOCKET) {
        printf("create server socket failed\r\n");
        close(sServer);
    }
    // 本地主机ip和端口号
    serAddr.sin_family = AF_INET;
    serAddr.sin_port = htons(HOST_PORT);
    serAddr.sin_addr.s_addr = inet_addr(NATIVE_IP_ADDRESS);
    if (bind(sServer, (struct sockaddr*)&serAddr, sizeof(serAddr)) == -1) {
        printf("bind socket failed\r\n");
        close(sServer);
    }
    // 对方ip和端口号
    remoteAddr.sin_family = AF_INET;
    remoteAddr.sin_port = htons(DEVICE_PORT);
    serAddr.sin_addr.s_addr = htons(INADDR_ANY);

    return sServer;
}

void wei_app(int sServer,char recvData[], struct sockaddr_in remoteAddr, int addrLen)
{
    static int recvDataFlag = -1;
    char *sendData = NULL;
    // printf("1\r\n");
    // int retl = lwip_ioctl(sServer,FIONBIO,1);
    if (recvfrom(sServer, recvData, UDP_RECV_LEN, 0, (struct sockaddr*)&remoteAddr, (socklen_t*)&addrLen) > 0) {
        printf("2\r\n");
        // if (strstr(inet_ntoa(remoteAddr.sin_addr), INVALID_VALUE) == NULL) {
        //     printf("A connection was received:%s\r\n", inet_ntoa(remoteAddr.sin_addr));
        //     printf("Received data:%s\r\n", recvData);
        // }
        if (strstr(recvData, WECHAT_MSG_LIGHT_OFF) != NULL) {               //关灯
            printf("Control equipment information received:%s\r\n", recvData);
            recvDataFlag = HI_FALSE;
        } else if (strstr(recvData, WECHAT_MSG_LIGHT_ON) != NULL) {         //开灯
            printf("Control equipment information received:%s\r\n", recvData);
            recvDataFlag = HI_TRUE;
        } else if (strstr(recvData, "forward") != NULL) {               //前进
            printf("Control equipment information received:%s\r\n", recvData);
            recvDataFlag = 3;
            // pid_motor_r.target = 800;

            ///控制球体运动函数
        } else if (strstr(recvData, "stop") != NULL) {               //停止
            printf("Control equipment information received:%s\r\n", recvData);
            recvDataFlag = 4;

            ///控制球体运动函数

        } else if (strstr(recvData, "back") != NULL) {               //后退
            printf("Control equipment information received:%s\r\n", recvData);
            recvDataFlag = 5;
            // pid_motor_r.target = 100;

            ///控制球体运动函数
        } else if (strstr(recvData, "left") != NULL) {               //左拐
            printf("Control equipment information received:%s\r\n", recvData);
            recvDataFlag = 6;

            ///控制球体运动函数
        } else if (strstr(recvData, "right") != NULL) {               //右拐
            printf("Control equipment information received:%s\r\n", recvData);
            recvDataFlag = 7;

            ///控制球体运动函数                 
        } else {
            recvDataFlag = RECV_DATA_FLAG_OTHER;
        }
    }

    memset(recvData,0,sizeof(recvData));        //把recvData中数据清空

    if (recvDataFlag == HI_TRUE) {              //在微信小程序头部显示的数据
        sendData = DEVICE_MSG_LIGHT_ON;
    } else if (recvDataFlag == HI_FALSE) {
        sendData = DEVICE_MSG_LIGHT_OFF;

    } else if (recvDataFlag == 3) {
        sendData = "forward";

    } else if (recvDataFlag == 4) {
        sendData = "stop";

    } else if (recvDataFlag == 5) {
        sendData = "back";

    } else if (recvDataFlag == 6) {
        sendData = "left";

    } else if (recvDataFlag == 7) {
        sendData = "right";

    } else if (recvDataFlag == RECV_DATA_FLAG_OTHER) {
        sendData = "Received a message from the server"; 
    }
    if(recvDataFlag!=-1){
        sendto(sServer, sendData, strlen(sendData), 0, (struct sockaddr*)&remoteAddr, addrLen);
    }
    // hi_sleep(FREE_CPU_TIME_20MS);

}

void sendcmd(unsigned char cmd[5])
{
    unsigned char cmd_w[1] = {0};
	int i;
	for(i=0;i<5;i++){
        cmd_w[0]=cmd[i];
		int ret = IoTUartWrite(IOT_UART_IDX_2, (unsigned char *)cmd_w, sizeof(cmd_w));
    }
}

void usr_uart_config(void)
{
    //串口陀螺仪
    IoTGpioInit(IOT_IO_NAME_GPIO_11);  // 使用GPIO，都需要调用该接口
    IoTGpioInit(IOT_IO_NAME_GPIO_12);  // 使用GPIO，都需要调用该接口
    IoSetFunc(IOT_IO_NAME_GPIO_11, IOT_IO_FUNC_GPIO_11_UART2_TXD);
    IoSetFunc(IOT_IO_NAME_GPIO_12, IOT_IO_FUNC_GPIO_12_UART2_RXD);
    //串口语音模块
    IoTGpioInit(IOT_IO_NAME_GPIO_5);  // 使用GPIO，都需要调用该接口
    IoSetFunc(IOT_IO_NAME_GPIO_5, IOT_IO_FUNC_GPIO_5_UART1_RXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_6);  // 使用GPIO，都需要调用该接口
    IoSetFunc(IOT_IO_NAME_GPIO_6, IOT_IO_FUNC_GPIO_6_UART1_TXD);
    // 初始化UART配置，115200，数据bit为8, 停止位1，奇偶校验为NONE，流控为NONE
    IotUartAttribute g_uart_cfg_2 = {115200, 8, 1, IOT_UART_PARITY_NONE, 500, 500, 0};
    IotUartAttribute g_uart_cfg_1 = {9600, 8, 1, IOT_UART_PARITY_NONE};
    int ret1 = IoTUartInit(IOT_UART_IDX_2, &g_uart_cfg_2);
    int ret2 = IoTUartInit(IOT_UART_IDX_1, &g_uart_cfg_1);
    if ((ret1 != 0)&&(ret2 != 0)) {
        printf("uart init fail\r\n");
    }
}

void JY901_read(void)
{
    unsigned int len = IoTUartRead(IOT_UART_IDX_2, uartReadBuff, sizeof(uartReadBuff));
    if (len >= 11) {          //收到串口2数据
        for (int i=0;i<len-11;i++){
            if (uartReadBuff[i]==0x55) //数据头不对，则重新开始寻找0x55数据头
            {
                switch(uartReadBuff[i+1])//判断数据是哪种数据，然后将其拷贝到对应的结构体中，有些数据包需要通过上位机打开对应的输出后，才能接收到这个数据包的数据
                {
                    case 0x51:	memcpy(&stcAcc,&uartReadBuff[i+2],8);break;
                    case 0x52:	memcpy(&stcGyro,&uartReadBuff[i+2],8);break;
                    case 0x53:	memcpy(&stcAngle,&uartReadBuff[i+2],8);break;
                    default:    break;
                }               
            }//if
        }//for
    }//if 
    // //输出加速度
    // //串口接受到的数据已经拷贝到对应的结构体的变量中了，根据说明书的协议，以加速度为例 stcAcc.a[0]/32768*16就是X轴的加速度，
    // printf("Acc:%.3f %.3f %.3f\r\n",(float)stcAcc.a[0]/32768*16,(float)stcAcc.a[1]/32768*16,(float)stcAcc.a[2]/32768*16);
    // //输出角速度
    // printf("Gyro:%.3f %.3f %.3f\r\n",(float)stcGyro.w[0]/32768*2000,(float)stcGyro.w[1]/32768*2000,(float)stcGyro.w[2]/32768*2000);
    // //输出角度
    // printf("Angle:%.3f %.3f %.3f\n",(float)stcAngle.Angle[0]/32768*180,(float)stcAngle.Angle[1]/32768*180,(float)stcAngle.Angle[2]/32768*180);
    // pid_servo.measure = (float)stcAngle.Angle[1]/32768*180; //这是角度环
    
    //清空数组
    memset(uartReadBuff,0,sizeof(uartReadBuff));
}

void time_ir_YS(void)
{
    time_one++;
    timer_10_Flag = 1;
}

void ASRPOR_read(void)
{
    printf("g");
    unsigned int len = IoTUartRead(IOT_UART_IDX_1, uartReadBuff_1, sizeof(uartReadBuff_1));
    if(uartReadBuff_1[0]){
        printf("p");
        if (uartReadBuff_1[0]=='a')     //前进
        {
            // printf("aaaaaaaaaaaa");
            pid_motor_r.target += 200;
        }else if(uartReadBuff_1[0]=='b'){   //后退
            // printf("bbbbbbbb");
            pid_motor_r.target -= 200;
        }else if(uartReadBuff_1[0]=='c'){   //左
            servo_given -= 20;
        }else if(uartReadBuff_1[0]=='d'){   //右
            servo_given += 20;
        }else if(uartReadBuff_1[0]=='s'){   //停止
            servo_given = 0;
            pid_motor_r.target=0;  
        }else if(uartReadBuff_1[0]=='m'){   //开始旋转
            PCA_WriteReg(PCA9555_REG_OUT1,0x7F);  
        }else if(uartReadBuff_1[0]=='n'){   //停止旋转
            printf("vvvvvvvvv");
            PCA_WriteReg(PCA9555_REG_OUT1,0x3F);
        }
    }   
    printf("%c\r\n",uartReadBuff_1[0]);
    // printf("len=%d\r\n",len);
    
    memset(uartReadBuff_1,0,sizeof(uartReadBuff_1));

}

void cb_timeout_periodic(void)
{
    get_wheel_cnt(&speed_left, &speed_right);
    // pid_motor_r.measure = -1 * speed_right;
    // printf("speedR=%d,servo=%d\n",speed_right,Servo_duty);
}

void ball_control(void)
{
    //舵机环控制    
    Servo_duty = 315 + (int)pid_servo_gyro.output + servo_given;
    if(Servo_duty > Servo_MAX)  //舵机死区
    {
        Servo_duty = Servo_MAX;
    }else if(Servo_duty < Servo_MIN)
    {
        Servo_duty = Servo_MIN;
    }
    PCA9685_setPWM(0,0,Servo_duty); //舵机控制      265---365   315
    
    //电机环控制
    int pid_pwm_out;
    if(pid_motor_r.target < 50 && pid_motor_r.target > -50)
        pid_pwm_out = pid_motor_gyro.output;
    else
        pid_pwm_out = pid_motor_gyro.output + pid_motor_r.output;

    if(pid_pwm_out > 0)      //前进
    {
        PCA_WriteReg(PCA9555_REG_OUT0,0x08);        //换向 0000 1000 向前   0000 0100 向后？   

    }else if(pid_pwm_out < 0)    //后退
    {
        pid_pwm_out = 100 + pid_pwm_out;
        PCA_WriteReg(PCA9555_REG_OUT0,0x04);        //换向 0000 1000 向前   0000 0100 向后？
        // IoTPwmStart(IOT_PWM_PORT_PWM2, (unsigned short)(100 - pid_pwm_out), MOTOR_PWM_FREQ); //变占空比
        // IoTPwmStart(IOT_PWM_PORT_PWM5, (unsigned short)( pid_pwm_out), MOTOR_PWM_FREQ); //右
    }     
    IoTPwmStart(IOT_PWM_PORT_PWM2, (unsigned short)pid_pwm_out, MOTOR_PWM_FREQ); //变占空比
    IoTPwmStart(IOT_PWM_PORT_PWM5, (unsigned short)(100 - pid_pwm_out), MOTOR_PWM_FREQ); //右
    
}

void *UdpServerDemo(const char *param)
{
    (char*)(param);
    osTimerId_t id1; 
    osStatus_t status;

    usr_uart_config();  //串口初始化
//----------JY901S初始化-------------------------------------
    sendcmd(ACCCALSW);
    usleep(100000);//等待模块内部自动校准好，模块内部会自动计算需要一定的时间
    sendcmd(SAVACALSW);
    usleep(100000);//保存当前配置
    printf("JY901S init OK!\r\n");
//----------JY901S初始化-------------------------------------
    init_wheel_codec();     //测速初始化
    InitPCA9555();      //PCA9555初始化
    InitPCA9685();      //PCA9685初始化 
    printf("PCA init OK!\r\n");
    init_pwm_control();
    printf("pwm init OK!\r\n");  

    id1 = osTimerNew(time_ir_YS, osTimerPeriodic, NULL, NULL);
    status = osTimerStart(id1, 2);      //定时器1

    printf("ALL init OK!\r\n");
    printf(" This Pegasus YS demo\r\n");

    while (1) {
        usleep(1);
        /* 255长度 */
        if (timer_10_Flag==1){
            timer_10_Flag=0;
            JY901_read();
            cb_timeout_periodic();
            ASRPOR_read();
            // SCI_Send_Datas(IOT_UART_IDX_0);

            //电机轴
            // pid_motor_r.target = pid_motor_gyro.output;  目标速度自己给
            pid_motor_r.measure = -1 * speed_right;
            PID(&pid_motor_r);      //PID调节速度

            // pid_motor_angle.measure = (float)stcAngle.Angle[0]/32768*180;
            // pid_motor_angle.target = pid_motor_r.output;
            // PID(&pid_motor_angle);

            pid_motor_gyro.measure = (float)stcGyro.w[0]/32768*2000;
            // pid_motor_gyro.target = pid_motor_angle.output;
            pid_motor_gyro.target = 0;
            PID(&pid_motor_gyro);

            //舵机轴
            // pid_servo_angle.measure =  (float)stcAngle.Angle[1]/32768*180;         
            // PID(&pid_servo_angle);

            pid_servo_gyro.measure = (float)stcGyro.w[1]/32768*2000;
            // pid_servo_gyro.target = pid_servo_angle.output;
            pid_servo_gyro.target = 0;
            PID(&pid_servo_gyro);

            ball_control();
        }
        // printf("time_one=%d\r\n",time_one);
        time_one=0;
    }
    return NULL;
}

void Wechatdemo(void)
{
    struct sockaddr_in serAddr = {0};
    struct sockaddr_in remoteAddr = {0};
    int sServer = 0;
    int addrLen = sizeof(remoteAddr);
    char recvData[UDP_RECV_LEN] = {0};
    sServer = UdpTransportInit(serAddr, remoteAddr);    //UDP局域网连接

    while (1)
    {
        usleep(10000);
        wei_app(sServer,recvData,remoteAddr,addrLen);
    }
    close(sServer);


    return NULL;
}

static void UDPTransport(void)
{
    osThreadAttr_t attr;
    // printf("kkkkkkkkkkkkkkkkkkkkkkkkkk");
#ifdef CONFIG_WIFI_AP_MODULE
    if (hi_wifi_start_softap() != 0) {
        printf("open softap failure\n");
        return;
    }
    printf("open softap ok\n");
#elif defined(CONFIG_WIFI_STA_MODULE)
    /* start wifi sta module */
    WifiStaModule();
#endif
    hi_watchdog_disable();
    attr.name = "udp demo";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;                                                      
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = UDP_TASK_STACKSIZE;
    attr.priority = UDP_TASK_PRIOR;

    if (osThreadNew((osThreadFunc_t)UdpServerDemo, NULL, &attr) == NULL) {
        printf("[UDP] Falied to create udp demo!\n");
    }


    attr.name = "Wechatdemo";
    attr.priority = 15;
    if (osThreadNew((osThreadFunc_t)Wechatdemo, NULL, &attr) == NULL) {
        printf("[UDP] Falied to create udp demo!\n");
    }


}

SYS_RUN(UDPTransport);