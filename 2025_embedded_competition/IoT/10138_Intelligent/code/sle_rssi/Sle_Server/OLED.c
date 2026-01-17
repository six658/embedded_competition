#include "stdio.h"
#include "i2c.h"
#include "OLED_Font.h"
#include "OLED.h"
#define I2C_SDA  15
#define I2C_SCL  16
#define CONFIG_PIN_MODE 2

#define OLED_I2C_IDX 1        // 模块的I2C总线号
#define OLED_I2C_SPEED 100000 // 100KHz 50mhz=50 000 000
#define I2C_MASTER_ADDR 0x0
#define OLED_ADDRESS 0x3C  // 假设OLED设备地址为0x3C
#define OLED_CHN_CHAR_WIDTH 2  
/**
  * OLED显存数组
  * 所有的显示函数，都只是对此显存数组进行读写
  * 随后调用OLED_Update函数或OLED_UpdateArea函数
  * 才会将显存数组的数据发送到OLED硬件，进行显示
  */
uint8_t OLED_DisplayBuf[8][128];
//#define OLED_8X16				8
//#define OLED_6X8				6

/*IsFilled参数数值*/
#define OLED_UNFILLED			0
#define OLED_FILLED				1

// 初始化硬件I2C
uint32_t OLED_I2C_Init(void)
{
    uint32_t result;
    uint32_t baudrate = OLED_I2C_SPEED;       // I2C速度
    uint32_t hscode = I2C_MASTER_ADDR;
	uapi_pin_set_mode(I2C_SCL, CONFIG_PIN_MODE);
    uapi_pin_set_mode(I2C_SDA, CONFIG_PIN_MODE);
    uapi_pin_set_pull(I2C_SCL, PIN_PULL_TYPE_UP);
    uapi_pin_set_pull(I2C_SDA, PIN_PULL_TYPE_UP);
    result = uapi_i2c_master_init(OLED_I2C_IDX, baudrate, hscode);

    if (result != ERRCODE_SUCC) {
        printf("I2C Init status is 0x%x!!!\r\n", result);
        return result;
    }
    printf("I2C Initialized successfully.\r\n");
    return ERRCODE_SUCC;
}

// 发送一个字节到OLED
void OLED_I2C_SendByte(uint8_t Byte)
{
    i2c_data_t data;
    data.send_buf = &Byte;
    data.send_len = 1;
    data.receive_buf = NULL;
    data.receive_len = 0;

    errcode_t result = uapi_i2c_master_write(OLED_I2C_IDX, OLED_ADDRESS, &data);
    if (result != ERRCODE_SUCC) {
        printf("Failed to send byte 0x%02X, error code: 0x%x\r\n", Byte, result);
    } else {
        printf("Sent byte 0x%02X successfully.\r\n", Byte);
    }
}

// 修改后的写命令函数
void OLED_WriteCommand(uint8_t Command)
{
    uint8_t buf[2] = {0x00, Command}; // 控制字节+命令
    i2c_data_t data;
    data.send_buf = buf;
    data.send_len = 2; // 发送两个字节
    data.receive_buf = NULL;
    data.receive_len = 0;

    errcode_t result = uapi_i2c_master_write(OLED_I2C_IDX, OLED_ADDRESS, &data);
    if (result != ERRCODE_SUCC) {
        printf("Write command 0x%02X failed: 0x%x\r\n", Command, result);
    }
}

// 修改后的写数据函数
void OLED_WriteData(uint8_t Data)
{
    uint8_t buf[2] = {0x40, Data}; // 控制字节+数据
    i2c_data_t data;
    data.send_buf = buf;
    data.send_len = 2; // 发送两个字节
    data.receive_buf = NULL;
    data.receive_len = 0;

    errcode_t result = uapi_i2c_master_write(OLED_I2C_IDX, OLED_ADDRESS, &data);
    if (result != ERRCODE_SUCC) {
        printf("Write data 0x%02X failed: 0x%x\r\n", Data, result);
    }
}

