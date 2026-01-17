#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "gpio.h"
#include "hal_gpio.h"
#include "test_suite_log.h"
#include "app_init.h"
#include "systick.h"
#include "uart.h"
#include "watchdog.h"
#include "osal_debug.h"

#include "cmsis_os2.h"


#define UART_BAUDRATE 115200
#define UART_PARITY_BIT 0
#define UART_TRANSFER_SIZE 500 
#define IOT_GPIO_RX 16
#define IOT_GPIO_TX 15
#define CONFIG_UART1_PIN_MODE 1   
#define CONFIG_UART1_BUS_ID 1

#define IOT_UART_IDX_1 1
#define DTOF_DATA_LEN 137

#define TASK_STACK_SIZE 1024
#define TASK_PRIO 24
#define CRC_LEN 133

#define UART_BAUDRATE 115200
#define UART_PARITY_BIT 0
#define UART_TRANSFER_SIZE 500 
#define IOT_GPIO_RX 16
#define IOT_GPIO_TX 15

#define CONFIG_UART1_PIN_MODE 1   
#define CONFIG_UART1_BUS_ID 1

#define IOT_UART_IDX_1 1
#define DTOF_DATA_LEN 137

#define TASK_STACK_SIZE 1024
#define TASK_PRIO 24
#define CRC_LEN 133

static uint8_t g_app_uart_rx_buff[UART_TRANSFER_SIZE] = {0};
static unsigned int crc32table[256];
unsigned char uartReadBuff[300] = {0};
unsigned char crcBuff[300] = {0};

typedef struct {
    int mathloog;      
    char* direction; 
} DtofResult;


static unsigned int crc32(const unsigned char *buf, unsigned int size)
{
    unsigned int i, crc = 0xFFFFFFFF;

    for (i = 0; i < size; i++)
    {
        crc = crc32table[(crc ^ buf[i]) & 0xff] ^ (crc >> 8); 
    }
    return crc ^ 0xFFFFFFFF;
}

static uart_buffer_config_t g_app_uart_buffer_config = {
    .rx_buffer = g_app_uart_rx_buff,   
    .rx_buffer_size = UART_TRANSFER_SIZE 
};

void gpio_init(void)
{
    uapi_pin_set_mode(IOT_GPIO_TX, CONFIG_UART1_PIN_MODE);
    uapi_pin_set_mode(IOT_GPIO_RX, CONFIG_UART1_PIN_MODE);
}

void usr_uart_config(void)
{
    uart_attr_t attr = {
        .baud_rate = UART_BAUDRATE,  
        .data_bits = UART_DATA_BIT_8, 
        .stop_bits = UART_STOP_BIT_1, 
        .parity = UART_PARITY_NONE      
    };

    uart_pin_config_t pin_config = {
        .tx_pin = IOT_GPIO_TX,
        .rx_pin = IOT_GPIO_RX,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE
    };
    uapi_uart_deinit(CONFIG_UART1_BUS_ID); 
    int res = uapi_uart_init(CONFIG_UART1_BUS_ID, &pin_config, &attr, NULL, &g_app_uart_buffer_config); 
    if (res != 0) {
        printf("uart init failed res = %02x\r\n", res);
    }
}

void init_crc_table(void)
{
    unsigned int c;
    unsigned int i,j;
    for (i = 0; i < 256; i++)
    {
        c = (unsigned int)i;
        for (j = 0; j < 8; j++)
        {
            if (c & 1)
                c = 0xedb88320L ^ (c >> 1);
            else
                c = c >> 1;
        }
        crc32table[i] = c;
    }
}

int mathloog = 4; 
DtofResult dtof_task(void)
{
    static int r = 0;
    static int g = 0;
    static int y = 0;
    static int d = 0;
    unsigned short int *data = NULL;
    short int i = 0;
    unsigned int len = 0;
    unsigned int crc_data = 0;
    static int left_g = 0;  
    static int mid_g = 0;  
    static int right_g = 0; 
    DtofResult result = {0}; 
    result.direction = "中";  

    gpio_init();

    usr_uart_config();

    init_crc_table();
    (void)uapi_watchdog_kick(); 
    len += uapi_uart_read(IOT_UART_IDX_1, uartReadBuff + len, DTOF_DATA_LEN, 1);
    if (len >= DTOF_DATA_LEN)
    {
        if (uartReadBuff[0] == 0xAA && uartReadBuff[1] == 0x55 && uartReadBuff[132] == 0xFF)
        {
            memcpy(crcBuff, uartReadBuff, CRC_LEN);
            crc_data = crc32(crcBuff, CRC_LEN);

            if (crc_data == *(unsigned int *)(&uartReadBuff[CRC_LEN]))
            {
                for (i = 0; i < 64; i++)
                {
                    data = (unsigned short int *)(&uartReadBuff[i * 2 + 4]);
                    unsigned short distance = *data;
                    int row = i / 8;     

                    if (distance < 80)
                    {
                        r += 1;
                    }
                    else if (distance >= 80 && distance < 300)
                    {
                        y += 1;
                    }
                    else if (distance >= 400 && distance < 750)
                    { 
                        g += 1;
                        if (row < 4)
                        {
                            left_g++;
                        }
                        else
                        { 
                            right_g++;
                        }
                    }
                }
                d = d + 1;

                int direction = 0; 
                if (r >= 64)
                {
                    result.mathloog = 1;;
                }
                else if (y >= 32)
                {
                    result.mathloog = 2;
                }
                else if (g >= 16)
                {
                    result.mathloog = 3;
                    int dir = 0;
                    if (left_g > mid_g && left_g > right_g)
                    {
                        dir = -1;
                        result.direction = "左";
                    }
                    else if (right_g > mid_g && right_g > left_g)
                    {
                        dir = 1;
                        result.direction = "右";
                    }
                    else
                    {
                        dir = 0; 
                        result.direction = "中";
                    }
                    printf("危险等级3，方向：%s\n", dir == -1 ? "左" : (dir == 1 ? "右" : "中"));
                }
                else
                {
                    result.mathloog = 4;
                    printf("无危险，方向：%s\n", direction == -1 ? "左" : (direction == 1 ? "右" : "中"));
                }
            }
            else
            {
                printf("crc32 fail !!!\r\n");
            }
        }
        len = 0;
        crc_data = 0;
        printf("Uart read data:r = %d,y = %d,g = %d\r\n", r, y, g);
        r = y = g = 0;
        data = NULL;
        left_g = mid_g = right_g = 0;
        memset(uartReadBuff, 0, sizeof(uartReadBuff));
        memset(crcBuff, 0, sizeof(crcBuff));
    }
    if (len == 0)
    {
        crc_data = 0;
        r = y = g = 0;
        data = NULL;
        memset(uartReadBuff, 0, sizeof(uartReadBuff));
        memset(crcBuff, 0, sizeof(crcBuff));
    }
    return result;
}

