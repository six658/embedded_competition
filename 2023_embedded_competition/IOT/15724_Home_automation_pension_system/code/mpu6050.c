#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "iic_oled.h"
#include "mpu6050.h"
#include "kalman.h"

float f_ax,f_ay,f_az;
float f_gx,f_gy,f_gz;

void I2C_MPU6050_WriteData( uint8_t Reg, uint8_t Value)
{
  
    WifiIotI2cData mpu6050_i2c_data = { 0 };
    uint8_t send_data[2] = { Reg,Value };
    mpu6050_i2c_data.sendBuf = send_data;
    mpu6050_i2c_data.sendLen = 2;
    I2cWrite(WIFI_IOT_I2C_IDX_0,(MPU6050_SLAVE_ADDRESS<<1)|0x00,&mpu6050_i2c_data); 

}
uint8_t I2C_MPU6050_ReadBuffer(uint8_t Reg, uint8_t *pBuffer, uint16_t Length)
{
  
    uint32_t status = 0;
    WifiIotI2cData mpu6050_i2c_data = {0};
    uint8_t  buffer[1] = {Reg};
    mpu6050_i2c_data.sendBuf = buffer;
    mpu6050_i2c_data.sendLen = 1;
    mpu6050_i2c_data.receiveBuf = pBuffer;
    mpu6050_i2c_data.receiveLen = Length;
    status = I2cWriteread(WIFI_IOT_I2C_IDX_0, (MPU6050_SLAVE_ADDRESS<<1)|0x00, &mpu6050_i2c_data);
    if (status != 0)
    {
        printf("===== Error: I2C write status = 0x%x! =====\r\n", status);
        return status;
    }
    return 0;  
}

void MPU6050_WriteReg(uint8_t reg_add,uint8_t reg_dat)
{
  I2C_MPU6050_WriteData(reg_add,reg_dat);
}
void MPU6050_ReadData(uint8_t reg_add,unsigned char *Read,uint8_t num)
{
  I2C_MPU6050_ReadBuffer(reg_add,Read,num);
}


void MPU6050ReadAcc(short *accData)
{
    uint8_t buf[6];
    uint32_t ret=0;
    ret = I2C_MPU6050_ReadBuffer(MPU6050_ACC_OUT, buf, 6);
    if(ret==0)
    {
        accData[0] = (buf[0] << 8) | buf[1];
        accData[1] = (buf[2] << 8) | buf[3];
        accData[2] = (buf[4] << 8) | buf[5];

        f_ax = (float)accData[0] / 32768 * 16;
        f_ay = (float)accData[1] / 32768 * 16;
        f_az = (float)accData[2] / 32768 * 16;

        f_ax = KalmanFilter_for_hcs1(f_ax, 0.018, 0.1);
        f_ay = KalmanFilter_for_hcs2(f_ay, 0.018, 0.1);
        f_az = KalmanFilter_for_hcs3(f_az, 0.018, 0.1);
         printf("ax=%.3f,  ay=%.3f,  az=%.3f\r\n",f_ax,f_ay,f_az);
    }
}
void MPU6050ReadGcc(short *gccData)
{
    uint8_t buf[6];
    uint32_t ret=0;
    ret = I2C_MPU6050_ReadBuffer(MPU6050_GYRO_OUT, buf, 6);
    if(ret==0)
    {
        gccData[0] = (buf[0] << 8) | buf[1];
        gccData[1] = (buf[2] << 8) | buf[3];
        gccData[2] = (buf[4] << 8) | buf[5];

        f_gx = (float)gccData[0] / 32768 * 2000;
        f_gy = (float)gccData[1] / 32768 * 2000;
        f_gz = (float)gccData[2] / 32768 * 2000;
        // printf("ax=%.3f \r\n",f_ax);
    }
}