// 批量写入数据到OLED
void OLED_WriteDataBulk(const uint8_t *Data, uint8_t Length)
{
    uint8_t buf[Length + 1];
    buf[0] = 0x40; // 控制字节
    memcpy(&buf[1], Data, Length);

    i2c_data_t data;
    data.send_buf = buf;
    data.send_len = Length + 1; // 发送控制字节加上数据长度
    data.receive_buf = NULL;
    data.receive_len = 0;

    errcode_t result = uapi_i2c_master_write(OLED_I2C_IDX, OLED_ADDRESS, &data);
    if (result != ERRCODE_SUCC) {
        printf("Write bulk data failed: 0x%x\r\n", result);
    }
}


// 设置光标位置
void OLED_SetCursor(uint8_t Y, uint8_t X)
{
    OLED_WriteCommand(0xB0 | Y);                    // 设置Y位置
    OLED_WriteCommand(0x10 | ((X & 0xF0) >> 4));    // 设置X位置高4位
    OLED_WriteCommand(0x00 | (X & 0x0F));           // 设置X位置低4位
}

// OLED初始化
void OLED_Init(void)
{
    osal_mdelay(100); // 100ms延时
    if (OLED_I2C_Init() != ERRCODE_SUCC) {
        printf("OLED_I2C_Init failed!\r\n");
        return;
    }

    OLED_WriteCommand(0xAE);	// 关闭显示


    OLED_WriteCommand(0xD5);	// 设置显示时钟分频比/振荡器频率
    OLED_WriteCommand(0x80);

    OLED_WriteCommand(0xA8);	// 设置多路复用率
    OLED_WriteCommand(0x3F);

    OLED_WriteCommand(0xD3);	// 设置显示偏移
    OLED_WriteCommand(0x00);

    OLED_WriteCommand(0x40);	// 设置显示开始行

    OLED_WriteCommand(0xA1);	// 设置左右方向，0xA1正常 0xA0左右反置

    OLED_WriteCommand(0xC8);	// 设置上下方向，0xC8正常 0xC0上下反置

    OLED_WriteCommand(0xDA);	// 设置COM引脚硬件配置
    OLED_WriteCommand(0x12);

    OLED_WriteCommand(0x81);	// 设置对比度控制
    OLED_WriteCommand(0xCF);

    OLED_WriteCommand(0xD9);	// 设置预充电周期
    OLED_WriteCommand(0xF1);
  
    OLED_WriteCommand(0xDB);	// 设置VCOMH取消选择级别
    OLED_WriteCommand(0x30);

    OLED_WriteCommand(0xA4);	// 设置整个显示打开/关闭

    OLED_WriteCommand(0xA6);	// 设置正常/倒转显示

    OLED_WriteCommand(0x8D);	// 设置充电泵
    OLED_WriteCommand(0x14);

    OLED_WriteCommand(0xAF);	// 开启显示

    OLED_Clear();				// OLED清屏

	osal_mdelay(100);
}

// 清屏
void OLED_Clear(void)
{  
    uint8_t i, j;
    for (j = 0; j < 8; j++)
    {
        OLED_SetCursor(j, 0);
        for(i = 0; i < 128; i++)
        {
            OLED_WriteData(0x00);
        }
    }
}

uint32_t OLED_Pow(uint32_t X, uint32_t Y)
{
	uint32_t Result = 1;	//结果默认为1
	while (Y --)			//累乘Y次
	{
		Result *= X;		//每次把X累乘到结果上
	}
	return Result;
}
void OLED_ShowChar(uint8_t X, uint8_t Y, char Char, uint8_t FontSize)
{
	if (FontSize == OLED_8X16)		//字体为宽8像素，高16像素
	{
		/*将ASCII字模库OLED_F8x16的指定数据以8*16的图像格式显示*/
		OLED_ShowImage(X, Y, 8, 16, OLED_F8x16[Char - ' ']);
	}
	else if(FontSize == OLED_6X8)	//字体为宽6像素，高8像素
	{
		/*将ASCII字模库OLED_F6x8的指定数据以6*8的图像格式显示*/
		OLED_ShowImage(X, Y, 6, 8, OLED_F6x8[Char - ' ']);
	}
}


