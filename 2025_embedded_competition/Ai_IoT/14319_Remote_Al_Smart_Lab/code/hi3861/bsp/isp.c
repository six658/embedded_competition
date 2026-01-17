#include "isp.h"

#define RX_BUF_SIZE         1024    /* 环形缓冲区大小 */

//串口初始化
void uart1_init(uint32_t buad)
{
    hi_uart_attribute uart_attr;

    hi_io_set_pull(UART1_TX_PIN, HI_IO_PULL_UP);                // 设置GPIO上拉
    hi_io_set_func(UART1_TX_PIN, UART1_TX_GPIO_FUN);            // 设置IO为串口功能
    hi_gpio_set_dir(UART1_TX_PIN, HI_GPIO_DIR_OUT);             // 设置GPIO为输出模式// gpio 0 tx------stm32 rx  a10

    hi_io_set_pull(UART1_RX_PIN, HI_IO_PULL_NONE);                // 设置GPIO浮空
    hi_io_set_func(UART1_RX_PIN, UART1_RX_GPIO_FUN);            // 设置IO为串口功能
    hi_gpio_set_dir(UART1_RX_PIN, HI_GPIO_DIR_IN);             // 设置GPIO为输入模式//  gpio 5 rx------stm32 tx  a9

    uart_attr.baud_rate=buad;
    uart_attr.data_bits=HI_UART_DATA_BIT_8;
    uart_attr.stop_bits=HI_UART_STOP_BIT_1;
    uart_attr.parity=HI_UART_PARITY_EVEN;
    hi_uart_init(HI_UART_IDX_1,&uart_attr,NULL);
}

//串口发送数据
uint32_t uart1_send_data(uint8_t *dat,uint8_t len)
{
    return hi_uart_write(HI_UART_IDX_1,dat,len);
}

//串口读取数据
uint32_t uart1_read_data(uint8_t *dat,uint8_t len)
{
    // memset(dat, 0, RX_BUF_SIZE);
    return hi_uart_read(HI_UART_IDX_1,dat,len);
}

void isp_init(void)
{
    // hi_gpio_init(); 
    hi_io_set_pull(STM32_BOOT0_PIN, HI_IO_PULL_UP);                  // 设置GPIO上拉
    hi_io_set_func(STM32_BOOT0_PIN, HI_IO_FUNC_GPIO_6_GPIO);                      // 设置IO为GPIO功能
    hi_gpio_set_dir(STM32_BOOT0_PIN, HI_GPIO_DIR_OUT);                 // 设置GPIO为输出模式                                        // GPIO初始化
    hi_io_set_pull(STM32_RESET_PIN, HI_IO_PULL_UP);                  // 设置GPIO上拉
    hi_io_set_func(STM32_RESET_PIN, HI_IO_FUNC_GPIO_7_GPIO);                      // 设置IO为GPIO功能
    hi_gpio_set_dir(STM32_RESET_PIN, HI_GPIO_DIR_OUT);                 // 设置GPIO为输出模式
    
    hi_gpio_set_ouput_val(STM32_BOOT0_PIN, 0); // BOOT0 = 1                //6
    hi_gpio_set_ouput_val(STM32_RESET_PIN, 1); // RESET = 0           //7
    
}
void isp_enter(void)
{
    hi_gpio_set_ouput_val(STM32_BOOT0_PIN, 1); // BOOT0 = 1
    hi_gpio_set_ouput_val(STM32_RESET_PIN, 0); // RESET = 0
    usleep(100*1000);
    hi_gpio_set_ouput_val(STM32_RESET_PIN, 1); // RESET = 1
    usleep(100*1000);
}

void isp_finish(void)
{
    hi_gpio_set_ouput_val(STM32_BOOT0_PIN, 0); // BOOT0 = 0
    hi_gpio_set_ouput_val(STM32_RESET_PIN, 0); // RESET = 0
    usleep(100*1000);
    hi_gpio_set_ouput_val(STM32_RESET_PIN, 1); // RESET = 1
    usleep(100*1000);
}



