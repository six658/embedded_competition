#include "pinctrl.h"
#include "soc_osal.h"
#include "uart.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "R60ABD1.h"
#define CONFIG_UART_TXD_PIN  15
#define CONFIG_UART_RXD_PIN  16



#define UART_TX_SIZE 11

static uint8_t g_app_uart_rx_buff[UART_BUFFER_SIZE] = { 0 };

static uart_buffer_config_t g_app_uart_buffer_config = {
    .rx_buffer = g_app_uart_rx_buff,
    .rx_buffer_size = UART_BUFFER_SIZE
};
static void app_uart_init_pin(void)
{   
    
    uapi_pin_set_mode(CONFIG_UART_TXD_PIN, PIN_MODE_1);
    uapi_pin_set_mode(CONFIG_UART_RXD_PIN, PIN_MODE_1);
}

static void app_uart_init_config(void)
{
    uart_attr_t attr = {
        .baud_rate = 115200,
        .data_bits = 3,
        .stop_bits = 1,
        .parity = 0
    };

    uart_pin_config_t pin_config = {
        .tx_pin = CONFIG_UART_TXD_PIN,
        .rx_pin = CONFIG_UART_RXD_PIN,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE
    };
    uapi_uart_deinit(UART_ID); 
    uapi_uart_init(UART_ID, &pin_config, &attr, NULL, &g_app_uart_buffer_config);
}

void Usart1_init(void)
{
 app_uart_init_pin();
 app_uart_init_config();
}

void ring_buffer_reset(ring_buffer_t *rb)
{
    rb->head = rb->tail = 0;
}

int ring_buffer_write(ring_buffer_t *rb, const uint8_t *data, size_t len) {
    for (size_t i = 0; i < len; i++) {
        uint16_t next = (rb->head + 1) % UART_BUFFER_SIZE;
        if (next == rb->tail) {
            return -1; // Buffer full
        }
        rb->buffer[rb->head] = data[i];
        rb->head = next;
    }
    return 0;
}

int ring_buffer_read(ring_buffer_t *rb, uint8_t *out) {
    if (rb->tail == rb->head) {
        return -1; // Buffer empty
    }

    *out = rb->buffer[rb->tail];
    rb->tail = (rb->tail + 1) % UART_BUFFER_SIZE;
    return 0;
}


int parse_frame_from_ring_buffer(ring_buffer_t *rb, uint8_t *frame, uint16_t *frame_len, frame_parser_t *parser)
{
    uint8_t byte;
    
    while (ring_buffer_read(rb, &byte) == 0) {
        switch (parser->state) {
            case FIND_HEADER_1:
          
                if (byte == 0x53) {
                    parser->state = FIND_HEADER_2;
                    parser->frame_index = 0;
                    parser->frame_buffer[parser->frame_index++] = byte;
                }
                break;

            case FIND_HEADER_2:
           
                if (byte == 0x59) {
                    parser->frame_buffer[parser->frame_index++] = byte;
                    parser->state = READ_CONTROL;
                } else {
                    parser->state = FIND_HEADER_1;
                }
                break;

            case READ_CONTROL:
          
                parser->frame_buffer[parser->frame_index++] = byte;
                parser->state = READ_COMMAND;
                break;

            case READ_COMMAND:
            
                parser->frame_buffer[parser->frame_index++] = byte;
                parser->state = READ_LENGTH_HIGH;
                break;

            case READ_LENGTH_HIGH:
         
                parser->frame_buffer[parser->frame_index++] = byte;
                parser->state = READ_LENGTH_LOW;
                break;

            case READ_LENGTH_LOW:
          
                parser->frame_buffer[parser->frame_index++] = byte;
                parser->data_length = (parser->frame_buffer[4] << 8) | parser->frame_buffer[5];
                if (parser->data_length > 15) {
                 
                    parser->state = FIND_HEADER_1;
                    break;
                }
                parser->state = READ_DATA;
                break;

            case READ_DATA:
          
                parser->frame_buffer[parser->frame_index++] = byte;
                if (parser->frame_index >= 6 + parser->data_length) {
                    parser->state = READ_CHECKSUM;
                }
                break;

            case READ_CHECKSUM:
            
                parser->frame_buffer[parser->frame_index++] = byte;
                parser->state = READ_TAIL_1;
                break;

            case READ_TAIL_1:
           
                if (byte == 0x54) {
                    parser->frame_buffer[parser->frame_index++] = byte;
                    parser->state = READ_TAIL_2;
                } else {
                    parser->state = FIND_HEADER_1;
                }
                break;

            case READ_TAIL_2:
           
                if (byte == 0x43) {
                    parser->frame_buffer[parser->frame_index++] = byte;
                    memcpy(frame, parser->frame_buffer, parser->frame_index);
                    *frame_len = parser->frame_index;
                    parser->state = FIND_HEADER_1;
                    return 0; // 成功解析一帧
                } else {
                    parser->state = FIND_HEADER_1;
                }
                break;
        }
    }

    return -1; // 没有完整帧
}


