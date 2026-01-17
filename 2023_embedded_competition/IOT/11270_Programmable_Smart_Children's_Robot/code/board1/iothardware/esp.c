#include "esp.h"
#include "connect.h"

#define ESP_DELAY 500

void Esp8266_GpioInit()
{

    unsigned int ret;
    unsigned char Rdata[100] = {0};
    unsigned char *Wdata = "flag==1";
    IoTGpioInit(U1_RX);
    IoTGpioInit(U1_TX);
    IoSetFunc(U1_RX, 2);
    IoSetFunc(U1_TX, 2);
    IotUartAttribute uartAttr = {
        .baudRate = 115200, /* baudRate: 115200 */
        .dataBits = 8,      /* dataBits: 8bits */
        .stopBits = 1,      /* stop bit */
        .parity = 0,
    };
    ret = IoTUartInit(HI_UART_IDX_1, &uartAttr);
    if (!ret)
    {
        printf("HI_UART_IDX_1 fail\r\n");
    }
    printf("%s", AT1);
    IoTUartWrite(HI_UART_IDX_1, AT1, strlen(AT1));
    osDelay(300);
    printf("%s", AT2);
    IoTUartWrite(HI_UART_IDX_1, AT2, strlen(AT2));
    osDelay(300);
    printf("%s", TEMP_AT);
    IoTUartWrite(HI_UART_IDX_1, TEMP_AT, strlen(TEMP_AT));
    osDelay(ESP_DELAY);
    printf("%s", AT3);
    IoTUartWrite(HI_UART_IDX_1, AT3, strlen(AT3));
    osDelay(ESP_DELAY);
    printf("%s", AT4);
    IoTUartWrite(HI_UART_IDX_1, AT4, strlen(AT4));
    osDelay(ESP_DELAY);
    printf("%s", AT5);
    IoTUartWrite(HI_UART_IDX_1, AT5, strlen(AT5));
    osDelay(ESP_DELAY);
    printf("%s", AT6);
    IoTUartWrite(HI_UART_IDX_1, AT6, strlen(AT6));
    osDelay(ESP_DELAY);
    printf("%s", AT7);
    IoTUartWrite(HI_UART_IDX_1, AT7, strlen(AT7));
    osDelay(ESP_DELAY);
    printf("%s", Wdata);
    IoTUartWrite(HI_UART_IDX_1, Wdata, strlen(Wdata));
    osDelay(ESP_DELAY);
    printf("%s", AT8);
    IoTUartWrite(HI_UART_IDX_1, AT8, strlen(AT8));
}

void LED_GpioInit()
{
    IoTGpioInit(LED_GPIO);
    IoSetFunc(LED_GPIO, 0);
    IoTGpioSetDir(LED_GPIO, IOT_GPIO_DIR_OUT);
    IoTGpioSetOutputVal(LED_GPIO, IOT_GPIO_VALUE0);
}

void LED_Toggle()
{
    static IotGpioValue status = IOT_GPIO_VALUE0;
    if (status == IOT_GPIO_VALUE0)
        status = IOT_GPIO_VALUE1;
    else
        status = IOT_GPIO_VALUE0;
    IoTGpioSetOutputVal(LED_GPIO, status);
}

extern uint8_t RobotMode;
extern float MOTOR_ANGLE;
extern unsigned char SPEED;

// 通信任务，用于接收指令，保持和服务器的联系
static void *EspTask(void *parame)
{
    (void)parame;
    unsigned char Rdata[50] = {0}; // 接收数据缓冲区
    unsigned short i = 0;          // 计数
    float distance = 0;

    printf("Esp task start\r\n");
    IoTUartWrite(HI_UART_IDX_2, "startpend", strlen("startpend"));
    while (1)
    {
        if (IoTUartRead(HI_UART_IDX_1, Rdata, 50))
        {
            if (strstr((const char *)Rdata, "PROGRAM_MOD"))
            {
                RobotMode = PROGRAM_MODE;
                IoTUartWrite(HI_UART_IDX_2, "startpend", strlen("startpend"));
            }
            else if (strstr((const char *)Rdata, "MONITOR_MOD"))
            {
                RobotMode = MONITOR_MODE;
                IoTUartWrite(HI_UART_IDX_2, "startmend", strlen("startpend"));
            }
            if (RobotMode == PROGRAM_MODE || RobotMode == MONITOR_MODE)
            {
                if (str_analyse(Rdata))
                {
                    printf("done\r\n");
                }
            }
            memset(Rdata, 0, 50);
        }
        else
        {
            if (i >= 50)
            {
                IoTUartWrite(HI_UART_IDX_1, "this is robot\r\n", strlen("this is robot\r\n"));
                i = 0;
            }
        }
        i++;
        // printf("esp\r\n");
        //  if (IoTUartRead(HI_UART_IDX_2, Rdata, 50))
        //  {
        //      printf("Rdata:%s", Rdata);
        //      memset(Rdata, 0, 50);
        //  }
        // IoTUartWrite(HI_UART_IDX_2, "board1", strlen("board1") + 1);
        // distance = Get_HCS_Distance();
        // printf("distance:%f\r\n", distance);
        LED_Toggle();
        osDelay(2);
    }
}

static void EspEntry(void)
{
    osThreadAttr_t attr;

    Esp8266_GpioInit();
    Connect_GpioInit();
    LED_GpioInit();
    HCSR04_Gpio_Init();
    SPEED = 18000;
    attr.name = "EspTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = ESP_TASK_STACK_SIZE;
    attr.priority = 24;

    if (osThreadNew((osThreadFunc_t)EspTask, NULL, &attr) == NULL)
    {
        printf("[EspEntry] Falied to create EspTask!\n");
    }
}

SYS_RUN(EspEntry);