/**
 * @file oled_driver.c
 * @brief Driver for OLED display.
 */
#include "oled_driver.h"
#include "oledfont.h"
#include "i2c.h"
#include "pinctrl.h"
#include "soc_osal.h"
#include <string.h>

// ================= 硬件平台配置 =================
#define PIN_I2C0_SDA        15
#define PIN_MODE_I2C0_SDA   2
#define PIN_I2C0_SCL        16
#define PIN_MODE_I2C0_SCL   2
#define I2C_HS_MODE_MASTER_CODE_DEFAULT 0
// ====================================================================


// ----------------- I2C 配置 -----------------
#define OLED_I2C_BUS_ID     1
#define OLED_I2C_ADDR       0x3C
#define OLED_CMD            0x00
#define OLED_DATA           0x40

// --- 内部函数前向声明 ---
static void OLED_WR_Byte(uint8_t data, uint8_t mode);

// ----------------- 显存缓冲区 -----------------
uint8_t g_oled_gram[OLED_WIDTH][OLED_HEIGHT / 8];

// ----------------- 底层通信函数 -----------------
static void OLED_WR_Byte(uint8_t data, uint8_t mode)
{
    uint8_t buffer[2];

    if (mode) {
        buffer[0] = OLED_DATA;
    } else {
        buffer[0] = OLED_CMD;
    }
    buffer[1] = data;

    i2c_data_t i2c_data = {
        .send_buf = buffer,
        .send_len = sizeof(buffer),
    };
    uapi_i2c_master_write(OLED_I2C_BUS_ID, OLED_I2C_ADDR, &i2c_data);
}

// ----------------- 核心功能函数 (OLED_Refresh, OLED_Clear, OLED_Init) -----------------
void OLED_Refresh(void)
{
    uint8_t i, x;
    for (i = 0; i < (OLED_HEIGHT / 8); i++) {
        OLED_WR_Byte(0xB0 + i, OLED_CMD);
        OLED_WR_Byte(0x00, OLED_CMD);
        OLED_WR_Byte(0x10, OLED_CMD);

        uint8_t page_data[OLED_WIDTH + 1];
        page_data[0] = OLED_DATA;
        
        for (x = 0; x < OLED_WIDTH; x++) {
            page_data[x + 1] = g_oled_gram[x][i];
        }

        i2c_data_t i2c_data = {
            .send_buf = page_data,
            .send_len = sizeof(page_data),
        };
        uapi_i2c_master_write(OLED_I2C_BUS_ID, OLED_I2C_ADDR, &i2c_data);
    }
}

void OLED_Clear(void)
{
    memset(g_oled_gram, 0, sizeof(g_oled_gram));
}

void OLED_Init(void)
{
    uapi_pin_set_mode(PIN_I2C0_SDA, PIN_MODE_I2C0_SDA);
    uapi_pin_set_mode(PIN_I2C0_SCL, PIN_MODE_I2C0_SCL);
    uapi_i2c_master_init(OLED_I2C_BUS_ID, 400000, I2C_HS_MODE_MASTER_CODE_DEFAULT);
    osal_msleep(200);

    OLED_WR_Byte(0xAE, OLED_CMD); // 关闭显示
    OLED_WR_Byte(0xFD, OLED_CMD); // 设置命令锁
    OLED_WR_Byte(0x12, OLED_CMD); // 解锁
    OLED_WR_Byte(0xD5, OLED_CMD); // 设置显示时钟分频
    OLED_WR_Byte(0xA0, OLED_CMD);
    OLED_WR_Byte(0xA8, OLED_CMD); // 设置复用率
    OLED_WR_Byte(OLED_HEIGHT - 1, OLED_CMD);
    OLED_WR_Byte(0xD3, OLED_CMD); // 设置显示偏移
    OLED_WR_Byte(0x00, OLED_CMD);
    OLED_WR_Byte(0x40, OLED_CMD); // 设置起始行地址
    OLED_WR_Byte(0xA1, OLED_CMD); // 设置段重映射
    OLED_WR_Byte(0xC8, OLED_CMD); // 设置COM扫描方向
    OLED_WR_Byte(0xDA, OLED_CMD); // 设置COM引脚硬件配置
    OLED_WR_Byte(0x12, OLED_CMD);
    OLED_WR_Byte(0x81, OLED_CMD); // 设置对比度
    OLED_WR_Byte(0x7F, OLED_CMD);
    OLED_WR_Byte(0xD9, OLED_CMD); // 设置预充电周期
    OLED_WR_Byte(0x82, OLED_CMD);
    OLED_WR_Byte(0xDB, OLED_CMD); // 设置VCOMH
    OLED_WR_Byte(0x34, OLED_CMD);
    OLED_WR_Byte(0xA4, OLED_CMD); // 全局显示开启
    OLED_WR_Byte(0xA6, OLED_CMD); // 设置为正常显示

    OLED_Clear();
    OLED_Refresh();

    OLED_WR_Byte(0xAF, OLED_CMD); // 打开显示
}


// --- 显示开关 (OLED_DisPlay_On, OLED_DisPlay_Off) ---
void OLED_DisPlay_On(void)
{
    OLED_WR_Byte(0x8D, OLED_CMD);
    OLED_WR_Byte(0x14, OLED_CMD);
    OLED_WR_Byte(0xAF, OLED_CMD);
}

