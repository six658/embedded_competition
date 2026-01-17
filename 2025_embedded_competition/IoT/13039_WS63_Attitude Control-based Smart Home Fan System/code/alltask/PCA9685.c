#include "PCA9685.h"

double floor(double x) {
    int integerPart = (int)x;
    return (double)integerPart;
}

void PCA9685_Write(uint8_t addr,uint8_t data)
{   uint16_t devadr = PCA9685_WRITE_ADDR;
    
    i2c_data_t data_send = {0};
    uint8_t buffer[] = {addr, data};
    uint8_t rx_buff[8] = {0};
    data_send.send_buf = buffer;
    data_send.send_len = sizeof(buffer);
    data_send.receive_buf = rx_buff;
    data_send.receive_len = 8;

    uint32_t retval = uapi_i2c_master_write(I2C_BUS_1, devadr, &data_send); //发送I2C数据
    if (retval != 0) {
        osal_printk("I2c_Write_failed\n");
    }
    else osal_printk("write_ok\n");
}





void PCA9685_setPWM(uint8_t num,uint32_t on,uint32_t off)  //调用示例  PCA9685_setPWM(0,0,2048);
{
    i2c_data_t data = {0};

    uint8_t buffer[5];
    buffer[0] = LED0_ON_L+4*num;
    buffer[1] = on&0xFF;
    buffer[2] = on>>8;  
    buffer[3] = off&0xFF;
    buffer[4] = off>>8;

    data.send_buf = buffer;
    data.send_len = sizeof(buffer);

    uapi_i2c_master_write(I2C_BUS_1, PCA9685_WRITE_ADDR, &data);
    osal_printk("set_pwm_okkk\n");
    //0-4096对应的占空比为0-100，在控制舵机的时候，控制信号是0.5ms-2.5ms，周期20ms
}

extern errcode_t uapi_tcxo_delay_ms(uint32_t m_delay);



void InitPCA9685(void)
{
//-------------PCA9555之后不用写-------------------------
    // IoTI2cInit(0, IOT_I2C_IDX_BAUDRATE); /* baudrate: 400000 */
    // IoTI2cSetBaudrate(0, IOT_I2C_IDX_BAUDRATE);
    // IoSetFunc(IOT_IO_NAME_GPIO_10, IOT_IO_FUNC_GPIO_10_I2C0_SDA);
    // IoSetFunc(IOT_IO_NAME_GPIO_9, IOT_IO_FUNC_GPIO_9_I2C0_SCL);
//-------------PCA9555之后不用写-------------------------
    //uapi_tcxo_delay_ms(10);
    PCA9685_Write(PCA_Model,0x00);
   // uapi_tcxo_delay_ms(10);
    //i2c_data_t dataa = {0};
    //uint8_t buffer[] = {addr, data};
    //uint8_t rx_buff[8] = { 0 };
    //dataa.send_buf = buffer;
    //dataa.send_len = sizeof(buffer);
    //dataa.receive_buf = rx_buff;
    //dataa.receive_len = 8;
    uint8_t prescale,oldmode,newmode;
	double prescaleval;
	double freq = 50.0f;
	
	prescaleval = 25000000;
	prescaleval /= 4096;
	prescaleval /= freq;
	prescaleval -= 1;
	prescale = (uint8_t)(floor(prescaleval+0.5f));
	// oldmode = PCA9685_Read(PCA_Model);
    //oldmode = uapi_i2c_master_read(I2C_BUS_1,0x41,&dataa);
    //osal_printk("%0x\n",oldmode);
    //oldmode = dataa.receive_buf[1];
    oldmode = 0x00;
	
    newmode = (oldmode&0x7F) | 0x10; // sleep

	PCA9685_Write(PCA_Model,newmode);
	PCA9685_Write(PCA_Pre,prescale);
	PCA9685_Write(PCA_Model,oldmode);
	uapi_tcxo_delay_ms(5);
	PCA9685_Write(PCA_Model,oldmode | 0xa1);

    PCA9685_setPWM(0,0,315);//  (500~1000)/10000=X/4096  X为这里给的占空比,中点约为315    265--365
}


void LDD32_Write_alone(uint8_t addr)//只写入寄存器地址
{
     uint16_t devadr = LDD32_IIC_ADDR;
    
    i2c_data_t data_send = {0};
    uint8_t buffer[] = {addr};
    uint8_t rx_buff[8] = {0};
    data_send.send_buf = buffer;
    data_send.send_len = sizeof(buffer);
    data_send.receive_buf = rx_buff;
    data_send.receive_len = 8;

    uint32_t retval = uapi_i2c_master_write(I2C_BUS_1, devadr, &data_send); //发送I2C数据
    if (retval != 0) {
        osal_printk("I2c_Write_failed\n");
    }
    else osal_printk("write_ok\n");
}


