/*
 * @Author: lpfwind 1402817215@qq.com
 * @Date: 2023-07-13 21:09:22
 * @LastEditors: lpfwind 1402817215@qq.com
 * @LastEditTime: 2023-07-14 20:49:54
 * @FilePath: /hoperun_hm_delay/applications/sample/wifi-iot/app/iothardware/connect.c
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#include "connect.h"
#include "esp.h"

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
    if(!ret)
    {
        printf("HI_UART_IDX_2 fail\r\n");
    }
}

osSemaphoreId_t con_id;
extern unsigned char temp_str[5];
extern uint16_t temp_num;

void str_handle(unsigned char *str, uint16_t num)
{
    unsigned char st[3];
    sprintf((char*)st, "%d", num);
    strcat((char *)str, (char *)st);
}

void *ConTask(void *parame)
{
    (void)parame;
    printf("Con task start\r\n");
    static unsigned char Rdata[10] = {0};
    while (1)
    {
        // printf("con\r\n");
        // osSemaphoreAcquire(con_id, osWaitForever);
        IoTUartWrite(HI_UART_IDX_2, "board1", strlen("board1") + 1);

        if (IoTUartRead(HI_UART_IDX_2, Rdata, 10))
        {
            printf("Rdata:%s", Rdata);
            memset(Rdata, 0, 10);
        }
        str_handle(temp_str, temp_num);
        osDelay(3);
        // IoTUartWrite(HI_UART_IDX_2, temp_str, strlen(temp_str) + 1);
    }
}

// static void ConEntry(void)
// {
//     osThreadAttr_t attr;
//     Connect_GpioInit();

//     con_id = osSemaphoreNew(BUFFER_SIZE, 0, NULL);
//     attr.name = "ConTask";
//     attr.attr_bits = 0U;
//     attr.cb_mem = NULL;
//     attr.cb_size = 0U;
//     attr.stack_mem = NULL;
//     attr.stack_size = CON_TASK_STACK_SIZE;
//     attr.priority = 24;
//     if (osThreadNew((osThreadFunc_t)ConTask, NULL, &attr) == NULL)
//     {
//         printf("[ConTask] Falied to create ConTask!\n");
//     }
// }

// //APP_FEATURE_INIT(ConEntry);
// SYS_RUN(ConEntry);
