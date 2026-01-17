#include "pinctrl.h"
#include "soc_osal.h"
#include "i2c.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "stdio.h"


#define IOT_SUCCESS 1
#define TEST_I2C           1       // 根据实际硬件调整I2C总线编号
#define I2C_BAUDRATE       400000  
#define I2C_MASTER_PIN_MODE 2
#define SHT30_ADDR         0x44    // 如果ADDR引脚接高电平，则使用0x45
#define SHT30_TASK_STACK_SIZE    0x1000
#define SHT30_TASK_PRIO          (osPriority_t)(17)
double Temperature = 0.0;
double Humidity = 0.0;
#define IOT_FAILURE 1
#define IOT_FAILURE 1
// 确保以下引脚宏正确定义（根据实际硬件）


///////////////////////////**********************************************************************/

unsigned int IoTI2cInit(unsigned int id, unsigned int baudrate)
{
    uint8_t hscode = 0x0;
#if defined(CONFIG_I2C_SUPPORT_DMA)
    uapi_dma_init();
    uapi_dma_open();
#endif
    if (uapi_i2c_master_init((i2c_bus_t)id, (uint32_t)baudrate, hscode) != ERRCODE_SUCC) {
        return IOT_FAILURE;
    }
#if defined(CONFIG_I2C_SUPPORT_INT)
    uapi_i2c_set_irq_mode((i2c_bus_t)id, 1);
#endif
    return IOT_SUCCESS;
}

unsigned int IoTI2cDeinit(unsigned int id)
{
    if (uapi_i2c_deinit((i2c_bus_t)id) != ERRCODE_SUCC) {
        return IOT_FAILURE;
    }
    return IOT_SUCCESS;
}

unsigned int IoTI2cWrite(unsigned int id, unsigned short deviceAddr, const unsigned char *data, unsigned int dataLen)
{
    if (data == NULL) {
        return IOT_FAILURE;
    }
    i2c_data_t datas = { 0 };
    datas.send_buf = (uint8_t *)data;
    datas.send_len = (uint32_t)dataLen;

    if (uapi_i2c_master_write((i2c_bus_t)id, (uint16_t)deviceAddr, &datas) != ERRCODE_SUCC) {
        return IOT_FAILURE;
    }
    return IOT_SUCCESS;
}

unsigned int IoTI2cRead(unsigned int id, unsigned short deviceAddr, unsigned char *data, unsigned int dataLen)
{
    if (data == NULL) {
        return IOT_FAILURE;
    }
    i2c_data_t datas = { 0 };
    datas.receive_buf = (uint8_t *)data;
    datas.receive_len = (uint32_t)dataLen;

    if (uapi_i2c_master_read((i2c_bus_t)id, (uint16_t)deviceAddr, &datas) != ERRCODE_SUCC) {
        return IOT_FAILURE;
    }
    return IOT_SUCCESS;
}

unsigned int IoTI2cSetBaudrate(unsigned int id, unsigned int baudrate)
{
    if (uapi_i2c_set_baudrate((i2c_bus_t)id, (uint32_t)baudrate) != ERRCODE_SUCC) {
        return IOT_FAILURE;
    }
    return IOT_SUCCESS;
}
/***********************************************************************/
// iic初始化
void sample_i2c_init(void) {
    uapi_pin_set_mode(15, I2C_MASTER_PIN_MODE);
    uapi_pin_set_mode(16, I2C_MASTER_PIN_MODE);
    uapi_pin_set_pull(15, PIN_PULL_TYPE_UP);
    uapi_pin_set_pull(16, PIN_PULL_TYPE_UP);

    IoTI2cInit(TEST_I2C, I2C_BAUDRATE) ;//初始化
}

// CRC 校验函数
unsigned char crc8(const unsigned char *data, int len) {
    const unsigned char POLYNOMIAL = 0x31;
    unsigned char crc = 0xFF;
    for (int j = 0; j < len; j++) {
        crc ^= data[j];
        for (int i = 0; i < 8; i++) {
            crc = (crc & 0x80) ? (crc << 1) ^ POLYNOMIAL : (crc << 1);
        }
    }
    return crc;
}

// 读取温湿度值
char SHT30_ReadData(unsigned int id) {
    unsigned char cmd[2] = {0x2C, 0x06}; // 单次测量，高重复性，时钟拉伸禁用
    unsigned char buff[6] = {0};

    // 发送测量命令
    if (IoTI2cWrite(id, SHT30_ADDR, cmd, 2) != IOT_SUCCESS) {
        osal_printk("发送测量命令失败\n");
        return 1;
    }

    // 等待测量完成（约15ms）
    osal_msleep(15); // 使用系统延时函数，确保任务调度正常

    // 读取数据
    if (IoTI2cRead(id, SHT30_ADDR, buff, 6) != IOT_SUCCESS) {
        osal_printk("读取数据失败\n");
        return 2;
    }

    // CRC校验
    if (crc8(buff, 2) != buff[2] || crc8(buff + 3, 2) != buff[5]) {
        osal_printk("lllllllllllllll\n");
        return 3;
    }

    // 计算温度
    uint16_t temp_raw = (buff[0] << 8) | buff[1];
    Temperature = (temp_raw * 175.0 / 65535.0) - 45.0;

    // 计算湿度
    uint16_t humi_raw = (buff[3] << 8) | buff[4];
    Humidity = (humi_raw * 100.0) / 65535.0;

    return 0;
}

// 获取温度值（单位为摄氏度）的函数
double get_temperature(void) {
    sample_i2c_init(); // 初始化I2C（建议在程序开始处初始化一次，此处仅为示例）
    char result = SHT30_ReadData(TEST_I2C);
    if (result == 0) {
        return Temperature;
    } else {
        osal_printk("读取失败，错误码：%d\n", result);
        return -1.0;
    }
}
double get_Humidity(void) {
    sample_i2c_init(); // 初始化I2C（建议在程序开始处初始化一次，此处仅为示例）
    char result = SHT30_ReadData(TEST_I2C);
    if (result == 0) {
        return Humidity;
    } else {
        osal_printk("读取失败，错误码：%d\n", result);
        return -1.0;
    }
}


/*
static void *SHT30_task(const char *arg)
{
    unused(arg);
  sample_i2c_init();
  char buff_get[10];
  while(1)
  {
   if (SHT30_ReadData(TEST_I2C) == 0)
   {
    osal_printk("2222222222");
       Humidity = get_Humidity();
      Temperature =  get_temperature();
      sprintf(buff_get,"get_temperature:%lf\r\n",Temperature);
      osal_printk(buff_get);
   }
   osal_msleep(2000);
   }
    return NULL;
}
static void SHT30_entry(void)
{
    
    osThreadAttr_t attr;

    attr.name = "SHT30_Task";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = SHT30_TASK_STACK_SIZE;
    attr.priority = SHT30_TASK_PRIO;

    if (osThreadNew((osThreadFunc_t)SHT30_task, NULL, &attr) == NULL) {
        // Create task fail. //
    }
}





app_run(SHT30_entry);
*/