void LDD32_Write(uint8_t addr,uint8_t data)//写寄存器地址和需要写入的数据
{
     uint16_t devadr = LDD32_IIC_ADDR;
    
    i2c_data_t data_send = {0};
    uint8_t buffer[] = {addr, data};
    uint8_t rx_buff[8] = {0};
    data_send.send_buf = buffer;
    data_send.send_len = sizeof(buffer);
    data_send.receive_buf = rx_buff;
    data_send.receive_len = 8;

    uint32_t retval = uapi_i2c_master_write(I2C_BUS_1, devadr, &data_send); //发送I2C数据
    if (retval != 0) {
        osal_printk("I2c_Write_failed\n");
    }
    else osal_printk("write_ok\n");
}

uint8_t LDD32_Read(uint8_t addr)  //先写要读的寄存器地址，然后返回读取数据
{
    uint16_t devadr = LDD32_IIC_ADDR;
    
    i2c_data_t data_send = {0};
    uint8_t buffer[] = {addr};
    uint8_t rx_buff;
    data_send.send_buf = buffer;
    data_send.send_len = sizeof(buffer);
    data_send.receive_buf = &rx_buff;
    data_send.receive_len = 1;

    uapi_i2c_master_writeread(I2C_BUS_1, devadr, &data_send); //发送I2C数据
    //if (retval != 0) {
       // osal_printk("I2c_Write_failed\n");
    //}
    //else osal_printk("write_ok\n");
    return rx_buff;
}

void AsrAddWords(unsigned char idNum,const char * wordss)
{
     int i = 0;
     unsigned char date_length = strlen(wordss)+2;
	 unsigned char str_length = strlen(wordss);
  	 LDD32_Write_alone(ASR_ADD_WORD_ADDR);	   //发送寄存器地址
	 LDD32_Write_alone(date_length);			  //发送数据长度
	 LDD32_Write_alone(idNum);
	 for(i = 0;i<str_length;i++)
	 {
	 	LDD32_Write_alone(wordss[i]);			   
	 }
	  LDD32_Write_alone(0);
}

void BusyWait(void)
{
  unsigned char busy_flag = 0xff;
  while(busy_flag != 0)
  { 
        busy_flag = LDD32_Read(ASR_BUSY);
        uapi_tcxo_delay_ms(500);
    } 
  
}

void RGB_Set(unsigned char R,unsigned char G,unsigned char B)
{
  	 
	 LDD32_Write_alone(ASR_RGB_ADDR);
   	 LDD32_Write_alone(R);
	 LDD32_Write_alone(G);
	 LDD32_Write_alone(B);
}
void InitLDD32(void)
{
    unsigned char cleck = 0xff;
    #if 1
    LDD32_Write(ASR_CLEAR_ADDR,0x40);//清除掉电保存区,录入前需要清除掉电保存区
	BusyWait();
	LDD32_Write(ASR_MODE_ADDR,1);//设置模式为口令模式
	BusyWait();
	AsrAddWords(0,"xiao lan xiao lan");
	BusyWait(); 	
	AsrAddWords(1,"jia su");
	BusyWait();  
  	AsrAddWords(2,"huan su");
	BusyWait();
  	AsrAddWords(3,"lan se");
	BusyWait();
  	AsrAddWords(4,"guan deng");
	BusyWait();
  	AsrAddWords(5,"zuo zhuan");
	BusyWait();
  	AsrAddWords(6,"you zhuan");
	BusyWait();
	AsrAddWords(7,"tai tou");
	BusyWait();
  	AsrAddWords(8,"di tou");
	BusyWait();
	AsrAddWords(9,"kai deng");
	BusyWait();
   
  
     while(cleck != 10)
    {
      cleck = LDD32_Read(ASR_NUM_CLECK);
      uapi_tcxo_delay_ms(500);
    }
    #endif    
    LDD32_Write(ASR_REC_GAIN,0x55);//设置灵敏度
	RGB_Set(255,255,255);
	LDD32_Write(ASR_BUZZER,0x01);//开启蜂鸣器
	uapi_tcxo_delay_ms(500);
	LDD32_Write(ASR_BUZZER,0x00);//开启蜂鸣器
	RGB_Set(0,0,0);

     osal_printk("LDDD32init_success\n");

}