int waitACK(uint8_t *buffer, size_t size) {
    // 清空缓冲区
    // 使用 memset 函数将 buffer 指向的内存区域的前 RX_BUF_SIZE 字节设置为 0
    memset(buffer, 0, RX_BUF_SIZE);
    usleep(10);
    // 接收数据
    // 调用 uart1_read_data 函数从指定的 uart_num 串口读取数据到 buffer 中
    // 读取的数据长度为 size，等待时间为 ticks_to_wait
    // 返回值 received 表示实际读取到的数据字节数
    int received = hi_uart_read(HI_UART_IDX_1,buffer,size);
    // 检查是否收到 ACK
    for (int i = 0; i < received; i++) {
        if (buffer[i] == 0x79) {
            printf("UART:ACK received: 0x79\n");
            return 1; // 找到 0x79，返回 1 表示成功
        }
    }

    printf("UART:Failed to receive ACK\n");
    return 0; // 没有找到 0x79，返回 0 表示失败
}


// 函数声明：stm32isp_sync
// 功能：用于与STM32设备进行同步操作
void stm32isp_sync(void) {
    // 定义一个发送数据数组，包含一个字节0x7f
    printf("UART:begin to sync\n");
    uint8_t tx_data[]={0x7f};
    // 定义一个接收数据数组，大小为RX_BUF_SIZE，并初始化为0
    uint8_t rx_data[RX_BUF_SIZE]={0};
    // 调用uart1_send_data函数发送数据，参数为USART_UX（串口编号）、tx_data（发送数据数组）和sizeof(tx_data)（数据大小）
    // 返回值sent表示实际发送的字节数
    int sent = uart1_send_data(tx_data, sizeof(tx_data));
    // 判断发送是否成功
    if (sent > 0) {
        // 如果发送成功，使用printf打印日志，显示发送的字节数
        printf("UART:Sent %d bytes\n", sent);
    } else {
        // 如果发送失败，使用printf打印错误日志
        printf("UART:Failed to send data\n");
    }
    // 调用waitACK函数等待接收ACK（应答信号），参数为USART_UX（串口编号）、rx_data（接收数据数组）、RX_BUF_SIZE（接收缓冲区大小）和100（超时时间）
    // 返回值为布尔类型，表示是否成功接收到ACK
    if(waitACK(rx_data, RX_BUF_SIZE)){
        // 如果成功接收到ACK，使用printf打印日志，显示同步成功
        printf("UART:sync success\n");
    }
    // 调用 usleep(100*1000);函数延时10毫秒
    usleep(10*1000);
}

// 函数声明：stm32isp_erase_all
// 功能：通过UART接口对STM32芯片进行整体擦除操作
void stm32isp_erase_all(void) {
    printf("UART:begin to erase all\n");
    // 定义接收数据缓冲区，大小为RX_BUF_SIZE，并初始化为0
    uint8_t rx_data[RX_BUF_SIZE]={0};
    // 定义发送数据缓冲区，并初始化为0x43
    uint8_t tx_data[]={0x43};
    // 通过USART_UX接口发送数据tx_data，数据大小为sizeof(tx_data)
    uart1_send_data(tx_data, sizeof(tx_data));
    // 修改发送数据为0xbc
    tx_data[0] = 0xbc;
    // 再次通过USART_UX接口发送数据tx_data，数据大小为sizeof(tx_data)
    uart1_send_data(tx_data, sizeof(tx_data));
    // 等待ACK（应答信号），超时时间为100ms
    waitACK(rx_data, RX_BUF_SIZE);
    // 修改发送数据为0xff
    tx_data[0] = 0xff;
    // 通过USART_UX接口发送数据tx_data，数据大小为sizeof(tx_data)
    uart1_send_data(tx_data, sizeof(tx_data));
    // 修改发送数据为0x00
    tx_data[0] = 0x00;
    // 通过USART_UX接口发送数据tx_data，数据大小为sizeof(tx_data)
    uart1_send_data(tx_data, sizeof(tx_data));
    // 再次等待ACK（应答信号），超时时间为100ms
    if(waitACK(rx_data, RX_BUF_SIZE)){
        // 如果接收到ACK，则打印"Erase all success"日志信息
        printf("UART:Erase all success");
    }
    else{
        // 如果没有接收到ACK，则打印"Erase all failed"日志信息
        printf("UART:Erase all failed\n");
    }
    // 延时100毫秒
    usleep(100*1000);
}
unsigned char checksum(const unsigned char *data, int len) {
    unsigned char cs = 0;
    for (int i = 0; i < len; i++) {
        cs ^= data[i];
    }
    return cs;
}

