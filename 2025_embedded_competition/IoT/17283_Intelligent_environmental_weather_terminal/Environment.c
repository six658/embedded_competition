#include "Environment.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "hi_i2c.h"
#include "hi_errno.h"
//环境监测板宏定义
#define AHT20_I2C_IDX HI_I2C_IDX_0
#define AHT20_STARTUP_TIME     (20*1000)//上电启动时间
#define AHT20_CALIBRATION_TIME (40*1000)//初始化校准时间
#define AHT20_MEASURE_TIME     (75*1000)//测量时间
#define AHT20_DEVICE_ADDR   0x38
#define AHT20_READ_ADDR     ((0x38<<1)|0x1)
#define AHT20_WRITE_ADDR    ((0x38<<1)|0x0)
#define AHT20_CMD_CALIBRATION       0xBE//初始化（校准）命令
#define AHT20_CMD_CALIBRATION_ARG0  0x08
#define AHT20_CMD_CALIBRATION_ARG1  0x00
#define AHT20_CMD_TRIGGER       0xAC//触发测量命令
#define AHT20_CMD_TRIGGER_ARG0  0x33
#define AHT20_CMD_TRIGGER_ARG1  0x00
#define AHT20_CMD_RESET      0xBA//软复位命令
#define AHT20_CMD_STATUS     0x71//获取状态命令
#define AHT20_STATUS_MODE_SHIFT 5       //模式状态位在状态寄存器中的偏移量为5
#define AHT20_STATUS_MODE_MASK  (0x3<<AHT20_STATUS_MODE_SHIFT)//掩码值为1100000b
#define AHT20_STATUS_BUSY_SHIFT 7       //bit[7]忙状态移位
#define AHT20_STATUS_BUSY_MASK  (0x1<<AHT20_STATUS_BUSY_SHIFT)
#define AHT20_STATUS_CALI_SHIFT 3       //bit[3]查询状态移位
#define AHT20_STATUS_CALI_MASK  (0x1<<AHT20_STATUS_CALI_SHIFT)
#define AHT20_STATUS_RESPONSE_MAX 6
#define AHT20_RESOLUTION        (1<<20) //2^20
#define AHT20_MAX_RETRY 10
#define SHIFT_4BIT 4
#define SHIFT_8BIT 8
#define IDX_0 0
#define IDX_1 1
#define IDX_2 2
#define IDX_3 3
#define IDX_4 4
#define IDX_5 5
#define WIFI_IOT_PWM_PORT_PWM0 0
#define BEEP_PWM_DUTY 50
#define BEEP_PWM_FREQ 4000
#define BEEP_DELAY_TIME 100000
//从AHT20的状态字中提取工作模式位
uint8_t aht20_status_mode(uint8_t status){
    return (((status)&AHT20_STATUS_MODE_MASK)>>AHT20_STATUS_MODE_SHIFT);//status&1100000并将结果右移5位
}
//从AHT20的状态字中提取忙碌标志位,是否可接受新命令
uint8_t aht20_status_busy(uint8_t status){
    return (((status)&AHT20_STATUS_BUSY_MASK)>>AHT20_STATUS_BUSY_SHIFT);
}
//从AHT20的状态字中提取校准使能标志位,初始化时检查状态
uint8_t aht20_status_cali(uint8_t status){
    return (((status)&AHT20_STATUS_CALI_MASK)>>AHT20_STATUS_CALI_SHIFT);
}
//通过I2C接口从AHT20传感器读取数据的底层驱动函数(缓冲区,读取字节数)
static uint32_t AHT20_Read(uint8_t* buffer,uint32_t buffLen){
    hi_i2c_data data={0};//i2c数据传输结构,包括缓冲区和字节数
    data.receive_buf=buffer;
    data.receive_len=buffLen;
    uint32_t retval=hi_i2c_read(AHT20_I2C_IDX,AHT20_READ_ADDR,&data);//(i2c控制器编号,读地址,指向i2c传输结构的指针)
    if (retval!=HI_ERR_SUCCESS){
        printf("I2cRead() failed,%0X!\n",retval);
        return retval;//返回错误码
    }
    return HI_ERR_SUCCESS;//返回成功
}
//通过i2c接口向AHT20传感器发送指定长度的命令或数据
static uint32_t AHT20_Write(uint8_t* buffer,uint32_t buffLen){
    hi_i2c_data data={0};
    data.send_buf=buffer;
    data.send_len=buffLen;
    uint32_t retval=hi_i2c_write(AHT20_I2C_IDX,AHT20_WRITE_ADDR,&data);
    if (retval!=HI_ERR_SUCCESS){
        printf("I2cWrite(%02X) failed,%0X!\n",buffer[0],retval);
        return retval;
    }
    return HI_ERR_SUCCESS;
}
//发送获取状态命令
static uint32_t AHT20_StatusCommand(void){
    uint8_t statusCmd[]={AHT20_CMD_STATUS};//单字节数组,内容为状态查询命令
    return AHT20_Write(statusCmd,sizeof(statusCmd));//调用写函数
}
//发送软复位命令
static uint32_t AHT20_ResetCommand(void){
    uint8_t resetCmd[]={AHT20_CMD_RESET};//单字节数组,内容为软复位命令
    return AHT20_Write(resetCmd,sizeof(resetCmd));//调用写函数
}
//发送初始化校准命令
static uint32_t AHT20_CalibrateCommand(void){
    uint8_t clibrateCmd[]={AHT20_CMD_CALIBRATION,AHT20_CMD_CALIBRATION_ARG0,AHT20_CMD_CALIBRATION_ARG1};//内容为3字节校准命令
    return AHT20_Write(clibrateCmd,sizeof(clibrateCmd));//调用写函数
}
// 读取温湿度值之前， 首先要看状态字的校准使能位Bit[3]是否为 1(通过发送0x71可以获取一个字节的状态字)，
// 如果不为1，要发送0xBE命令(初始化)，此命令参数有两个字节， 第一个字节为0x08，第二个字节为0x00。
uint32_t AHT20_Calibrate(void){
    uint32_t retval=0;
    uint8_t buffer[AHT20_STATUS_RESPONSE_MAX];
    memset_s(&buffer,sizeof(buffer),0x0,sizeof(buffer));
    retval=AHT20_StatusCommand();//状态查询指令
    if (retval!=HI_ERR_SUCCESS){
        return retval;
    }
    retval=AHT20_Read(buffer,sizeof(buffer));//读状态寄存器到buffer
    if (retval!=HI_ERR_SUCCESS){
        return retval;
    }
    //传感器忙或未校准
    if (aht20_status_busy(buffer[0])||!aht20_status_cali(buffer[0])){
        retval=AHT20_ResetCommand();//软复位
        if (retval!=HI_ERR_SUCCESS){
            return retval;
        }
        usleep(AHT20_STARTUP_TIME);
        retval=AHT20_CalibrateCommand();//初始化校准
        usleep(AHT20_CALIBRATION_TIME);
        return retval;
    }
    return HI_ERR_SUCCESS;
}
uint32_t AHT20_StartMeasure(void){
    uint8_t triggerCmd[]={AHT20_CMD_TRIGGER,AHT20_CMD_TRIGGER_ARG0,AHT20_CMD_TRIGGER_ARG1};//内容为3字节测量触发命令
    return AHT20_Write(triggerCmd,sizeof(triggerCmd));//调用写函数
}
// 接收测量结果，拼接转换为标准值
uint32_t AHT20_GetMeasureResult(float* temp,float* humi){
    uint32_t retval=0,i=0;
    //输入空指针报错
    if(temp==NULL||humi==NULL){
        return HI_ERR_FAILURE;
    }
    uint8_t buffer[AHT20_STATUS_RESPONSE_MAX];
    memset_s(&buffer,sizeof(buffer),0x0,sizeof(buffer));
    retval=AHT20_Read(buffer,sizeof(buffer));//从传感器读取6字节数据
    if(retval!=HI_ERR_SUCCESS){
        return retval;
    }
    //忙碌等待,最多重试10次
    for(i=0;aht20_status_busy(buffer[IDX_0])&&i<AHT20_MAX_RETRY;i++){
        printf("AHT20 device busy,retry%d/%d!\r\n",i,AHT20_MAX_RETRY);
        usleep(AHT20_MEASURE_TIME);
        retval=AHT20_Read(buffer,sizeof(buffer));
        if(retval!=HI_ERR_SUCCESS){
            return retval;
        }
    }
    //忙碌返回
    if(i>=AHT20_MAX_RETRY){
        printf("AHT20 device always busy!\r\n");
        return HI_ERR_SUCCESS;
    }
    //数据拼接
    uint32_t humiRaw=buffer[IDX_1];
    humiRaw=(humiRaw<<SHIFT_8BIT)|buffer[IDX_2];
    humiRaw=(humiRaw<<SHIFT_4BIT)|((buffer[IDX_3]&0xF0)>>SHIFT_4BIT);
    *humi=humiRaw/(float)AHT20_RESOLUTION*100;
    uint32_t tempRaw=buffer[IDX_3]&0x0F;
    tempRaw=(tempRaw<<SHIFT_8BIT)|buffer[IDX_4];
    tempRaw=(tempRaw<<SHIFT_8BIT)|buffer[IDX_5];
    *temp=tempRaw/(float)AHT20_RESOLUTION*200-50;
    printf("humi=%05X,%f,temp=%05X,%f\r\n",humiRaw,*humi,tempRaw,*temp);
    return HI_ERR_SUCCESS;
}