#include "ds3231.h"
/* 注：
*在读取/写入时，需要先写入状态寄存器，否则读取的值为乱码（写入何值都可以，但是注意中断标志对应位写0会被清零，而写1会保持原值，所以推荐写0xF7）
*DS3231从寄存器中读取的数据都没法直接使用，数据处理方式见数据手册。
*/
/****************************************
*函数功能：读取DS3231指定地址单元的数据
*参数：		
			Address ----------待读取地址
*返回值：	
			地址单元中的内容
****************************************/
// unsigned char DS3231_ReadOneByteFromE2PROM(unsigned char Address)
// {
// 	unsigned char Data;
	
// 	IIC_write_single_byte(DS3231_Device_Addr, Status_Register, 0xF7);
	
// 	Data = IIC_recv_single_byte(DS3231_Device_Addr, Address);
	
// 	return Data;
// }
/****************************************
*函数功能：写入DS3231指定地址单元的数据
*参数：		
			Address ----------待写入地址
			Data	----------待写入数据
*返回值：	
			无
****************************************/
// void DS3231_WriteOneByteToE2PROM(unsigned char Address, unsigned char Data)
// {
// 	IIC_write_single_byte(DS3231_Device_Addr, Status_Register, 0xF7);
	
// 	IIC_write_single_byte(DS3231_Device_Addr, Address, Data);
// }
/****************************************
*函数功能：BCD转十进制
*参数：		
			Data----------待转换的BCD码
*返回值：	
			由BCD转换的十进制数据
****************************************/
unsigned char BCDtoDecimal(unsigned char Data)
{
	unsigned char Decimal;
	
	Decimal = Data / 16 * 10 + Data % 16;
	
	return Decimal;
}
/****************************************
*函数功能：十进制转BCD
*参数：		
			Data----------待转换的BCD码
*返回值：	
			由十进制转换的BCD数据
****************************************/
unsigned char DecimaltoBCD(unsigned char Data)
{
	unsigned char BCD;
	
	BCD = ((Data / 10) << 4) + Data % 10;//注意移位运算符的优先级低于+
	
	return BCD;
}
/****************************************
*函数功能：再设置时间前可以使用该函数检查格式是否正确，若不对则自动修正
*参数：		
			Time----------存有时间信息的数组，格式：秒、分、时、周、天、月、年
*返回值：	
			无
****************************************/
//闰年判断只考虑21世纪
void Check_Time(unsigned char *Time)
{
	if(Time[6] >= 100){Time[6]=99;}//年
	if(Time[5] >= 13 ){Time[5]=12;}//月
	//先判断月份：1、3、5、7、8、10、12月有31天；4、6、9、11有30天。
	//月份为2月的时候还要再判断是否为闰年：闰月29天；平月28天。
	if((Time[5]==1)||(Time[5]==3)||(Time[5]==5)||(Time[5]==7)||(Time[5]==8)||(Time[5]==10)||(Time[5]==12))
	{
		Time[4]=31;
	}else if((Time[5]==4)||(Time[5]==6)||(Time[5]==9)||(Time[5]==11)){
		Time[4]=30;
	}else{
		if((Time[6] % 4) ==0){
			Time[4]=29;//闰月天数
		}else{
			Time[4]=28;//平月天数
		}
	}
	if(Time[3] >= 7) {Time[3]=6; }//周
	if(Time[2] >= 24){Time[2]=24;}//时
	if(Time[1] >= 60){Time[1]=59;}//分
	if(Time[0] >= 60){Time[0]=59;}//秒
}
/****************************************
*函数功能：写入时间寄存器（数据格式会自动转换）
*参数：		
			SetTime----------存有时间信息的数组，格式：秒、分、时、周、天、月、年
*返回值：	
			无
****************************************/
void DS3231_SetTime(unsigned char *SetTime)
{
	unsigned char Temporary_Variable[8];
	unsigned char i;
	uint32_t retval;
	uint8_t buffer1[2];
	//先将十进制数据转化为BCD格式
	for(i = 0;i < 7;i++){
		Temporary_Variable[i + 1] = DecimaltoBCD(SetTime[i]);
	}

	buffer1[0] = Status_Register;
	buffer1[1] = 0xF7;

	Temporary_Variable[0] = DS3231_Second;

	hi_i2c_data data = {0};
	// data.send_buf = buffer1;
	// data.send_len = 2;
	// retval = hi_i2c_write(AHT20_I2C_IDX, DS3231_Device_Addr, &data);
    // if (retval != HI_ERR_SUCCESS) {
    //     printf("1--DS3231_SetTime(%02X) failed, %0X!\n", buffer1[0], retval);
    //     // return retval
    // }

	data.send_buf = Temporary_Variable;
	data.send_len = 8;
	retval = hi_i2c_write(AHT20_I2C_IDX, DS3231_Device_Addr, &data);
    if (retval != HI_ERR_SUCCESS) {
        printf("2--DS3231_SetTime(%02X) failed, %0X!\n", buffer1[0], retval);
        // return retval;
    }	

	// //写入状态寄存器
	// IIC_write_single_byte(DS3231_Device_Addr, Status_Register, 0xF7);
	
	// //写入时间
	// IIC_write_bytes(DS3231_Device_Addr, DS3231_Second, Temporary_Variable, 7);

}
/****************************************
*函数功能：读取时间寄存器的值
*参数：		
			Time----------存有时间信息的数组，格式：秒、分、时、周、天、月、年
*返回值：	
			无
****************************************/
void DS3231_ReadTime(unsigned char *ReadTime)
{
	unsigned char Temporary_Variable[7];
	unsigned char i;
	uint8_t buffer1[2];
	uint8_t sendbuf[1];
	hi_i2c_data data = {0};
	uint32_t retval;
	//写入状态寄存器
	// IIC_write_single_byte(DS3231_Device_Addr, Status_Register, 0xF7);
	
	// buffer1[0] = Status_Register;
	// buffer1[1] = 0xF7;
	// data.send_buf = buffer1;
	// data.send_len = 2;
	// retval = hi_i2c_write(AHT20_I2C_IDX, DS3231_Device_Addr, &data);
    // if (retval != HI_ERR_SUCCESS) {
    //     printf("1--DS3231_ReadTime(%02X) failed, %0X!\n", buffer1[0], retval);
    //     // return retval;
    // }

	sendbuf[0] = DS3231_Second;
	data.send_buf = sendbuf;
	data.send_len = 1;
	data.receive_buf = Temporary_Variable;
	data.receive_len = 7;
	retval = hi_i2c_writeread(AHT20_I2C_IDX, DS3231_Device_Addr, &data);
    if (retval != HI_ERR_SUCCESS) {
        printf("1--DS3231_ReadTime(%02X) failed, %0X!\n", buffer1[0], retval);
        // return retval;
    }	

	//读取时间
	// IIC_recv_bytes(DS3231_Device_Addr, DS3231_Second, Temporary_Variable, 7);
	
	//将读取到的BCD数据转化为十进制
	for(i = 0;i < 7;i++){
		ReadTime[i] = BCDtoDecimal(Temporary_Variable[i]);
	}
}
/****************************************
*函数功能：直接读取时间寄存器的值(BCD格式)
*参数：		
			Alarm----------存有时间信息的数组，格式：秒、分、时、周/天
			WhichAlarm-----选择想要设置的闹钟
				WhichAlarm = 1:设置闹钟1
				WhichAlarm = 2:设置闹钟2
			Mode-----------选择工作模式
				Mode = 0:Alarm once per second			(Alarm1)
				Mode = 1:Alarm when seconds match		(Alarm1)
				Mode = 2:Alarm when minutes and seconds match				(Alarm1/Alarm2)
				Mode = 3:Alarm when hours, minutes, and seconds match		(Alarm1/Alarm2)
				Mode = 4:Alarm when date, hours, minutes, and seconds match	(Alarm1/Alarm2)
				Mode = 5:Alarm when day, hours, minutes, and seconds match	(Alarm1/Alarm2)
*返回值：	
			无
****************************************/