void OLED_ShowString(uint8_t X, uint8_t Y, char *String, uint8_t FontSize)
{
	uint8_t i;
	for (i = 0; String[i] != '\0'; i++)		//遍历字符串的每个字符
	{
		/*调用OLED_ShowChar函数，依次显示每个字符*/
		OLED_ShowChar(X + i * FontSize, Y, String[i], FontSize);
	}
}


void OLED_ShowNum(uint8_t X, uint8_t Y, uint32_t Number, uint8_t Length, uint8_t FontSize)
{
	uint8_t i;
	for (i = 0; i < Length; i++)		//遍历数字的每一位							
	{
		/*调用OLED_ShowChar函数，依次显示每个数字*/
		/*Number / OLED_Pow(10, Length - i - 1) % 10 可以十进制提取数字的每一位*/
		/*+ '0' 可将数字转换为字符格式*/
		OLED_ShowChar(X + i * FontSize, Y, Number / OLED_Pow(10, Length - i - 1) % 10 + '0', FontSize);
	}
}


void OLED_ShowSignedNum(uint8_t X, uint8_t Y, int32_t Number, uint8_t Length, uint8_t FontSize)
{
	uint8_t i;
	uint32_t Number1;
	
	if (Number >= 0)						//数字大于等于0
	{
		OLED_ShowChar(X, Y, '+', FontSize);	//显示+号
		Number1 = Number;					//Number1直接等于Number
	}
	else									//数字小于0
	{
		OLED_ShowChar(X, Y, '-', FontSize);	//显示-号
		Number1 = -Number;					//Number1等于Number取负
	}
	
	for (i = 0; i < Length; i++)			//遍历数字的每一位								
	{
		/*调用OLED_ShowChar函数，依次显示每个数字*/
		/*Number1 / OLED_Pow(10, Length - i - 1) % 10 可以十进制提取数字的每一位*/
		/*+ '0' 可将数字转换为字符格式*/
		OLED_ShowChar(X + (i + 1) * FontSize, Y, Number1 / OLED_Pow(10, Length - i - 1) % 10 + '0', FontSize);
	}
}


void OLED_ShowHexNum(uint8_t X, uint8_t Y, uint32_t Number, uint8_t Length, uint8_t FontSize)
{
	uint8_t i, SingleNumber;
	for (i = 0; i < Length; i++)		//遍历数字的每一位
	{
		/*以十六进制提取数字的每一位*/
		SingleNumber = Number / OLED_Pow(16, Length - i - 1) % 16;
		
		if (SingleNumber < 10)			//单个数字小于10
		{
			/*调用OLED_ShowChar函数，显示此数字*/
			/*+ '0' 可将数字转换为字符格式*/
			OLED_ShowChar(X + i * FontSize, Y, SingleNumber + '0', FontSize);
		}
		else							//单个数字大于10
		{
			/*调用OLED_ShowChar函数，显示此数字*/
			/*+ 'A' 可将数字转换为从A开始的十六进制字符*/
			OLED_ShowChar(X + i * FontSize, Y, SingleNumber - 10 + 'A', FontSize);
		}
	}
}


void OLED_ShowBinNum(uint8_t X, uint8_t Y, uint32_t Number, uint8_t Length, uint8_t FontSize)
{
	uint8_t i;
	for (i = 0; i < Length; i++)		//遍历数字的每一位	
	{
		/*调用OLED_ShowChar函数，依次显示每个数字*/
		/*Number / OLED_Pow(2, Length - i - 1) % 2 可以二进制提取数字的每一位*/
		/*+ '0' 可将数字转换为字符格式*/
		OLED_ShowChar(X + i * FontSize, Y, Number / OLED_Pow(2, Length - i - 1) % 2 + '0', FontSize);
	}
}


