/*
 * @Author: lpfwind 1402817215@qq.com
 * @Date: 2023-07-13 21:09:22
 * @LastEditors: lpfwind 1402817215@qq.com
 * @LastEditTime: 2023-07-18 14:29:49
 * @FilePath: /hoperun_hm_delay/applications/sample/wifi-iot/app/iothardware/connect.c
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#include "connect.h"

extern float Theta0, Theta1, Theta2, Theta3, Theta4, Theta5;

void Connect_GpioInit()
{
    unsigned int ret;
    IoTGpioInit(U2_RX);
    IoTGpioInit(U2_TX);
    IoSetFunc(U2_RX, 2);
    IoSetFunc(U2_TX, 2);
    IotUartAttribute uartAttr = {
        .baudRate = 115200, /* baudRate: 115200 */
        .dataBits = 8,      /* dataBits: 8bits */
        .stopBits = 1,      /* stop bit */
        .parity = 0,
    };
    ret = IoTUartInit(HI_UART_IDX_2, &uartAttr);
    IoTGpioInit(U1_RX);
    IoTGpioInit(U1_TX);
    IoSetFunc(U1_RX, 2);
    IoSetFunc(U1_TX, 2);
    ret = IoTUartInit(HI_UART_IDX_1, &uartAttr);
}

void LED_GpioInit()
{
    IoTGpioInit(LED_GPIO);
    IoSetFunc(LED_GPIO, 0);
    IoTGpioSetDir(LED_GPIO, IOT_GPIO_DIR_OUT);
    IoTGpioSetOutputVal(LED_GPIO, IOT_GPIO_VALUE0);
}

bool strnum_anlyse(unsigned char *str, unsigned short *shunxu, unsigned short *tar)
{
    uint16_t count = 0;
    uint16_t num = 0;
    if (str[*shunxu + 1] >= '0' && str[*shunxu + 1] <= '9')
    {
        for (uint16_t i = 1; str[*shunxu + i] >= '0' && str[*shunxu + i] <= '9'; i++)
        {
            count++;
        }
        // printf("count:%d", count);
        for (uint16_t i = 1; i <= count; i++)
        {
            num += ((str[*shunxu + i] - 48) * pow(10, count - i));
        }
        (*shunxu) += (count + 1);
        *tar = num;
        return 1;
    }
    return 0;
}

bool str_analyse(unsigned char *str)
{
    printf("str:%s\n", str);
    uint16_t str_length = 0; // 字符串的长度
    str_length = strlen((const char *)str);
    uint16_t shunxu = 0;  // 识别字符的顺序
    uint16_t tar_num = 0; // 字符后面的数字
    // OledShowString(20, 2, str, 1);
    while (shunxu < str_length)
    {
        if (str[shunxu] == 'l') // 机械臂向左转al数字
        {
            if (strnum_anlyse(str, &shunxu, &tar_num) == 1)
            {
                printf("arm_left(%d)\n", tar_num);
                Theta0 = tar_num;
                printf("Theta0:%f\r\n", Theta0);
            }
        }
        else if (str[shunxu] == 'r') // 机械臂向右转ar数字
        {
            if (strnum_anlyse(str, &shunxu, &tar_num) == 1)
            {
                printf("arm_right(%d)\n", tar_num);
                Theta0 = tar_num;
                printf("Theta0:%f\r\n", Theta0);
            }
        }
        else if (str[shunxu] == 'u') // 机械臂上升au数字
        {
            if (strnum_anlyse(str, &shunxu, &tar_num) == 1)
            {
                printf("arm_up(%d)\n", tar_num);
                Theta1 -= tar_num;
                printf("Theta1:%f\r\n", Theta1);
                P2_set_angle(Theta1);
            }
        }
        else if (str[shunxu] == 'd') // 机械臂下降ad数字
        {
            if (strnum_anlyse(str, &shunxu, &tar_num) == 1)
            {
                printf("arm_down(%d)\n", tar_num);
                Theta1 += tar_num;
                printf("Theta1:%f\r\n", Theta1);
                P2_set_angle(Theta1);
            }
        }
        else if (str[shunxu] == 'c') // 夹起
        {
            printf("arm_clip()\n");
            Theta4 = 45;
        }
        else if (str[shunxu] == 'r') // 松开
        {
            printf("arm_release()\n");
            Theta4 = 90;
        }
        else if (str[shunxu] == 'p')
        {
            OledShowString(20, 1, "PROGRAM MODE", 1); /* 屏幕第20列3行显示1行 */
        }
        else if (str[shunxu] == 'm')
        {
            OledShowString(20, 1, "MONITOR MODE", 1); /* 屏幕第20列3行显示1行 */
        }
        else
        {
            printf("a格式错误\n");
            return 0;
        }
    }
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

osSemaphoreId_t filled_id;

static void *ConTask(void *parame)
{
    (void)parame;
    printf("Con task start\r\n");
    OledShowString(20, 3, "Hello  World", 1); /* 屏幕第20列3行显示1行 */
    static IotGpioValue status = IOT_GPIO_VALUE0;
    unsigned char Rdata[50] = {0};
    //DHT11_Data_TypeDef DHT11_Data = {0};
    while (1)
    {
        // printf("con\r\n");
        if (IoTUartRead(HI_UART_IDX_2, Rdata, 50))
        {
            printf("Rdata:%s", Rdata);
            if (str_analyse(Rdata))
            {
                printf("done\r\n");
            }
            memset(Rdata, 0, 50);
        }
        osDelay(10);

        // if (DHT11_ReadData(&DHT11_Data))
        // {
        //     printf("\r\nread DHT11 success!\r\n\r\nhumi:%d.%d, temp:%d.%d\r\n",
        //                DHT11_Data.humi_int, DHT11_Data.humi_deci, DHT11_Data.temp_int, DHT11_Data.temp_deci);
        // }
        // else
        // {
        //     printf("Read DHT11 ERROR!\r\n");
        // }

        LED_Toggle();
    }
}

static void ConEntry(void)
{
    osThreadAttr_t attr;
    Connect_GpioInit();
    LED_GpioInit();
    OledInit();
    OledFillScreen(0);
    IoTI2cInit(AHT20_I2C_IDX, AHT20_BAUDRATE);
    //DHT11_Init();
    filled_id = osSemaphoreNew(BUFFER_SIZE, 0U, NULL);
    attr.name = "ConTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = CON_TASK_STACK_SIZE;
    attr.priority = 24;

    if (osThreadNew((osThreadFunc_t)ConTask, NULL, &attr) == NULL)
    {
        printf("[ConTask] Falied to create ConTask!\n");
    }
}

APP_FEATURE_INIT(ConEntry);