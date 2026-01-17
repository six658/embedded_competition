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

#include <hi_task.h>
#include <string.h>
#include <hi_wifi_api.h>
#include <hi_mux.h>
#include <hi_io.h>
#include <hi_gpio.h>
#include "iot_config.h"
#include "iot_log.h"
#include "iot_main.h"
#include "iot_profile.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_uart.h"
#include "hi_uart.h"
#include "publicshare.h"
#include <stdio.h>
#include <unistd.h>
#include <math.h>
#include <stdlib.h>
#include <pthread.h>

#include "iot_gpio_ex.h"
#include "iot_gpio.h"

#include "iot_watchdog.h"
#include "iot_errno.h"
#include "hi_i2c.h"
#include "sg90.h"
#include "hi_time.h"
/* attribute initiative to report */
#define TAKE_THE_INITIATIVE_TO_REPORT
#define ONE_SECOND                          (1000)
/* oc request id */
#define CN_COMMADN_INDEX                    "commands/request_id="
#define WECHAT_SUBSCRIBE_LIGHT              "light"
#define WECHAT_SUBSRIBE_CLERN                "cleann"
#define WECHAT_SUBSCRIBE_FORWORD             "forwardd"
#define WECHAT_SUBSCRIBE_LEFT                "lefft"
#define WECHAT_SUBSCRIBE_RIGHT               "rightt"
#define WECHAT_SUBSCRIBE_BEHIND                "behindd"
#define WECHAT_SUBSCRIBE_STOPCAR                "stopcar"
#define WECHAT_SUBSCRIBE_STOPFOR                "stopfour"
#define WECHAT_SUBSCRIBE_BIGGER                "bigg"
#define WECHAT_SUBSCRIBE_SMALL                "smalll"
#define WECHAT_SUBSCRIBE_AXY                "axy"
#define WECHAT_SUBSCRIBE_LIGHT_ON_STATE     "1"
#define WECHAT_SUBSCRIBE_LIGHT_OFF_STATE    "0"
#define WECHAT_GO_FORWARD    "1"
#define WECHAT_GO_LEFT    "2"
#define WECHAT_GO_RIGHT     "3"
#define WECHAT_GO_BEHIND     "4"
#define WECHAT_GO_STOP    "0"
#define UART_BUFF_SIZE 1024
#define TASK_SLEEP_1000MS (1000)
#define STACK_SIZE 1024
#define OS_DELAY 100
#define OS_DELAYONE 20
double send_buff[32] = {0};  // 网传缓存 发送
static hi_u8 mpu6050_data[14] = {0};   // 直采数据
static hi_u8 data_len = 14;            // 直采数组长度
char templatureee[20];
sharedata sharedadada;
int resettt=-1;
char svvv[20];
char howcmcm[20];
char temper[20]={"No Data"};
double axyz=0;
double ax=0;
double ay=0;
double az=0;
double v_sudu=0;
double howlong=0;
double offsetX=0;
double offsetY=0;
double offsetZ=0;
int flash_flag;
double tempped=0;
char weidu[20]={"No signal"};
char jingdu[20]={"No signal"};
int flash_flag=0;
int claeasd=-1;
double a_present=0;
double a_average=0;
double a_previous=0;
double v_present=0;
double v_previous=0;
double v_average=0;
double s_present=0;
double s_all=0;
static int car_mode=0;
static  int c42_statre=-1;
static int clearn_mode=-1;
static hi_s16 value[7] = {0};          // 字节数组转整形结果值
hi_double mpu_ds[14] = {0}; 
hi_u8 mpu_ln = 14;
int gps_xinhao;
int howlongflag=0;
int g_ligthStatus1 = 0;
int g_clearnstate = -1;
int times;
int uart_flag=1;
int test_flag=1;
osMutexId_t* mutex;
int commondflag=0;
int openai_flag=-1;
int closeai_flag=-1;
int change_flag=-1;
typedef void (*FnMsgCallBack)(hi_gpio_value val);
typedef struct FunctionCallback {
    hi_bool  stop;
    hi_u32 conLost;
    hi_u32 queueID;
    hi_u32 iotTaskID;
    FnMsgCallBack    msgCallBack;
}FunctionCallback;
FunctionCallback g_functinoCallback;
double howlongsave=0;
int quexian_num=0;
char classquexian[20]={"0"};
char positionnn_class[20]={"0"};
char vvvv[20]={"0"};
char ssss[20]={"0"};
char uartbufftaurus[UART_BUFF_SIZE]={0};
uint32_t ledtaurus = 0;
static hi_void Mpu6050_I2c_Write(hi_u8 addr, hi_u8 data)
{
    hi_u8 data_send_buf[] = {addr, data};

    hi_u32 status = 0;  // 状态

    hi_i2c_data mpu6050_i2c_data = {0};

    mpu6050_i2c_data.send_buf = data_send_buf;
    mpu6050_i2c_data.send_len = 2;

    status = hi_i2c_write(HI_I2C_IDX_0, 0xD0, &mpu6050_i2c_data);   // 0xD0 MPU6050地址

    if(status != HI_ERR_SUCCESS)
    {
        // printf("\n [Mpu6050_I2c_Write] Failed \n");
    }
}