int stm32isp_write_block(unsigned char *data, unsigned int addr, int len) {
    printf("UART:begin to write block\n");
    unsigned char temp[4];
    unsigned char len1;
    uint8_t rx_data[RX_BUF_SIZE]={0};
    temp[0] = ((addr >> 24) & 0xff);
    temp[1] = ((addr >> 16) & 0xff);
    temp[2] = ((addr >> 8) & 0xff);
    temp[3] = ((addr) & 0xff);
    uint8_t tx_data[]={0x31};
    uart1_send_data(tx_data, sizeof(tx_data)); //0x31
    tx_data[0]=0xce;
    uart1_send_data(tx_data, sizeof(tx_data));//0xce
    waitACK(rx_data, RX_BUF_SIZE); //ACK
    tx_data[0]=temp[0];
    uart1_send_data(tx_data, sizeof(tx_data));//地址4字节
    tx_data[0]=temp[1];
    uart1_send_data(tx_data, sizeof(tx_data));
    tx_data[0]=temp[2];
    uart1_send_data(tx_data, sizeof(tx_data));
    tx_data[0]=temp[3];
    uart1_send_data(tx_data, sizeof(tx_data));
    tx_data[0]=checksum(temp, 4);
    uart1_send_data(tx_data, sizeof(tx_data));
    waitACK(rx_data, RX_BUF_SIZE);//ACK
    len1 = (unsigned char)(len - 1);
    tx_data[0]=len1;
    uart1_send_data(tx_data, sizeof(tx_data));//COUNT
    for (int i = 0; i < len; i++) {
        tx_data[0]=data[i];
        uart1_send_data(tx_data, sizeof(tx_data));//data
    }
    tx_data[0]=len1 ^ checksum(data, len);
    uart1_send_data(tx_data, sizeof(tx_data));//checksum
    if(waitACK(rx_data, RX_BUF_SIZE)){
        // 如果接收到ACK
        printf("UART:Write block success\n");
        // vTaskDelay(pdMS_TO_TICKS(8));
        return 1;
    }
    else{
        // 如果没有接收到ACK，则打印"Write block failed"日志信息
        printf("UART:Write block failed\n");
        return 0;
    }
}

void stm32isp_read_block( unsigned char *data, unsigned int addr, int len)
{
    printf("UART:begin to read block\n");
    unsigned char temp[4];
    unsigned char len1;
    uint8_t rx_data[RX_BUF_SIZE]={0};
    temp[0] = ((addr >> 24) & 0xff);
    temp[1] = ((addr >> 16) & 0xff);
    temp[2] = ((addr >> 8) & 0xff);
    temp[3] = ((addr) & 0xff);
    uint8_t tx_data[]={0x11};
    uart1_send_data(tx_data, sizeof(tx_data)); //0x11
    tx_data[0]=0xEE;
    uart1_send_data(tx_data, sizeof(tx_data));//0xEE
    waitACK(rx_data, RX_BUF_SIZE); //ACK
    tx_data[0]=temp[0];
    uart1_send_data(tx_data, sizeof(tx_data));//地址4字节
    tx_data[0]=temp[1];
    uart1_send_data(tx_data, sizeof(tx_data));
    tx_data[0]=temp[2];
    uart1_send_data(tx_data, sizeof(tx_data));
    tx_data[0]=temp[3];
    uart1_send_data(tx_data, sizeof(tx_data));
    tx_data[0]=checksum(temp, 4);
    uart1_send_data(tx_data, sizeof(tx_data));
    waitACK(rx_data, RX_BUF_SIZE);//ACK
    len1 = (unsigned char)(len - 1);
    tx_data[0]=len1;
    uart1_send_data(tx_data, sizeof(tx_data));//COUNT
    tx_data[0]=~len1;
    uart1_send_data(tx_data, sizeof(tx_data));//按位取反COUNT
    // waitACK(rx_data, RX_BUF_SIZE);//ACK
    int read_len = uart1_read_data(data, len);
    if (read_len == 0) {
        printf("UART:Failed to read %d bytes\n", len);
    } else {
        printf("UART:Received %d bytes successfully\n", len);
        for (int i = 0; i < len; i++) {
            printf("UART:Byte %d: 0x%02X\n", i, data[i]);
        }
    }
    
}

int stm32isp_write_bin(unsigned char *bin_data,int bin_data_size) {
    unsigned char buf[256];
    int  offset = 0;

    while (offset < bin_data_size) {
        int len = (bin_data_size - offset) > 256 ? 256 : (bin_data_size - offset);
        memcpy(buf, &bin_data[offset], len);

        printf("writing data %5d\n", offset);
        if (!stm32isp_write_block(buf, 0x08000000 + offset, len)) {
            printf("uart:Failed to write block at offset %d\n", offset);
            return 0;
        }

        offset += len;
    }

    return 1;
}