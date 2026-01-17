#include "my_device.h"

void my_gpio_init(pin_t gpio)
{
    uapi_pin_set_mode(gpio, HAL_PIO_FUNC_GPIO);

    uapi_gpio_set_dir(gpio, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(gpio, GPIO_LEVEL_LOW);
}

gpio_level_t my_io_readval(pin_t gpio)
{
    return uapi_gpio_get_output_val(gpio);
}

void my_io_setval(pin_t gpio, gpio_level_t level)
{
    uapi_gpio_set_val(gpio, level);
}
//uart部分

void uart_gpio_init(uint16_t uart_bus,uint16_t uart_tx,uint16_t uart_rx )
{
    if(uart_bus==1||uart_bus==0){
        uapi_pin_set_mode(uart_tx, PIN_MODE_1);
        uapi_pin_set_mode(uart_rx, PIN_MODE_1);
    }
    else if(uart_bus==2){
        uapi_pin_set_mode(uart_tx, PIN_MODE_2);
        uapi_pin_set_mode(uart_rx, PIN_MODE_2);
    }
}
// 初始化 UART 配置
void uart_init_config(uint16_t uart_bus,uint16_t uart_tx,uint16_t uart_rx,uart_buffer_config_t* buff_config)
{
    // 定义一个 uart_attr_t 类型的结构体变量 attr，用于存储 UART 的属性
    uart_attr_t attr = {
        .baud_rate = 115200, .data_bits = UART_DATA_BIT_8, .stop_bits = UART_STOP_BIT_1, .parity = UART_PARITY_NONE};

    uart_pin_config_t pin_config = {.tx_pin = uart_tx, .rx_pin = uart_rx, .cts_pin = PIN_NONE, .rts_pin = PIN_NONE};
    uapi_uart_deinit(uart_bus);
    int ret = uapi_uart_init(uart_bus, &pin_config, &attr, NULL, buff_config);
    if (ret != 0) {
        printf("uart init failed ret = %02x\n", ret);
    }
}

void build_message(const ControlState *state, char *output, size_t max_len) {

    snprintf(output, max_len, "%cfF:%c,wF:%c,sF:%c,swF:%c,r:%s,g:%s,b:%s,over",
        state->id[0],               // ID
        state->fanFlag[0],          // fanFlag
        state->waterFlag[0],        // waterFlag
        state->sunFlag[0],          // sunFlag
        state->switchFlag[0],       // switchFlag
        state->colorNum[0],         // r
        state->colorNum[1],         // g
        state->colorNum[2]          // b
    );
    osal_printk("build_message:::%s",output);
}
// 打印设备控制状态
void print_control_state(const ControlState *state) {
    if (state) {
        osal_printk("Control State - ID: %s\n", state->id);
        osal_printk("  Fan Flag: %s\n", state->fanFlag);
        osal_printk("  Water Flag: %s\n", state->waterFlag);
        osal_printk("  Sun Flag: %s\n", state->sunFlag);
        osal_printk("  Switch Flag: %s\n", state->switchFlag);
        osal_printk("  RGB Color: %s, %s, %s\n", 
                   state->colorNum[0], state->colorNum[1], state->colorNum[2]);
    }
}
/*
// 辅助函数：解析布尔值
static void parse_bool_field(char **ptr, char *dest) {
    // 跳过空格和冒号
    while (**ptr && (isspace((unsigned char)**ptr) || **ptr == ':' || **ptr == ',' || **ptr == '}')) {
        (*ptr)++;
    }
    
    if (strncmp(*ptr, "true", 4) == 0) {
        dest[0] = '1';
        dest[1] = '\0'; // 添加终止符
        *ptr += 4;
    } else if (strncmp(*ptr, "false", 5) == 0) {
        dest[0] = '0';
        dest[1] = '\0'; // 添加终止符
        *ptr += 5;
    }
}

// 辅助函数：提取字符串值
static void extract_string_value(char **ptr, char *dest, size_t dest_size) {
    // 跳过空格、冒号和引号
    while (**ptr && (isspace((unsigned char)**ptr) || **ptr == ':' || **ptr == '"' || **ptr == ',' || **ptr == '}')) {
        (*ptr)++;
    }
    
    char *start = *ptr;
    while (**ptr && !isspace((unsigned char)**ptr) && **ptr != ',' && **ptr != '}') {
        (*ptr)++;
    }
    
    size_t len = *ptr - start;
    if (len > 0) {
        len = (len < dest_size - 1) ? len : dest_size - 1;
        memcpy(dest, start, len);
        dest[len] = '\0';
    } else {
        dest[0] = '\0';
    }
}
// 主解析函数（改进版本）
void parse_control_message(ControlState* state, const char *msg) {
    if (!state || !msg) return;
    
    // 不再整体清零，仅在首次使用时初始化
    static int initialized = 0;
    if (!initialized) {
        memset(state, 0, sizeof(ControlState));
        initialized = 1;
    }
    
    char *ptr = (char *)strstr(msg, "\"paras\":");
    if (!ptr) return;
    ptr += 8; // 移动到paras对象开始处

    // 顺序无关的字段解析
    const char *fields[] = {
        "\"gather\"", "\"open_fan\"", "\"open_water\"", 
        "\"open_led\"", "\"led_red\"", "\"led_blue\"", 
        "\"led_green\"", "\"id\"", NULL
    };
    
    for (int i = 0; fields[i]; i++) {
        char *field = strstr(ptr, fields[i]);
        if (!field) continue;
        
        field += strlen(fields[i]); // 移动到字段值位置
        
        if (strcmp(fields[i], "\"gather\"") == 0) {
            parse_bool_field(&field, state->switchFlag);
        } 
        else if (strcmp(fields[i], "\"open_fan\"") == 0) {
            parse_bool_field(&field, state->fanFlag);
        }
        else if (strcmp(fields[i], "\"open_water\"") == 0) {
            parse_bool_field(&field, state->waterFlag);
        }
        else if (strcmp(fields[i], "\"open_led\"") == 0) {
            parse_bool_field(&field, state->sunFlag);
        }
        else if (strcmp(fields[i], "\"led_red\"") == 0) {
            extract_string_value(&field, state->colorNum[0], sizeof(state->colorNum[0]));
        }
        else if (strcmp(fields[i], "\"led_blue\"") == 0) {
            extract_string_value(&field, state->colorNum[1], sizeof(state->colorNum[1]));
        }
        else if (strcmp(fields[i], "\"led_green\"") == 0) {
            extract_string_value(&field, state->colorNum[2], sizeof(state->colorNum[2]));
        }
        else if (strcmp(fields[i], "\"id\"") == 0) {
            extract_string_value(&field, state->id, sizeof(state->id));
        }
    }
}

*/

// 改进parse_control_message函数以处理JSON格式
#include <stdlib.h> // 添加这个头文件以使用strtol

void parse_control_message(ControlState *state, const char *message) {
    // 更健壮的JSON解析实现
    const char *ptr = message;
    char *endptr = NULL;
    long temp_value;
    
    // 提取gather字段
    ptr = strstr(ptr, "\"gather\":");
    if (ptr) {
        ptr += strlen("\"gather\":");
        state->switchFlag[0] = (strncmp(ptr, "true", 4) == 0) ? '1' : '0';
    }
    
    // 提取open_fan字段
    ptr = strstr(message, "\"open_fan\":");
    if (ptr) {
        ptr += strlen("\"open_fan\":");
        state->fanFlag[0] = (strncmp(ptr, "true", 4) == 0) ? '1' : '0';
    }
    
    // 提取open_water字段
    ptr = strstr(message, "\"open_water\":");
    if (ptr) {
        ptr += strlen("\"open_water\":");
        state->waterFlag[0] = (strncmp(ptr, "true", 4) == 0) ? '1' : '0';
    }
    
    // 提取open_led字段
    ptr = strstr(message, "\"open_led\":");
    if (ptr) {
        ptr += strlen("\"open_led\":");
        state->sunFlag[0] = (strncmp(ptr, "true", 4) == 0) ? '1' : '0';
    }
    
    // 提取LED颜色值 - 更安全的解析方式
    ptr = strstr(message, "\"led_red\":");
    if (ptr) {
        ptr += strlen("\"led_red\":");
        temp_value = strtol(ptr, &endptr, 10);
        snprintf(state->colorNum[0], sizeof(state->colorNum[0]), "%ld", temp_value);
    }
    
    ptr = strstr(message, "\"led_green\":");
    if (ptr) {
        ptr += strlen("\"led_green\":");
        temp_value = strtol(ptr, &endptr, 10);
        snprintf(state->colorNum[1], sizeof(state->colorNum[1]), "%ld", temp_value);
    }
    
    ptr = strstr(message, "\"led_blue\":");
    if (ptr) {
        ptr += strlen("\"led_blue\":");
        temp_value = strtol(ptr, &endptr, 10);
        snprintf(state->colorNum[2], sizeof(state->colorNum[2]), "%ld", temp_value);
    }
    
    // 提取ID - 修复问题
    ptr = strstr(message, "\"id\":");
    if (ptr) {
        ptr += strlen("\"id\":");
        
        // 跳过可能的空格和引号
        while (*ptr == ' ' || *ptr == '\"') ptr++;
        
        // 转换为整数
        temp_value = strtol(ptr, &endptr, 10);
        
        // 检查转换是否有效
        if (endptr != ptr) {
            osal_printk("Parsed id: %ld\r\n", temp_value);
            // 存储为字符串，保留两位数字
            snprintf(state->id, sizeof(state->id), "%01ld", temp_value);
        } else {
            osal_printk("Failed to parse id: %s\r\n", ptr);
        }
    }
}
// 辅助函数：智能更新设备数据
void update_device_data(SensorData *device, const SensorData *new_data) {
    // 只更新实际有值的字段
    if (strlen(new_data->humidity) > 0) 
        strcpy(device->humidity, new_data->humidity);
    if (strlen(new_data->temperature) > 0) 
        strcpy(device->temperature, new_data->temperature);
    if (strlen(new_data->ligBuffer) > 0) 
        strcpy(device->ligBuffer, new_data->ligBuffer);
    if (strlen(new_data->soilHum) > 0) 
        strcpy(device->soilHum, new_data->soilHum);
    if (strlen(new_data->uv) > 0) 
        strcpy(device->uv, new_data->uv);
    if (strlen(new_data->rain) > 0) 
        strcpy(device->rain, new_data->rain);
    if (strlen(new_data->co2) > 0) 
        strcpy(device->co2, new_data->co2);
}
//更新设备状态

void update_con_data(ControlState *con, const ControlState *new_data) {
    // 只更新实际有值的字段
    if (strlen(new_data->id) > 0) 
        strcpy(con->id, new_data->id);
    if (strlen(new_data->fanFlag) > 0) 
        strcpy(con->fanFlag, new_data->fanFlag);
    if (strlen(new_data->waterFlag) > 0) 
        strcpy(con->waterFlag, new_data->waterFlag);
    if (strlen(new_data->sunFlag) > 0) 
        strcpy(con->sunFlag, new_data->sunFlag);
    if (strlen(new_data->switchFlag) > 0) 
        strcpy(con->switchFlag, new_data->switchFlag);
    if (strlen(new_data->colorNum[0]) > 0) 
        strcpy(con->colorNum[0], new_data->colorNum[0]);
    if (strlen(new_data->colorNum[1]) > 0) 
        strcpy(con->colorNum[1], new_data->colorNum[1]);
    if (strlen(new_data->colorNum[2]) > 0) 
        strcpy(con->colorNum[2], new_data->colorNum[2]);
}
void print_sensor_data(const SensorData *data) {
    if (data == NULL) {
        printf("Error: NULL SensorData pointer\r\n");
        return;
    }
    
    printf("Sensor Data (ID=%d):\r\n", data->id);
    printf("  - Light:      %s\r\n", data->ligBuffer);
    printf("  - Humidity:   %s%%\r\n", data->humidity);
    printf("  - Temperature: %s°C\r\n", data->temperature);
    printf("  - Soil Humidity: %s%%\r\n", data->soilHum);
    printf("  - UV:         %s\r\n", data->uv);
    printf("  - Rain:       %s\r\n", data->rain);
    printf("  - CO2:        %s ppm\r\n", data->co2);
}
/**
 * 发送指令并等待响应（简化版，不依赖系统时间）
 * @param req 要发送的指令
 * @param req_len 指令长度
 * @param response 用于存储响应的缓冲区
 * @param max_response_len 响应缓冲区最大长度
 * @param max_attempts 最大尝试次数
 * @return 成功返回读取的字节数，失败返回-1
 */
int send_command_and_wait_response(const char *req, size_t req_len, 
                                  uint8_t *response, size_t max_response_len,
                                  int max_attempts) {
    int bytes_read = 0;
    int attempt = 0;
    
    // 发送指令（强制转换指针类型）
    if (uapi_uart_write(CONFIG_LORA_UART_BUS, (const uint8_t *)req, 
                        (uint32_t)req_len, 0) != (int32_t)req_len) {
        osal_printk("Error: Failed to send command via UART\r\n");
        return -1;
    }
    
    osal_printk("Command sent via UART: %s\r\n", req);
    
    // 清空接收缓冲区
    memset(response, 0, max_response_len);
    
    // 循环尝试读取响应
    while (attempt < max_attempts) {
        // 读取数据（强制转换指针类型）
        int bytes_available = uapi_uart_read(CONFIG_LORA_UART_BUS, 
                                            (uint8_t *)(response + bytes_read), 
                                            (uint32_t)(max_response_len - bytes_read), 
                                            0);
        
        if (bytes_available > 0) {
            bytes_read += bytes_available;
            osal_printk("Received %d bytes via UART (total: %d)\r\n", 
                       bytes_available, bytes_read);
            
            // 检查是否接收到结束标志（转换为char*进行字符串操作）
            char *resp_char = (char *)response;
            if (strstr(resp_char, "\r\n") != NULL || 
                bytes_read >= (ssize_t)(max_response_len - 1)) {
                break;
            }
        }
        
        // 延时
        for (int i = 0; i < 1000000; i++);
        attempt++;
    }
    
    // 检查是否成功
    if (bytes_read == 0) {
        osal_printk("Error: No response received via UART after %d attempts\r\n", 
                   max_attempts);
        return -1;
    }
    
    osal_printk("UART response received: %s\r\n", (char *)response);
    return bytes_read;
}