//  读取 n条 数据
static hi_void Mpu6050_I2c_Read(hi_u8 addr, hi_u8* data_receive_buf, hi_u32 data_receive_len)
{
    hi_u8 data_send_buf[] = {addr};

    hi_u32 status = 0;  // 状态

    hi_i2c_data mpu6050_i2c_data = {0};

    mpu6050_i2c_data.send_buf = data_send_buf;
    mpu6050_i2c_data.send_len = 1;

    status = hi_i2c_write(HI_I2C_IDX_0, 0xD0, &mpu6050_i2c_data);   // 0xD0 MPU6050地址

    if(status != HI_ERR_SUCCESS)
    {
        // printf("\n [Mpu6050_I2c_Read] Write Failed \n");
    }

    mpu6050_i2c_data.receive_buf = data_receive_buf;
    mpu6050_i2c_data.receive_len = data_receive_len;

    status = hi_i2c_read(HI_I2C_IDX_0, 0xD1, &mpu6050_i2c_data);

    if(status != HI_ERR_SUCCESS)
    {
        // printf("\n [Mpu6050_I2c_Read] Read Failed \n");
    }
}


//  0x6B    电源管理寄存器1
//  0x6C    电源管理寄存器2 

//  0x1B    陀螺仪配置寄存器
//  0x1C    加速度计配置寄存器
//  0x19    采样频率分频器
//  0x1A    配置寄存器

//  0x38    中断使能寄存器
//  0x6A    用户控制寄存器
//  0x23    FIFO使能寄存器
//  0x37    中断/旁路设置寄存器
//  0x75    器件ID寄存器

// MPU6050 初始设置  这个参数 最后根据实际情况 不断修正
hi_void Mpu6050_Init(hi_void)
{
    Mpu6050_I2c_Read(0x75, mpu6050_data, 1);    // 0x75 MPU6050的设备标识地址

    if(mpu6050_data[0] == 0x68) // 读取标识位ID==0x68表明设备在线正常
    {

        Mpu6050_I2c_Write(0x6b, 0x80);  // [7] = 1 复位 所有数据自动清零
        hi_udelay(100 * 1000);          // 等待100ms

        Mpu6050_I2c_Write(0x6b, 0x00);  // 唤醒 正常模式 温度计使能 内部8MHz晶振

        Mpu6050_I2c_Write(0x1b, 0x18);  // 角速度 不自检 测量范围 2000dps
        Mpu6050_I2c_Write(0x1c, 0x00);  // 加速度 不自检 测量范围 2g

        Mpu6050_I2c_Write(0x19, 0x07);  // 采样率 125Hz
        Mpu6050_I2c_Write(0x1a, 0x06);  // 低通滤波频率 5Hz   

        Mpu6050_I2c_Write(0x38, 0x00);  // 关闭所有中断
        Mpu6050_I2c_Write(0x6a, 0x00);  // i2c 主模式
        Mpu6050_I2c_Write(0x23, 0x00);  // fifo 关闭
        
        Mpu6050_I2c_Write(0x37, 0x80);  // int引脚低电平有效
        Mpu6050_I2c_Write(0x6c, 0x00);  // 加速器、陀螺仪工作
        // printf("\n car_mpu6050 [Mpu6050_Init] \n");

    }

    
}

// 3861接入端口设置 i2c设置
hi_void Hi3861_Gpio_Init(hi_void)
{
    hi_u32 ret;

    hi_io_set_func(HI_IO_NAME_GPIO_13, HI_IO_FUNC_GPIO_13_I2C0_SDA);
    hi_io_set_func(HI_IO_NAME_GPIO_14, HI_IO_FUNC_GPIO_14_I2C0_SCL);

    ret = hi_i2c_init(HI_I2C_IDX_0, 400000);

    if (ret != HI_ERR_SUCCESS)
    {
        // printf(" [hi_i2c_init] Failed \n");
    }
}


// 返回 字节型数据

// 返回整数数据 hi_u8 mpu6050_data[14] = {0} hi_u8 data_len = 14;
hi_void Mpu6050_Measure_By(hi_u8 *datas, hi_u8 len)
{
    Mpu6050_I2c_Read(0x3b, datas, len);

    // printf("\n car_mpu6050 [Mpu6050_Measure_By] \n");
}