void OLED_ShowFloatNum(uint8_t X, uint8_t Y, double Number, uint8_t IntLength, uint8_t FraLength, uint8_t FontSize)
{
	uint32_t Temp;
	
	if (Number >= 0)						//数字大于等于0
	{
		OLED_ShowChar(X, Y, '+', FontSize);	//显示+号
	}
	else									//数字小于0
	{
		OLED_ShowChar(X, Y, '-', FontSize);	//显示-号
		Number = -Number;					//Number取负
	}
	
	/*显示整数部分*/
	OLED_ShowNum(X + FontSize, Y, Number, IntLength, FontSize);
	
	/*显示小数点*/
	OLED_ShowChar(X + (IntLength + 1) * FontSize, Y, '.', FontSize);
	
	/*将Number的整数部分减掉，防止之后将小数部分乘到整数时因数过大造成错误*/
	Number -= (uint32_t)Number;
	
	/*将小数部分乘到整数部分，并显示*/
	Temp = OLED_Pow(10, FraLength);
	OLED_ShowNum(X + (IntLength + 2) * FontSize, Y, ((uint32_t)(Number * Temp)) % Temp, FraLength, FontSize);
}



void OLED_Update(void)
{
	uint8_t j;
	/*遍历每一页*/
	for (j = 0; j < 8; j ++)
	{
		/*设置光标位置为每一页的第一列*/
		OLED_SetCursor(j, 0);
		/*连续写入128个数据，将显存数组的数据写入到OLED硬件*/
		OLED_WriteDataBulk(OLED_DisplayBuf[j], 128);
	}
}



void OLED_ClearArea(uint8_t X, uint8_t Y, uint8_t Width, uint8_t Height)
{
	uint8_t i, j;
	
	/*参数检查，保证指定区域不会超出屏幕范围*/
	if (X > 127) {return;}
	if (Y > 63) {return;}
	if (X + Width > 128) {Width = 128 - X;}
	if (Y + Height > 64) {Height = 64 - Y;}
	
	for (j = Y; j < Y + Height; j ++)		//遍历指定页
	{
		for (i = X; i < X + Width; i ++)	//遍历指定列
		{
			OLED_DisplayBuf[j / 8][i] &= ~(0x01 << (j % 8));	//将显存数组指定数据清零
		}
	}
}


void OLED_ShowImage(uint8_t X, uint8_t Y, uint8_t Width, uint8_t Height, const uint8_t *Image)
{
	uint8_t i, j;
	
	/*参数检查，保证指定图像不会超出屏幕范围*/
	if (X > 127) {return;}
	if (Y > 63) {return;}
	
	/*将图像所在区域清空*/
	OLED_ClearArea(X, Y, Width, Height);
	
	/*遍历指定图像涉及的相关页*/
	/*(Height - 1) / 8 + 1的目的是Height / 8并向上取整*/
	for (j = 0; j < (Height - 1) / 8 + 1; j ++)
	{
		/*遍历指定图像涉及的相关列*/
		for (i = 0; i < Width; i ++)
		{
			/*超出边界，则跳过显示*/
			if (X + i > 127) {break;}
			if (Y / 8 + j > 7) {return;}
			
			/*显示图像在当前页的内容*/
			OLED_DisplayBuf[Y / 8 + j][X + i] |= Image[j * Width + i] << (Y % 8);
			
			/*超出边界，则跳过显示*/
			/*使用continue的目的是，下一页超出边界时，上一页的后续内容还需要继续显示*/
			if (Y / 8 + j + 1 > 7) {continue;}
			
			/*显示图像在下一页的内容*/
			OLED_DisplayBuf[Y / 8 + j + 1][X + i] |= Image[j * Width + i] >> (8 - Y % 8);
		}
	}
}



