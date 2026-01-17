#include "my_uart.h"

int arr[8];
void Uart1GpioInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_0);
    // 设置GPIO0的管脚复用关系为UART1_TX Set the pin reuse relationship of GPIO0 to UART1_ TX
    hi_io_set_func(IOT_IO_NAME_GPIO_0, IOT_IO_FUNC_GPIO_0_UART1_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_1);
    // 设置GPIO1的管脚复用关系为UART1_RX Set the pin reuse relationship of GPIO1 to UART1_ RX
    hi_io_set_func(IOT_IO_NAME_GPIO_1, IOT_IO_FUNC_GPIO_1_UART1_RXD);
}

void Uart2GpioInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_11);
    // 设置GPIO0的管脚复用关系为UART1_TX Set the pin reuse relationship of GPIO0 to UART1_ TX
    hi_io_set_func(IOT_IO_NAME_GPIO_11, IOT_IO_FUNC_GPIO_11_UART2_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_12);
    // 设置GPIO1的管脚复用关系为UART1_RX Set the pin reuse relationship of GPIO1 to UART1_ RX
    hi_io_set_func(IOT_IO_NAME_GPIO_12, IOT_IO_FUNC_GPIO_12_UART2_RXD);
}

void Uart1Config(void)
{
    uint32_t ret;
    /* 初始化UART配置，波特率 9600，数据bit为8,停止位1，奇偶校验为NONE */
    /* Initialize UART configuration, baud rate is 9600, data bit is 8, stop bit is 1, parity is NONE */
    IotUartAttribute uart_attr = {
        .baudRate = 115200,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };
    ret = IoTUartInit(HI_UART_IDX_1, &uart_attr);
    if (ret != IOT_SUCCESS) {
        printf("Init Uart1 Falied Error No : %d\n", ret);
        // return;
    }
}

void Uart2Config(void)
{
    uint32_t ret;
    /* 初始化UART配置，波特率 9600，数据bit为8,停止位1，奇偶校验为NONE */
    /* Initialize UART configuration, baud rate is 9600, data bit is 8, stop bit is 1, parity is NONE */
    IotUartAttribute uart_attr = {
        .baudRate = 115200,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };
    ret = IoTUartInit(HI_UART_IDX_2, &uart_attr);
    if (ret != IOT_SUCCESS) {
        printf("Init Uart1 Falied Error No : %d\n", ret);
        // return;
    }
}

void func(int i, char str[], int index){

    char get_str[50], idx = 0;
    for(int j = i; str[j]; j ++ ){
        if(str[j] == 'c' && str[j-1] == ' ') break;
        if (isdigit(str[j]))
            get_str[idx++] = str[j];
    }
    arr[index] = atoi(get_str);
    memset(get_str, 0, sizeof get_str);
}

char* substr(const char *src, int m, int n)
{
    int len = n - m;

    char *dest = (char*)malloc(sizeof(char) * (len + 1));

    for (int i = m; i < n && (*(src + i) != '\0'); i++)
    {
        *dest = *(src + i);
        dest++;
    }

    *dest = '\0';

    return dest - len;
}

// void get_number(char str[]){
//     for(int i = 0; str[i]; i ++){
//         char* ss = substr(str, i, i + 7);
//         if(strcmp(ss, "AnchorA") == 0){
//             func(i, str, 2);
//         }else if(strcmp(ss, "AnchorB") == 0){
//             func(i, str, 3);
//         }else if(strcmp(ss, "AnchorC") == 0){
//             func(i, str, 4);
//         }else if(strcmp(ss, "AnchorD") == 0) {
//             func(i, str, 5);
//         }else if(strcmp(substr(str, i, i + 4), "Rtls")){
//             for(int k = i; str[k]; k ++) {
//                 if (str[k] == 'X')
//                     func(k, str, 0);
//                 if (str[k] == 'Y')
//                     func(k, str, 1);
//             }
//         }
//         free(ss);
//     }
// }

void get_number(char str[]){
    char s_str[10], idx = 0;
    for(int i = 0; str[i]; i ++){
        if(str[i] == 'R' && str[i + 2] == 'l' && str[i + 5] == 'X'){
            func(i, str, 0);
        }else if(str[i] == 'Y' && str[i + 2] == '='){
            func(i, str, 1);
        }else if(str[i] == 'A' && str[i + 2] == 'c' && str[i + 4] == 'o' && str[i + 6] == 'A'){
            func(i, str, 2);
        }else if(str[i] == 'A' && str[i + 2] == 'c' && str[i + 4] == 'o' && str[i + 6] == 'B'){
            func(i, str, 3);
        }else if(str[i] == 'A' && str[i + 2] == 'c' && str[i + 4] == 'o' && str[i + 6] == 'C'){
            func(i, str, 4);
        }else if(str[i] == 'A' && str[i + 2] == 'c' && str[i + 4] == 'o' && str[i + 6] == 'D'){
            func(i, str, 5);
        }
    }
}

void uart_get_main(char str[], E53ST1Data* data){
    // printf("uart_get_1\n");
    get_number(str);
    // for(int i = 0; i < 8; i ++)
    //     printf("arr[%d]: %d\n", i, arr[i]);
    data->X = arr[0];
    data->Y = arr[1];
    data->AnchorA = arr[2];
    data->AnchorB = arr[3];
    data->AnchorC = arr[4];
    data->AnchorD = arr[5];
    sleep(1);
}