void MPU6050_ReturnTemp(short*Temperature)
{
	short temp3;
	uint8_t buf[2];
	
	MPU6050_ReadData(MPU6050_RA_TEMP_OUT_H,buf,2);     //读取温度值
	temp3= (buf[0] << 8) | buf[1];
	*Temperature=(((double) (temp3 + 13200)) / 280)-13;
}
void Motion_Interrupt(void)             //运动中断
{
    MPU6050_WriteReg(MPU6050_RA_MOT_THR,0x03);            //运动阈值
    MPU6050_WriteReg(MPU6050_RA_MOT_DUR,0x14);            //检测时间20ms 单位1ms 寄存器0X20
}
uint8_t MPU6050_Init(void)
{
   int i=0,j=0;
	unsigned char Re = 0;
  //在初始化之前要延时一段时间，若没有延时，则断电后再上电数据可能会出错
  for(i=0;i<5000;i++)
  {
    for(j=0;j<5000;j++)
    {
      ;
    }
  }
	// MPU6050_WriteReg(MPU6050_RA_PWR_MGMT_1,0X80);       //复位MPU6050
	// usleep(20000);
	// MPU6050_WriteReg(MPU6050_RA_PWR_MGMT_1,0X00);       //唤醒MPU6050
	// MPU6050_WriteReg(MPU6050_RA_INT_ENABLE,0X00);       //关闭所有中断
	// MPU6050_WriteReg(MPU6050_RA_USER_CTRL,0X00);        //I2C主模式关闭
	// MPU6050_WriteReg(MPU6050_RA_FIFO_EN,0X00);          //关闭FIFO
	// MPU6050_WriteReg(MPU6050_RA_INT_PIN_CFG,0X80);      //中断的逻辑电平模式,设置为0，中断信号为高电；设置为1，中断信号为低电平时。
    // MPU6050_WriteReg(MPU6050_RA_MOT_THR,0x03);            //运动阈值
    // MPU6050_WriteReg(MPU6050_RA_MOT_DUR,0x14);            //检测时间20ms 单位1ms 寄存器0X20
	// MPU6050_WriteReg(MPU6050_RA_CONFIG,0x04);           //配置外部引脚采样和DLPF数字低通滤波器
	// MPU6050_WriteReg(MPU6050_RA_ACCEL_CONFIG,0x1C);     //加速度传感器量程和高通滤波器配置
	// MPU6050_WriteReg(MPU6050_RA_INT_PIN_CFG,0X1C);      //INT引脚低电平平时
	// MPU6050_WriteReg(MPU6050_RA_INT_ENABLE,0x40);       //中断使能寄存器



	MPU6050_WriteReg(0X6B, 0x80);					//	复位,0x6b
	usleep(20000);
	MPU6050_WriteReg(0x6B, 0x00);					//	唤醒,0x6b
	
	MPU6050_WriteReg(0x1B, 3 << 3);

    MPU6050_WriteReg(0x1C, 3 << 3);
	MPU6050_WriteReg(0x19, 19);
    MPU6050_WriteReg(0x1A, 4); //data=4

	MPU6050_WriteReg(0x38, 0x00);						//	关闭所有中断
	MPU6050_WriteReg(0x6A, 0x00);					//	关闭I2C主模式
	MPU6050_WriteReg(0x23, 0x00);						//	关闭FIFO
	MPU6050_WriteReg(0x37, 0x80);					//	INT引脚低电平有效
	
	MPU6050_ReadData(MPU6050_RA_WHO_AM_I,&Re,1);    //读器件地址
	if(Re != 0x68) {return 1;}

	MPU6050_WriteReg(0x6B, 0x01);					//	设置CLKSEL,PLL X轴为参考
	MPU6050_WriteReg(0x6C, 0x00);					//	使能加速度与陀螺仪
	MPU6050_WriteReg(0x19, 19);
    MPU6050_WriteReg(0x1A, 4); //data=4

	return 0;
}
uint8_t MPU6050ReadID(void)
{
	unsigned char Re = 0;
	MPU6050_ReadData(MPU6050_RA_WHO_AM_I,&Re,1);    //读器件地址
	if(Re != 0x68)
	{
		// printf("MPU6050 dectected error!,errorcode = %c \r\n",Re);
		return 1;
	}
    return 0;
}
uint8_t E53_SC2_Read_Data(void)
{
	short  Accel[3];
	short  Gccel[3];
    // flag=MPU6050ReadID();
	// if ( flag==0)
	// {	
	//    return 1;
    // }
  MPU6050ReadAcc(Accel);			
  MPU6050ReadGcc(Gccel);			
  
  usleep(50000);
  return 0;
}