char DS3231_ReadTemperature()
{
	char Temperature[2];
	
	//写入状态寄存器
	// IIC_write_single_byte(DS3231_Device_Addr, Status_Register, 0xF7);
	hi_i2c_data data = {0};
	uint32_t retval;

	uint8_t sd[2] = {Status_Register, 0xF7};
	uint8_t ed[1] = {Temperature_Upper};

	data.send_buf = sd;
	data.send_len = 2;
	retval = hi_i2c_write(AHT20_I2C_IDX, DS3231_Device_Addr, &data);
    if (retval != HI_ERR_SUCCESS) {
        printf("1--DS3231_ReadTemperature failed, %0X!\n", retval);
    }		
	
	//读取控制寄存器和状态寄存器
	// IIC_recv_bytes(DS3231_Device_Addr, Temperature_Upper, Temperature, 2);
	data.send_buf = ed;
	data.send_len = 1;
	data.receive_buf = Temperature;
	data.receive_len = 2;
	retval = hi_i2c_writeread(AHT20_I2C_IDX, DS3231_Device_Addr, &data);
    if (retval != HI_ERR_SUCCESS) {
        printf("1--DS3231_ReadTemperature failed, %0X!\n", retval);
    }	

	//数据处理
	if(Temperature[0] & 0x80){
		Temperature[0] = ~(Temperature[0] - 1);
		Temperature[0] |= 0x80;
		if(Temperature[1] >= 2){
			Temperature[0] ++;
		}
	}else{
		Temperature[1] >>= 6;
		if(Temperature[1] >= 2){
			Temperature[0] ++;
		}
	}
	
	return Temperature[0];
}

