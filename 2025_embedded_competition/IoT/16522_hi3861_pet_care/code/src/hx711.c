#include "hx711.h"
#include "hi_time.h"
#include "stdio.h"

// 校准参数 - 根据实际称重传感器调整
float hx711_offset = 0;    // 零点偏移值   //去皮后串口记录偏移量为465577
float hx711_scale = 433.0;  // 转换比例因子(需校准)  原始数据value = 38 × 2280 + 465577 = 86640 + 465577 = 552217
                             // hx711_scale = (552217 - 465577) / 200 = 86640 / 200 = 433.2

// 设置SCK引脚为输出模式
static void HX711_SCK_Output(void) {
    GpioSetDir(HX711_SCK_PIN, WIFI_IOT_GPIO_DIR_OUT);
}

// 设置DOUT引脚为输入模式
static void HX711_DOUT_Input(void) {
    GpioSetDir(HX711_DOUT_PIN, WIFI_IOT_GPIO_DIR_IN);
    IoSetPull(HX711_DOUT_PIN, WIFI_IOT_IO_PULL_UP);
}

// 设置SCK引脚电平
static void HX711_SCK_SetLevel(u8 level) {
    GpioSetOutputVal(HX711_SCK_PIN, level);
}

// 读取DOUT引脚电平
static u8 HX711_DOUT_ReadLevel(void) {
    WifiIotGpioValue value;
    GpioGetInputVal(HX711_DOUT_PIN, &value);
    return value;
}

// 初始化HX711
void HX711_Init(void) {
    // 初始化GPIO
    GpioInit();
    
    // 设置GPIO复用功能为普通GPIO
    IoSetFunc(HX711_DOUT_PIN, WIFI_IOT_IO_FUNC_GPIO_12_GPIO);
    IoSetFunc(HX711_SCK_PIN, WIFI_IOT_IO_FUNC_GPIO_13_GPIO);
    
    // 配置引脚方向
    HX711_DOUT_Input();
    HX711_SCK_Output();
    
    // 初始化SCK为低电平
    HX711_SCK_SetLevel(0);
    
    // 延时等待模块稳定
    hi_udelay(100000);
}

// 读取HX711原始数据
u32 HX711_Read(void) {
    u32 count = 0;
    u8 i;
    
    // 等待DOUT变低，表示数据准备好
    while (HX711_DOUT_ReadLevel() == 1);
    
    // 读取24位数据
    for (i = 0; i < 24; i++) {
        HX711_SCK_SetLevel(1);
        hi_udelay(1);
        count = count << 1;
        HX711_SCK_SetLevel(0);
        hi_udelay(1);
        if (HX711_DOUT_ReadLevel() == 1) {
            count++;
        }
    }
    
    // 设置增益（额外的时钟脉冲）
    for (i = 0; i < HX711_GAIN_128_CHANNEL_A; i++) {
        HX711_SCK_SetLevel(1);
        hi_udelay(1);
        HX711_SCK_SetLevel(0);
        hi_udelay(1);
    }
    
    // HX711输出的是补码，转换为有符号数
    if (count & 0x800000) {
        count |= 0xFF000000;
    }
    return count;
}

// 读取平均数据（多次采样取平均，减少噪声）
u32 HX711_Read_Average(u8 times) {
    u32 sum = 0;
    u8 i;
    
    for (i = 0; i < times; i++) {
        sum += HX711_Read();
        // 采样间隔
        hi_udelay(50000);
    }
    return sum / times;

}

// 获取重量(克)
float HX711_Get_Weight(u8 times) {
    u32 value = 0;
    float weight = 0.0;
    
    // 读取平均数据
    value = HX711_Read_Average(times);
    
    // 应用偏移和比例因子计算重量
    weight = (float)(value - hx711_offset) / hx711_scale;
    
    return weight;
}

// 去皮重（设置当前值为零点）
void HX711_Tare(u8 times) {
    u32 offset = HX711_Read_Average(times);
    hx711_offset = offset;
}


// 设置比例因子
void HX711_SetScale(float scale) {
    hx711_scale = scale;
}

// 设置偏移值
void HX711_SetOffset(u32 offset) {
    hx711_offset = offset;
}