// 返回整数数据 hi_s16 datas[7] = {0};
hi_void Mpu6050_Measure_Sh(hi_s16 *datas)
{
    Mpu6050_Measure_By(mpu6050_data, data_len); 

    datas[0] = (hi_s16)mpu6050_data[0] << 8 | mpu6050_data[1];      // accel x
    datas[1] = (hi_s16)mpu6050_data[2] << 8 | mpu6050_data[3];      // accel y
    datas[2] = (hi_s16)mpu6050_data[4] << 8 | mpu6050_data[5];      // accel z
    datas[3] = (hi_s16)mpu6050_data[6] << 8 | mpu6050_data[7];      // temperature
    datas[4] = (hi_s16)mpu6050_data[8] << 8 | mpu6050_data[9];      // gyro x
    datas[5] = (hi_s16)mpu6050_data[10] << 8 | mpu6050_data[11];    // gyro y
    datas[6] = (hi_s16)mpu6050_data[12] << 8 | mpu6050_data[13];    // gyro z

    // printf("\n car_mpu6050 [Mpu6050_Measure_Sh] \n");
}

// 返回浮点结果 hi_double *datas[7] = {0.0}; 
hi_void Mpu6050_Measure_Do(hi_double *datas)
{
    Mpu6050_Measure_Sh(value);

    datas[0] = (hi_double)value[0]/32768*2*980; // 单位 厘米 
    datas[1] = (hi_double)value[1]/32768*2*980; 
    datas[2] = (hi_double)value[2]/32768*2*980; 

    datas[3] = (hi_double)value[3]/340+36.53;

    datas[4] = (hi_double)value[4]/32768*2000; 
    datas[5] = (hi_double)value[5]/32768*2000; 
    datas[6] = (hi_double)value[6]/32768*2000;  

    // printf("\n car_mpu6050 [Mpu6050_Measure_Do] \n");
}


// 加速度 在XY 平面的方向 和 大小 把字节数据
hi_void Mpu6050_ACC(hi_u8 *ds, hi_s32 *ac)
{
    if(ds == NULL)
    {
        return;
    }

    short ax = (short)ds[0] << 8 | ds[1];        // accel x
    short ay = (short)ds[2] << 8 | ds[3];        // accel y

    // ax 与 ay （atan）反正切 求方向 ， sqrt(ax * ax + ay * ay) = 加速度大小

    int ax1 = abs(ax);
    int ay1 = abs(ay);

    double ax2 = (double)ax1/32768*2*9800;    // 1g = 9800毫米
    double ay2 = (double)ay1/32768*2*9800; 

    double av = sqrt(ax2 * ax2 + ay2 * ay2);

    // 反正切函数 求弧度
    double an = atan( (double)ay1 / (double)ax1 );

    // 弧度转角度
    an = an * 180 / 3.14159;

    // 第一象限 没变化

    // 第二象限
    if (ax < 0 && ay >= 0)
    {
        an = 180 - an;
    }

    // 第三象限
    if (ax < 0 && ay < 0)
    {
        an = 180 + an;
    }

    // 第四象限
    if (ax >= 0 && ay < 0)
    {
        an = 360 - an;
    }    

    ac[0] = (hi_s32)an;
    ac[1] = (hi_s32)av;

    // printf("\n car_mpu6050 [Mpu6050_ACC] aa = %lf, av = %lf \n", an, av);
}
void Uart1GpioInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_0);

    // 设置GPIO0的管脚复用关系为UART1_TX Set the pin reuse relationship of GPIO0 to UART1_ TX
    IoSetFunc(IOT_IO_NAME_GPIO_0, IOT_IO_FUNC_GPIO_0_UART1_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_1);

    // 设置GPIO1的管脚复用关系为UART1_RX Set the pin reuse relationship of GPIO1 to UART1_ RX
    IoSetFunc(IOT_IO_NAME_GPIO_1, IOT_IO_FUNC_GPIO_1_UART1_RXD);
}


void Uart1Config(void)
{
    uint32_t ret;

    /* 初始化UART配置，波特率 9600，数据bit为8,停止位1，奇偶校验为NONE */
    /* Initialize UART configuration, baud rate is 9600, data bit is 8, stop bit is 1, parity is NONE */
    IotUartAttribute uart_attr = {
        .baudRate = 9600,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };

    ret = IoTUartInit(HI_UART_IDX_1, &uart_attr);
    // if (ret != IOT_SUCCESS) {
    //     printf("Init Uart1 Falied Error No : %d\n", ret);
    //     return;
    // }
}
void Uart1taurus(void)
{
    uint32_t ret;

    /* 初始化UART配置，波特率 9600，数据bit为8,停止位1，奇偶校验为NONE */
    /* Initialize UART configuration, baud rate is 9600, data bit is 8, stop bit is 1, parity is NONE */
    IotUartAttribute uart_attr = {
        .baudRate = 115200,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };

    ret = IoTUartInit(HI_UART_IDX_1, &uart_attr);
    if (ret != IOT_SUCCESS) {
        printf("Init Uart1 Falied Error No : %d\n", ret);
        return;
    }else {
        printf("init uart1 taurus success");
    }
    printf("the bandrate is %d",uart_attr.baudRate);

}
void calibrateAccelOffset(double *offsetX, double *offsetY, double *offsetZ) {
    const int numSamples = 20; // 样本数
    double sumX = 0, sumY = 0, sumZ = 0;
    double ax1,ay1,az1;
   
    // 读取加速度计的原始数据，并计算和
    for (int i = 0; i < numSamples; ++i) {
        // 读取加速度计的原始数据，将其存储在ax、ay、az中
        // TODO: 在这里添加读取加速度计数据的代码
        Mpu6050_Measure_Do(mpu_ds);
        sumX += mpu_ds[0];
        sumY += mpu_ds[1];
        sumZ += mpu_ds[2];
        // 延时一段时间，以便获取不同的样本
        hi_udelay(10);
    }

    // 计算平均值
    double avgX = sumX / numSamples;
    double avgY = sumY / numSamples;
    double avgZ = sumZ / numSamples;

    // 计算偏移值
    *offsetX = -avgX;
    *offsetY = -avgY;
    *offsetZ = -avgZ; // 假设重力加速度为9.8m/s^2，则Z轴偏移值为1g
    // printf("xx%lf          yy%lf           zz%lf",avgX,avgY,avgZ);

}