int ParseRadarFrame(const uint8_t *buffer, uint16_t length, radar_data_t *output)
{
    if (length < 10) {
        osal_printk("Invalid frame length: %d bytes\n", length);
        return -1;
    }

    // Check header
    if (buffer[0] != 0x53 || buffer[1] != 0x59) {
        osal_printk("Invalid frame header: %02X %02X\n", buffer[0], buffer[1]);
        return -1;
    }

    // Check tail
    if (buffer[length - 2] != 0x54 || buffer[length - 1] != 0x43) {
        osal_printk("Invalid frame tail: %02X %02X\n",
                    buffer[length - 2], buffer[length - 1]);
        return -1;
    }

    // 提取 data_length（第 5、6 字节）
    uint16_t data_length = (buffer[4] << 8) | buffer[5];

    if (data_length > 15) {
        osal_printk("Data length too long: %d bytes\n", data_length);
        return -1;
    }

    // 校验帧总长度是否合法（帧头+控制+命令+长度+数据+校验和+帧尾）
    if (length != 6 + data_length + 1 + 2) { // 6(header+cmd+len) + data + 1(checksum) + 2(tail)
        osal_printk("Frame length mismatch: expected %d, got %d\n", 6 + data_length + 3, length);
        return -1;
    }

    // 计算校验和（前 6 + data_length 字节）
    uint8_t checksum = 0;
    for (int i = 0; i < 6 + data_length; i++) {
        checksum += buffer[i];
    }

    if (checksum != buffer[6 + data_length]) {
        osal_printk("Checksum mismatch: calculated 0x%02X, got 0x%02X\n",
                    checksum, buffer[6 + data_length]);
        return -1;
    }

    // 解析数据部分
    output->valid = 1;
    uint8_t control = buffer[2];
    uint8_t command = buffer[3];
    switch (control)
    {
    case Hr_control:
        if(command== 0x02&&data_length>=1){ output->heart_data = buffer[6];}
        break;
    case Br_control:
        if(command== 0x02&&data_length>=1){ output->breathing_data = buffer[6];}
        break;
    case Sleep_control:
        if(command== 0x01&&data_length>=1){ output->Real_time_data._Bed = buffer[6];}
    case Body_control:
        if(command== 0x01&&data_length>=1){ output-> Body_data= buffer[6];}
        break;
    default: output->valid = 0;//丢弃不想要的帧
        break;
    }
   

    return 0;
}



void vMode_Function(Radar_mode valun)
{   
    uint8_t Function_Sleepmode[UART_TX_SIZE] = {0x53,0x59,0x84,0x0f,0x00,0x01,0x01,0x41,0x54,0x43};
    uint8_t Function_real_time[UART_TX_SIZE] = {0x53,0x59,0x84,0x0f,0x00,0x01,0x00,0x40,0x54,0x43};
    if(valun==real_time)
    {
        uapi_uart_write(1, Function_real_time, UART_TX_SIZE, 0);
    }
    else 
    {
         uapi_uart_write(1, Function_Sleepmode, UART_TX_SIZE, 0);
    }
   osal_mdelay(50);
}

void vBody_Function(switch_ valun)
{   
    uint8_t Function_open[UART_TX_SIZE] = {0x53,0x59,0x80,0x00,0x00,0x01,0x01,0x2E,0x54,0x43};
    uint8_t Function_off[UART_TX_SIZE] =  {0x53,0x59,0x80,0x00,0x00,0x01,0x00,0x2D,0x54,0x43};
    if(valun==_open)
    {
        uapi_uart_write(1, Function_open, UART_TX_SIZE, 0);
    }
    else 
    {
         uapi_uart_write(1, Function_off, UART_TX_SIZE, 0);
    }
   osal_mdelay(50);
}

void vHr_Function(switch_ valun)
{   
    uint8_t Function_open[UART_TX_SIZE] = {0x53,0x59,0x85,0x00,0x00,0x01,0x01,0x33,0x54,0x43};
    uint8_t Function_off[UART_TX_SIZE] =  {0x53,0x59,0x85,0x00,0x00,0x01,0x00,0x32,0x54,0x43};
    if(valun==_open)
    {
        uapi_uart_write(1, Function_open, UART_TX_SIZE, 0);
    }
    else 
    {
         uapi_uart_write(1, Function_off, UART_TX_SIZE, 0);
    }
   osal_mdelay(50);
}

void vBreathe_Function(switch_ valun)//呼吸功能
{   
    uint8_t Function_open[UART_TX_SIZE] = {0x53,0x59,0x81,0x00,0x00,0x01,0x01,0x2F,0x54,0x43};
    uint8_t Function_off[UART_TX_SIZE] =  {0x53,0x59,0x81,0x00,0x00,0x01,0x00,0x2E,0x54,0x43};
    if(valun==_open)
    {
        uapi_uart_write(1, Function_open, UART_TX_SIZE, 0);
    }
    else 
    {
         uapi_uart_write(1, Function_off, UART_TX_SIZE, 0);
    }
   osal_mdelay(50);
}

void vSleep_Function(switch_ valun)//睡眠监测功能
{   
    uint8_t Function_open[UART_TX_SIZE] = {0x53,0x59,0x84,0x00,0x00,0x01,0x01,0x32,0x54,0x43};
    uint8_t Function_off[UART_TX_SIZE] =  {0x53,0x59,0x84,0x00,0x00,0x01,0x00,0x31,0x54,0x43};
    if(valun==_open)
    {
        uapi_uart_write(1, Function_open, UART_TX_SIZE, 0);
    }
    else 
    {
         uapi_uart_write(1, Function_off, UART_TX_SIZE, 0);
    }
   osal_mdelay(50);
}

void R60ABD_RST(void)//模组复位
{   
    uint8_t Function_open[UART_TX_SIZE] = {0x53,0x59,0x01,0x02,0x00,0x01,0x0f,0xbf,0x54,0x43};
    uapi_uart_write(1, Function_open, UART_TX_SIZE, 0);
    osal_mdelay(1000);
}