void OLED_DisPlay_Off(void)
{
    OLED_WR_Byte(0x8D, OLED_CMD);
    OLED_WR_Byte(0x10, OLED_CMD);
    OLED_WR_Byte(0xAE, OLED_CMD);
}

// ----------------- 绘图函数 -----------------

void OLED_DrawPoint(uint8_t x, uint8_t y, uint8_t mode)
{
    if (x >= OLED_WIDTH || y >= OLED_HEIGHT) {
        return;
    }
    uint8_t page = y / 8;
    uint8_t bit_pos = y % 8;
    uint8_t pattern = 1 << bit_pos;
    if (mode) {
        g_oled_gram[x][page] |= pattern;
    } else {
        g_oled_gram[x][page] &= ~pattern;
    }
}

// ... (OLED_ShowChar, OLED_ShowString, oled_itoa, OLED_ShowNum) ...
void OLED_ShowChar(uint8_t x, uint8_t y, char chr, FontDef font, uint8_t mode)
{
    uint8_t i, j;
    uint16_t char_data;
    uint16_t offset = (chr - ' ') * font.FontHeight;

    if (x > (OLED_WIDTH - font.FontWidth)) {
        return;
    }

    for (j = 0; j < font.FontHeight; j++) {
        char_data = font.data[offset + j];
        for (i = 0; i < font.FontWidth; i++) {
            if (char_data & (0x8000 >> i)) {
                OLED_DrawPoint(x + i, y + j, mode);
            } else {
                OLED_DrawPoint(x + i, y + j, !mode);
            }
        }
    }
}

void OLED_ShowString(uint8_t x, uint8_t y, const char *str, FontDef font, uint8_t mode)
{
    while (*str) {
        if (x > (OLED_WIDTH - font.FontWidth)) {
            x = 0;
            y += font.FontHeight;
        }
        OLED_ShowChar(x, y, *str, font, mode);
        x += font.FontWidth;
        str++;
    }
}

static void oled_itoa(uint32_t num, char* str, uint8_t len)
{
    uint8_t i = len - 1;
    str[len] = '\0';
    
    if (num == 0 && len > 0) {
        str[i--] = '0';
    } else {
        do {
            if (i == (uint8_t)-1) break;
            str[i--] = (num % 10) + '0';
            num /= 10;
        } while (num != 0);
    }

    while (i != (uint8_t)-1) {
        str[i--] = ' ';
    }
}

void OLED_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len, FontDef font, uint8_t mode)
{
    char str[11];
    if (len > 10) len = 10;
    oled_itoa(num, str, len);
    OLED_ShowString(x, y, str, font, mode);
}

/**
 * @brief 显示16x16的中文字符 (修正版)
 * @note 此函数按照“逐列式、顺向”格式正确读取字库数据。
 * 数据格式为 [列0-上, 列0-下, 列1-上, 列1-下, ...]
 * @param x          起始横坐标
 * @param y          起始纵坐标
 * @param char_index 汉字在 g_chineseFont16x16 数组中的索引
 * @param mode       显示模式 (1: 正常显示, 0: 反色显示)
 */
void OLED_ShowChinese(uint8_t x,uint8_t y,uint8_t num, uint8_t mode)
{
	uint8_t i,m,n=0,temp,chr1;
	uint8_t x0=x,y0=y;
    uint8_t size1=16;
	uint8_t size3=size1/8;
	while(size3--)
{
		chr1=num*size1/8+n;
		n++;
    for(i=0;i<size1;i++)
    {
		temp=g_chineseFont16x16[chr1][i];//调用16*16字体				
		for(m=0;m<8;m++)
		{
		    if(temp&0x01)OLED_DrawPoint(x,y,mode);
			temp>>=1;
			y++;
		}
		x++;
		if((x-x0)==size1)
		{x=x0;y0=y0+8;}
		y=y0;
    }    
}
}
/**
 * @brief 在指定位置显示一串16x16的汉字 (修正版)
 * @param p_str_idx 指向汉字索引数组的指针
 * @param count     要显示的汉字数量
 */
void OLED_ShowChineseString(uint8_t x, uint8_t y, const uint8_t *p_str_idx, uint8_t count, uint8_t mode)
{
    while (count--)
    {
        // 如果当前行剩余空间不足以显示一个汉字，则换行
        if (x > (OLED_WIDTH - 16)) {
            x = 0;
            y += 16; // 换行，行高为16
        }
        // 调用修正后的单字显示函数
        OLED_ShowChinese(x, y, *p_str_idx, mode);
        p_str_idx++;
        x += 16; // 每个汉字宽度为16，光标右移
    }
}

void OLED_DrawLine(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, uint8_t mode)
{
    uint8_t i;
    // 确保坐标不超出范围
    if (x1 > OLED_WIDTH-1 || y1 > OLED_HEIGHT-1 || x2 > OLED_WIDTH-1 || y2 > OLED_HEIGHT-1) {
        return;
    }

    if (y1 == y2) { // 画水平线
        for (i = x1; i <= x2; ++i) {
            OLED_DrawPoint(i, y1, mode);
        }
    } else if (x1 == x2) { // 画垂直线
        for (i = y1; i <= y2; ++i) {
            OLED_DrawPoint(x1, i, mode);
        }
    }
    // 注意: 此简化版函数不支持斜线
}