static void DeviceConfigInit(hi_gpio_value val)
{
    hi_io_set_func(HI_IO_NAME_GPIO_9, HI_IO_FUNC_GPIO_9_GPIO);
    hi_gpio_set_dir(HI_GPIO_IDX_9, HI_GPIO_DIR_OUT);
    hi_gpio_set_ouput_val(HI_GPIO_IDX_9, val);
}
static void DeviceConfigInit1(hi_gpio_value val)
{
    hi_io_set_func(HI_IO_NAME_GPIO_5, HI_IO_FUNC_GPIO_5_GPIO);
    hi_gpio_set_dir(HI_GPIO_IDX_5, HI_GPIO_DIR_OUT);
    hi_gpio_set_ouput_val(HI_GPIO_IDX_5, val);
}
static int  DeviceMsgCallback(FnMsgCallBack msgCallBack)
{
    g_functinoCallback.msgCallBack = msgCallBack;
    return 0;
}

static void wechatControlDeviceMsg(hi_gpio_value val)
{
    DeviceConfigInit(val);
}
static void wechatControlDeviceMsg1(hi_gpio_value val)
{
    DeviceConfigInit1(val);
}
// < this is the callback function, set to the mqtt, and if any messages come, it will be called
// < The payload here is the json string
static void DemoMsgRcvCallBack(int qos, const char *topic, const char *payload)
{

    IOT_LOG_DEBUG("RCVMSG:QOS:%d TOPIC:%s PAYLOAD:%s\r\n", qos, topic, payload);
    /* 云端下发命令后，板端的操作处理 */
    if (strstr(payload, WECHAT_SUBSCRIBE_LIGHT) != NULL) {
        if (strstr(payload, WECHAT_SUBSCRIBE_LIGHT_OFF_STATE) != NULL) {
            // wechatControlDeviceMsg(HI_GPIO_VALUE1);
            g_ligthStatus1 = 0;
            claeasd=0;
            uart_flag=0;
            // openai_flag=0;
            
        } else {
            // wechatControlDeviceMsg(HI_GPIO_VALUE0);
            g_ligthStatus1 = 1;
            test_flag=1;
        
            uart_flag=1;
            // openai_flag=1;
            
        }
    }
    if (strstr(payload, "openaii") != NULL) {
        if (strstr(payload, WECHAT_SUBSCRIBE_LIGHT_OFF_STATE) != NULL) {
            openai_flag = 0;
            change_flag=1;
        } else {
            openai_flag = 1;
            change_flag=1;
        }
    }
     if (strstr(payload, WECHAT_SUBSRIBE_CLERN) != NULL) {
        if (strstr(payload, WECHAT_SUBSCRIBE_LIGHT_OFF_STATE) != NULL) {
            wechatControlDeviceMsg1(HI_GPIO_VALUE1);
            g_clearnstate = 0;
        } else {
            wechatControlDeviceMsg1(HI_GPIO_VALUE0);
            g_clearnstate = 1;
        }
    }
    if(strstr(payload, WECHAT_SUBSCRIBE_FORWORD)!=NULL){
        if(strstr(payload, WECHAT_SUBSCRIBE_LIGHT_ON_STATE) != NULL)
        {
            car_mode=1;
        }
        // car_mode=1;
    }else if(strstr(payload, WECHAT_SUBSCRIBE_LEFT)!=NULL){
        if(strstr(payload, WECHAT_SUBSCRIBE_LIGHT_ON_STATE) != NULL)
        car_mode=2;
    }else if(strstr(payload, WECHAT_SUBSCRIBE_RIGHT)!=NULL){
        if(strstr(payload, WECHAT_SUBSCRIBE_LIGHT_ON_STATE) != NULL)
        car_mode=3;
    }else if(strstr(payload, WECHAT_SUBSCRIBE_BEHIND)!=NULL){
        if(strstr(payload, WECHAT_SUBSCRIBE_LIGHT_ON_STATE) != NULL)
        car_mode=4;
    }else if(strstr(payload, WECHAT_SUBSCRIBE_STOPCAR)!=NULL){
        if(strstr(payload, WECHAT_SUBSCRIBE_LIGHT_ON_STATE) != NULL)
        {
           car_mode=5;
        //    howlongsave+=howlong;
        //    v_sudu=0;
        //     howlong=0;
        //     howlongflag++;
        }
        // else 
        //  car_mode=0;
    }
    if(strstr(payload, WECHAT_SUBSCRIBE_BIGGER)!=NULL){
        if(strstr(payload, WECHAT_SUBSCRIBE_LIGHT_OFF_STATE) != NULL)
        c42_statre=0;
        else c42_statre=1;
    }else if(strstr(payload, WECHAT_SUBSCRIBE_SMALL)!=NULL){
        if(strstr(payload, WECHAT_SUBSCRIBE_LIGHT_OFF_STATE) != NULL)
        c42_statre=0;
        else c42_statre=2;
    }else if(strstr(payload, WECHAT_SUBSCRIBE_STOPFOR)!=NULL){
        if(strstr(payload, WECHAT_SUBSCRIBE_LIGHT_OFF_STATE) != NULL)
        c42_statre=0;
        else c42_statre=0;
    }
    if(strstr(payload,"reset")!=NULL){
        if(strstr(payload, WECHAT_SUBSCRIBE_LIGHT_ON_STATE) != NULL)
        resettt=1;
    }
    return HI_NULL;
}
void Mpu6050_rdd()
{
    if(flash_flag==0)
    {calibrateAccelOffset(&offsetX,&offsetY,&offsetZ);
    flash_flag=1;
    }
    else{
        Mpu6050_Measure_Do(mpu_ds);
      if(car_mode==1)
       {

           ax = mpu_ds[0]+offsetX;
          ay = mpu_ds[1]+offsetY;
          az = mpu_ds[2]+offsetZ;
    //       ax = mpu_ds[0];
    //       ay = mpu_ds[1];
    //       az = mpu_ds[2];
            // send_buff[3] = mpu_ds[3]*100000;
         // inttemp=mpu_ds[3]*10;
         axyz= sqrt((ax*ax)+(ay*ay)+(az*az))-1.1;
         if (car_mode==1){
            if (axyz<=30){
                // sprintf(vvvv,"%.2lf",v_previous);
                strcpy(vvvv, "abnormal");
            }else{
                strcpy(vvvv, "normal");
            }
         }
      
         
        //  printf("The jiasudu is  %lf",axyz);

        //   a_present = axyz;
        //   a_average = (a_present + a_previous)  / 2;
        //   v_present = v_previous + a_average * 1.020080 ;

        //    v_average = (v_previous + v_present) / 2;
        //   s_present = v_previous * 1.020080 + 0.5 * a_average  * 1.020080 * 1.020080;

        //   a_previous = a_average;
        //   v_previous = v_present;
        //  s_all = s_all + s_present; 

        //  sprintf(vvvv,"%.2lf",v_previous);
        //  sprintf(ssss,"%.2lf",s_all);
    // v_sudu=v_present;
    // howlong=s_all;
    }
    // else{
    //     v_previous=0;
    //     a_previous=0;
    }
    // printf("v_sudu: %lf      howlong: %lf ",v_previous,s_all);
    // }
    sprintf(temper,"%2.2lf",mpu_ds[3]-5);
     
}
/* publish sample */
//编码编码json编码记得编码！！！！！！！！！
//编码json！！！！！！
//编码编码json编码记得编码！！！！！！！！！
//编码json！！！！！！
//编码编码json编码记得编码！！！！！！！！！
//编码json！！！！！！
//编码编码json编码记得编码！！！！！！！！！
//编码json！！！！！！
//编码编码json编码记得编码！！！！！！！！！
//编码json！！！！！！
//编码编码json编码记得编码！！！！！！！！！
//编码json！！！！！！
//编码编码json编码记得编码！！！！！！！！！
//编码json！！！！！！
//编码编码json编码记得编码！！！！！！！！！
//编码json！！！！！！
//编码编码json编码记得编码！！！！！！！！！
//编码json！！！！！！
//编码编码json编码记得编码！！！！！！！！！
//编码json！！！！！！
//编码编码json编码记得编码！！！！！！！！！
//编码json！！！！！！
//编码编码json编码记得编码！！！！！！！！！
//编码json！！！！！！
//编码编码json编码记得编码！！！！！！！！！
//编码json！！！！！！
//编码编码json编码记得编码！！！！！！！！！
//编码json！！！！！！
//编码编码json编码记得编码！！！！！！！！！
//编码json！！！！！！
//编码编码json编码记得编码！！！！！！！！！
//编码json！！！！！！
hi_void IotPublishSample(void)
{
    /* reported attribute */
    WeChatProfile weChatProfile = {
        .subscribeType = "type",
        .status.subState = "state",
        .status.subReport = "reported",
        .status.reportVersion = "version",
        .status.Token = "clientToken",
        /* report motor */
        .reportAction.subDeviceActionbadmessage = "badmessage",
        .reportAction.badmessagedat = quexian_num, /* 30 :temperature data */
        /* report possition */
        .reportAction.subDeviceActionpositionnn = "positionnn",
        .reportAction.positionnndat = positionnn_class, /* 30 :temperature data */
        /* report possition */
        .reportAction.subDeviceActionbadzonglie = "badzonglie",
        .reportAction.badzongliedat = classquexian, /* 30 :temperature data */
        .reportAction.subDeviceActionlatitude= "latitude",
        .reportAction.latitude= weidu,
        // .reportAction.subDeviceActionMotor = "motor",
        // .reportAction.motorActionStatus = 1, /* 0 : motor off */
        /* report temperature */
        .reportAction.subDeviceActionTemperature = "temperature",
        .reportAction.temperatureData = temper, /* 30 :temperature data */
        /* report humidity */
        .reportAction.subDeviceActionHumidity = "humidity",
        .reportAction.humidityActionData = vvvv, /* humidity data */
        /* report light_intensity */
        .reportAction.subDeviceActionLightIntensity = "light_intensity",
        .reportAction.lightIntensityActionData = ssss, /* 60 : light_intensity */
        .reportAction.subDeviceActionlongitude= "longitude",
        .reportAction.longitude= jingdu,
        // .reportAction.subDeviceActionaxy= "longitude",
        // .reportAction.temperatureData = jingdu,
        /* report classes */
        
    };
    /* report light 这里改端口*/
    if (g_ligthStatus1 == 1) {
        weChatProfile.reportAction.subDeviceActionclean = "cleann";
        weChatProfile.reportAction.lightActionStatus = 1; /* 1: light on */
    } else if (g_ligthStatus1 == 0) {
        weChatProfile.reportAction.subDeviceActionclean = "cleann";
        weChatProfile.reportAction.lightActionStatus = 0; /* 0: light off */
    } else {
        weChatProfile.reportAction.subDeviceActionclean = "cleann";
        weChatProfile.reportAction.lightActionStatus = 0; /* 0: light off */
    }
    if (clearn_mode == 1) {
        weChatProfile.reportAction.subDeviceActionclean = "cleann";
        weChatProfile.reportAction.clean = 1; /* 1: light on */
    } else if (clearn_mode == 0) {
        weChatProfile.reportAction.subDeviceActionclean = "cleann";
        weChatProfile.reportAction.clean = 0; /* 0: light off */
    } else {
        weChatProfile.reportAction.subDeviceActionclean = "cleann";
        weChatProfile.reportAction.clean = 0; /* 0: light off */
    }
    /* profile report */
    IoTProfilePropertyReport(CONFIG_USER_ID, &weChatProfile);
    // TaskMsleep(ONE_SECOND);
}