void OLED_ShowChinese(uint8_t X, uint8_t Y, char *Chinese)
{
	uint8_t pChinese = 0;
	uint8_t pIndex;
	uint8_t i;
	char SingleChinese[OLED_CHN_CHAR_WIDTH + 1] = {0};
	
	for (i = 0; Chinese[i] != '\0'; i ++)		//遍历汉字串
	{
		SingleChinese[pChinese] = Chinese[i];	//提取汉字串数据到单个汉字数组
		pChinese ++;							//计次自增
		
		/*当提取次数到达OLED_CHN_CHAR_WIDTH时，即代表提取到了一个完整的汉字*/
		if (pChinese >= OLED_CHN_CHAR_WIDTH)
		{
			pChinese = 0;		//计次归零
			
			/*遍历整个汉字字模库，寻找匹配的汉字*/
			/*如果找到最后一个汉字（定义为空字符串），则表示汉字未在字模库定义，停止寻找*/
			for (pIndex = 0; strcmp(OLED_CF16x16[pIndex].Index, "") != 0; pIndex ++)
			{
				/*找到匹配的汉字*/
				if (strcmp(OLED_CF16x16[pIndex].Index, SingleChinese) == 0)
				{
					break;		//跳出循环，此时pIndex的值为指定汉字的索引
				}
			}
			
			/*将汉字字模库OLED_CF16x16的指定数据以16*16的图像格式显示*/
			OLED_ShowImage(X + ((i + 1) / OLED_CHN_CHAR_WIDTH - 1) * 16, Y, 16, 16, OLED_CF16x16[pIndex].Data);
		}
	}
}
void OLED_ShowChinese1(uint8_t X, uint8_t Y, char *Chinese)
{
    uint8_t pIndex;
    char SingleChinese[4] = {0}; // 假设每个汉字占用最多3个字节+1个终止符
    
    for (int i = 0; Chinese[i] != '\0'; )
    {
        // 在此假设每个汉字由两个连续的char组成（比如GB2312编码）
        // 注意：这取决于实际使用的编码标准
        SingleChinese[0] = Chinese[i++];
        SingleChinese[1] = Chinese[i++];
        SingleChinese[2] = '\0'; // 结束符
        
        // 遍历整个汉字字模库，寻找匹配的汉字
        for (pIndex = 0; OLED_CF16x16[pIndex].Index[0] != '\0'; pIndex++)
        {
            if (strcmp(OLED_CF16x16[pIndex].Index, SingleChinese) == 0)
            {
                // 找到匹配的汉字，显示它
                OLED_ShowImage(X + ((i / 2 - 1) * 16), Y, 16, 16, OLED_CF16x16[pIndex].Data);
                break;
            }
        }

        // 如果没有找到匹配项，则跳过该字符
        if (OLED_CF16x16[pIndex].Index[0] == '\0') continue;
    }
}
/*
void OLED_ShowChinese2(uint8_t X, uint8_t Y, char *Chinese)
{
    uint8_t i, j;
    char SingleChinese[5] = {0}; // 足够存储一个UTF-8编码的中文字符
    
    for (i = 0; Chinese[i] != '\0'; i++)
    {
        // 提取单个汉字
        memcpy(SingleChinese, &Chinese[i], 3); // 假设是UTF-8编码
        SingleChinese[3] = '\0'; // 确保字符串终止
        
        // 查找对应字模
        for (j = 0; OLED_CF16x16[j].Index[0] != '\0'; j++)
        {
            if (strcmp(OLED_CF16x16[j].Index, SingleChinese) == 0)
            {
                // 显示找到的汉字
                OLED_ShowImage(X + i * 16, Y, 16, 16, OLED_CF16x16[j].Data);
                break;
            }
        }
        
        // 如果没有找到匹配项，则跳过该字符
        if (OLED_CF16x16[j].Index[0] == '\0') continue;
    }
}
*/
void OLED_ShowChinese2(uint8_t X, uint8_t Y, char *Chinese)
{
    uint8_t j;
    uint8_t i = 0;
    char SingleChinese[4]; // 存放一个 UTF-8 中文字符（最多3字节 + '\0'）

    while (Chinese[i] != '\0')
    {
        // 判断是否是 UTF-8 编码的中文字符（以 0xE 开头）
        if ((Chinese[i] & 0xF0) == 0xE0)
        {
            // 是中文字符，复制 3 字节
            memcpy(SingleChinese, &Chinese[i], 3);
            SingleChinese[3] = '\0'; // 添加字符串结束符

            // 查找对应字模
            for (j = 0; OLED_CF16x16[j].Index[0] != '\0'; j++)
            {
                if (strcmp(OLED_CF16x16[j].Index, SingleChinese) == 0)
                {
                    // 显示找到的汉字
                    OLED_ShowImage(X + (i / 3) * 16, Y, 16, 16, OLED_CF16x16[j].Data);
                    break;
                }
            }

            // 移动到下一个完整中文字符位置
            i += 3;
        }
        else
        {
            // 非中文字符，直接跳过（可选扩展为显示ASCII）
            i++;
        }
    }
}