void I2C_ReadBytes(uint8_t d, uint8_t send_data, uint8_t* recvdata, uint8_t revlen){
	hi_i2c_data data = {0};
	uint32_t retval;
	uint8_t ed[1] = {send_data};
	data.send_buf = ed;
	data.send_len = 1;
	data.receive_buf = recvdata;
	data.receive_len = revlen;
	retval = hi_i2c_writeread(AHT20_I2C_IDX, DS3231_Device_Addr, &data);
    if (retval != HI_ERR_SUCCESS) {
        printf("1--I2C_ReadBytes failed, %0X!\n", retval);
    }	
}

void I2C_WriteByte(uint8_t d, uint8_t reg1, uint8_t send_data){
	hi_i2c_data data = {0};
	uint32_t retval;
	uint8_t sd[2] = {reg1, send_data};
	data.send_buf = sd;
	data.send_len = 1;
	retval = hi_i2c_write(AHT20_I2C_IDX, DS3231_Device_Addr, &data);
    if (retval != HI_ERR_SUCCESS) {
        printf("1--I2C_WriteByte failed, %0X!\n", retval);
    }		
}

void I2C_WriteBytes(uint8_t d, uint8_t reg1, uint8_t* send_data, uint8_t slen){
	hi_i2c_data data = {0};
	uint32_t retval;
	uint8_t sd[1] = {reg1};
	data.send_buf = sd;
	data.send_len = 1;
	retval = hi_i2c_write(AHT20_I2C_IDX, DS3231_Device_Addr, &data);
    if (retval != HI_ERR_SUCCESS) {
        printf("1--I2C_WriteByte failed, %0X!\n", retval);
    }		
	
	data.send_buf = send_data;
	data.send_len = slen;
	retval = hi_i2c_write(AHT20_I2C_IDX, DS3231_Device_Addr, &data);
    if (retval != HI_ERR_SUCCESS) {
        printf("2--I2C_WriteByte failed, %0X!\n", retval);
    }		
}


void DS3231_AutoCalibration(void)
{
    uint8_t status, msb, lsb;

    // Get the current status of the control register
    I2C_ReadBytes(DS3231_ADDRESS, 0x0F, &status, 1);

    // If the OSF bit is set, clear it
    if(status & 0x80)
    {
        I2C_WriteByte(DS3231_ADDRESS, 0x0F, status & 0x7F);
    }

    // Get the temperature coefficient values from the EEPROM
    I2C_ReadBytes(DS3231_ADDRESS, 0x11, &msb, 1);
    I2C_ReadBytes(DS3231_ADDRESS, 0x12, &lsb, 1);

    // Convert the temperature coefficients to a signed 10-bit value
    int16_t temp_coeff = (int16_t)((msb << 8) | lsb);

    // Get the current temperature of the DS3231
    int16_t temp = DS3231_ReadTemperature();

    // Calculate the new frequency offset correction value
    int16_t correction = (int16_t)(temp_coeff * (temp - 25.0) / 1000.0);

    // Write the new correction value to the register
    I2C_WriteBytes(DS3231_ADDRESS, 0x0A, (uint8_t*)&correction, 2);

    // Enable the automatic temperature compensation
    I2C_ReadBytes(DS3231_ADDRESS, 0x0E, &status, 1);
    I2C_WriteByte(DS3231_ADDRESS, 0x0E, status | 0x20);
}