double dm_to_dd(double dm) {
    // 获取度部分
    double degree = (int)(dm / 100);
    // 获取分部分
    double minute = dm - degree * 100;
    // 将度分转换为小数形式
    double decimal = degree + minute / 60;
    
    return decimal;
}
osThreadId_t newThread(char *name, osThreadFunc_t func, int*arg)
{
    osThreadAttr_t attr = {
        name, 0, NULL, 0, NULL, 1024*5, osPriorityNormal, 0, 0
    };
    osThreadId_t tid = osThreadNew(func, arg, &attr);
    if (tid == NULL) {
        printf("[Thread Test] osThreadNew(%s) failed.\r\n", name);
    } else {
        printf("[Thread Test] osThreadNew(%s) success, thread id: %d.\r\n", name, tid);
    }
    return tid;
}


void processmontor(void)
{
    static long long oldtime1=0;
    // static long long oldtime2=0;
   long long nowtime1;
   long long nowtime2;
   
    if(claeasd==1){
        oldtime1= sharedadada.get_time_old;
        nowtime1=hi_get_us();
        
        if((nowtime1-oldtime1 )<=5000000)
        {
            return;
        }else {
            car_mode=0;
            g_clearnstate=1;
        }
        if((nowtime1 -oldtime1 )>=12000000){
                car_mode=1;
                g_clearnstate=0;
                claeasd=0;

            }
    }

}
void threadTest(int *arg)
{
    // static int count = 0;
    // printf("%s\r\n", (char *)arg);
    // static writeflag=0;
    osThreadId_t tid = osThreadGetId();
    printf("[Thread Test] threadTest osThreadGetId, thread id:%p\r\n", tid);
    while (1) {
        if(g_ligthStatus1==1)
        {   
            if((openai_flag==1)&&(change_flag==1)){
                int ret = IoTUartWrite(HI_UART_IDX_1, "openai", 6);
            if (ret > 0) {
                printf("IoTUartWrite success success\n");
            } else {

            }
            change_flag=0;
            // openai_flag=0;
            }


            if((openai_flag==0)&&(change_flag==1)){
                int ret = IoTUartWrite(HI_UART_IDX_1, "closai", 6);
            if (ret > 0) {
                printf("IoTUartWrite success success\n");
            } else {

            }
            change_flag=0;
            }
            // if(writeflag==0)
            // {
            //     IoTUartWrite(HI_UART_IDX_1, "openai", 6);
            //     writeflag=1;
            // }


            //此处是调试的注释
            // sharedadada.get_time_old=hi_get_us();
            // g_ligthStatus1=0;

            ledtaurus = IoTUartRead(HI_UART_IDX_1, uartbufftaurus, UART_BUFF_SIZE);
            if(ledtaurus>0){
                if (strstr(uartbufftaurus, "liefeng") != NULL){
                    quexian_num++;
                    strcpy(classquexian, "liefeng");
                }else if(strstr(uartbufftaurus, "nisha")!= NULL){
                    quexian_num++;
                    strcpy(classquexian, "nisha");
                    // g_clearnstate = HI_TRUE;
                    claeasd=1;
                    sharedadada.get_time_old=hi_get_us();
                }else if(strstr(uartbufftaurus, "moss")!= NULL){
                    quexian_num++;
                    strcpy(classquexian, "moss");
                    // g_clearnstate = HI_TRUE;
                    claeasd=1;
                    sharedadada.get_time_old=hi_get_us();
                }else if(strstr(uartbufftaurus, "zhangai")!= NULL){
                    quexian_num++;
                    strcpy(classquexian, "zhangai");
                }else if(strstr(uartbufftaurus, "podong")!= NULL){
                    quexian_num++;
                    strcpy(classquexian, "podong");
                }
                
                sprintf(positionnn_class,"%.1lf",s_all+30);
             
        }
        
        printf("[Thread Test] threadTest, count: %d.\r\n", quexian_num);
        printf("uartbufftaurus: %s\n", uartbufftaurus);
        memset(uartbufftaurus, 0, sizeof(uartbufftaurus));
        }
        processmontor();
        osDelay(OS_DELAYONE);
    }
}
void threaddist(int *arg)
{
    // static int count = 0;
    // printf("%s\r\n", (char *)arg);
   
    osThreadId_t tid = osThreadGetId();
    printf("[Thread Test] threadTest osThreadGetId, thread id:%p\r\n", tid);
    while(1){
        if(car_mode==1){
            s_all+=0.275;
            sprintf(ssss,"%.2lf",s_all);

        }else if(car_mode==4){
            s_all-=0.275;
            sprintf(ssss,"%.2lf",s_all);
        }

        if(resettt==1){
            resettt=0;
            s_all=0;
            quexian_num=0;
            sprintf(ssss,"%.2lf",s_all);
            memset(classquexian, 0, sizeof(classquexian));
            memset(positionnn_class, 0, sizeof(positionnn_class));
        }
        hi_sleep(50);
    }
   
        
}
static hi_void *DemoEntry(const char *arg)
{
    (void)arg;
    const char *data = "Hello OpenHarmony !!!\n";
    uint32_t count = 0;
    uint32_t len = 0;
    int flag=0;
    unsigned char uartReadBuff[UART_BUFF_SIZE] = {0};
    Uart1GpioInit();
    // 对UART1参数的一些配置 Some configurations of UART1 parameters
    Uart1Config();
    Hi3861_Gpio_Init();
    hi_udelay(200000);
    Mpu6050_Init();
    WifiStaReadyWait();
    cJsonInit();
    IoTMain();
    /* 云端下发回调 */
    IoTSetMsgCallback(DemoMsgRcvCallBack);
    // calibrateAccelOffset(&offsetX,&offsetY,&offsetZ);
    
    osThreadId_t tid=newThread("test_thread", threadTest, "This is a test thread.");
    osThreadId_t tid1=newThread("distan_thread", threaddist, "This is a distance thread.");
    hi_udelay(5000);
    g_clearnstate=0;
    c42_statre=0;
    g_ligthStatus1=0;
#ifdef TAKE_THE_INITIATIVE_TO_REPORT
    while (1) {
        /* 用户可以在这调用发布函数进行发布，需要用户自己写调用函数 */
        
        Mpu6050_rdd();

        // long long time1 = hi_get_us();
        // printf("time1 = %lld\r\n",time1);
        IotPublishSample(); // 发布例程

        if(g_ligthStatus1==0)
        {
            // if(openai_flag==0){
            //     int ret = IoTUartWrite(HI_UART_IDX_1, "closai", 6);
            // if (ret > 0) {
            //     printf("IoTUartWrite success success\n");
            // } else {

            // }
            // openai_flag=1;
            // }

            len = IoTUartRead(HI_UART_IDX_1, uartReadBuff, UART_BUFF_SIZE);
        if (len > 0) {
            char *nmea_gngga = strstr(uartReadBuff, "$GNGGA");
            if (nmea_gngga == NULL) {
                gps_xinhao=0;
            }else{
                gps_xinhao=1;
            }
            char *token;
            token = strtok(nmea_gngga, ",");
            char *nmea_fields[15]; //$GNGGA所在的行有15个数
            int i = 0;
            while (token != NULL) {
                 nmea_fields[i++] = token;
                 token = strtok(NULL, ",");
                 if (i >= 15) break;
            }
            // 获取第3,4,5,6个字段的值(即GPS模块接收的经纬度坐标)
            char ddmm_output[128];
            if (i >= 6) {  
                   //将第3,4,5,6个字段的值合并在一起，即ddmm_output的值为GPS模块接收的经纬度坐标(ddmm.mmmmm格式),例如3209.22695 N,11841.95567 E
                   //当GPS没有连接信号时，这个数值打印出来是错误的。
                   //nmea_fields[2]表示纬度
                   //nmea_fields[3]来判断是北纬还是南纬，
                   //nmea_fields[4]表示经度，
                   //nmea_fields[5]来判断是东经还是西经
                   sprintf(ddmm_output, "%s %s,%s %s", nmea_fields[2], nmea_fields[3], nmea_fields[4], nmea_fields[5]);
                //    printf("[$GNGGA,WGS-84]Latitude and longitude data (ddmm.mmmmm) is : %s \n", ddmm_output);//ddmm_output的值为GPS模块接收的经纬度坐标(ddmm.mmmmm格式)

                   /******将GPS $GNGGA ddmm.mmmm（度分）转换成常用坐标dd.ddddd******/
                   //将字符数组nmea_fields[2]转换为double类型
                   double num0= 0.0;
                   num0 = atof(nmea_fields[2]);
                   //将字符数组nmea_fields[2]由ddmm.mmmm（度分）转换成常用坐标dd.ddddd （WGS-84国际标准下）
                   double dd0 = dm_to_dd(num0);
                   //将字符数组nmea_fields[4]转换为double类型
                   double num1 = 0.0;
                   num1 = atof(nmea_fields[4]);
                   //将字符数组nmea_fields[4]由ddmm.mmmm（度分）转换成常用坐标dd.ddddd （WGS-84国际标准下）
                   double dd1 = dm_to_dd(num1);
              
                   if(((dd0>10)  && (dd0<90))&&((dd1>10)  && (dd1<180))){
                    sprintf(weidu,"%.5lf",dd0);
                    sprintf(jingdu,"%.5lf",dd1);
                   }
                //    printf("[$GNGGA,WGS-84]Latitude and longitude data (dd.ddddd) is : %0.5lf\n", dd0);//%0.5lf是格式化输出实数（double类型）时的占位符，其中0表示数值不足指定位数时用0来填充，5表示小数点后保留5位有效数字，l表示该数值为double类型，f表示浮点数。因此，%0.5lf用于输出一个占位符宽度为5（浮点数的整数部分位数+小数点后5位）、小数点后保留5位的实数值。
                //    printf("[$GNGGA,WGS-84]Latitude and longitude data (dd.ddddd) is : %0.5lf\n", dd1);
                //    if(gps_xinhao==1)
                //    {
                //     gps_xinhao=0;

                //    }
                   /**************************************************************/
            } else {
                
                //  printf("[$GNGGA]Latitude and longitude data no found\n");
                  }
        }
        count++;
        }
        
        // if (osMutexAcquire(mutex, 100)) 
        // { //互斥锁
        //     // 修改共享数据项
            sharedadada.car_mode0 =car_mode; /* 更新共享数据的值 */
            sharedadada.c42_statre0=c42_statre;
            sharedadada.clearn_mode=g_clearnstate;


        // printf("the g_ligthStatus1 is %d \n",g_ligthStatus1);
        //     // 释放互斥锁
        //     osMutexRelease(mutex);
        //     // osDelay(30);
        //     //  osMutexDelete(mutex);
        // }
        // osDelay(30);
        // osMutexDelete(mutex);
        // pthread_t tid;
        //  pthread_create(&tid,NULL,tfn,NULL);
        TaskMsleep(ONE_SECOND);
#endif
    }
    return NULL;
}

// < This is the demo entry, we create a task here,
// and all the works has been done in the demo_entry
#define CN_IOT_TASK_STACKSIZE  1024*10
#define CN_IOT_TASK_PRIOR 25
#define CN_IOT_TASK_NAME "IOTDEMO"

static void AppDemoIot(void)
{
    osThreadAttr_t attr;
    IoTWatchDogDisable();

    attr.name = "IOTDEMO";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = CN_IOT_TASK_STACKSIZE;
    attr.priority = CN_IOT_TASK_PRIOR;

    if (osThreadNew((osThreadFunc_t)DemoEntry, NULL, &attr) == NULL) {
        printf("[mqtt] Falied to create IOTDEMO!\n");
    }
}

SYS_RUN(AppDemoIot);