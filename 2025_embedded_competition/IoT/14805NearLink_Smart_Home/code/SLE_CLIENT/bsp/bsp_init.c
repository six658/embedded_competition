#include "bsp_init.h"
#include "stdio.h"
#include "hal_bsp_bmps.h"
#include "pinctrl_porting.h"
#include "mqtt.h"
#include "bsp_ft6336.h"
#include "sle_client.h"
#include <stdlib.h>
#include "gpio.h"
#include "pinctrl.h"
#include "osal_debug.h"
#include "osal_task.h"

uint8_t cmd[6] = {0xAA, 0X55, 0X01, 0X00, 0x55, 0xAA};
uint8_t come_home=0;

char voice_send_command[128];
sle_msg_data_t voice_sle_send_command={0};

voice_uart_recv voice_uart2_recv={0};
#define VOICE_UART_RX_MAX 512
uint8_t voice_uart_rx_buffer[VOICE_UART_RX_MAX];


pwm_config_t PWM1_Level0 = {200, 0, 0, 0xFF,false};
pwm_config_t PWM1_Level1 = {150, 50, 0, 0xFF, false};
pwm_config_t PWM1_Level2 = {100,  100,  0, 0xFF, false};
pwm_config_t PWM1_Level3 = {0,200,  0, 0xFF, false};
uint8_t channel_id = PWM2_CHANNEL;

void fire_senor_init(void)
{
    uapi_pin_set_mode(USER_FIRE, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(USER_FIRE, GPIO_DIRECTION_INPUT);
}

void user_led_init(void)
{
    uapi_pin_set_mode(USER_LED, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(USER_LED, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(USER_LED, GPIO_LEVEL_HIGH);

    uapi_pin_set_mode(4, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(4, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(4, GPIO_LEVEL_HIGH);
}
void user_beep_init(void)
{
    uapi_pin_set_mode(USER_BEEP, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(USER_BEEP, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(USER_BEEP, GPIO_LEVEL_LOW);
}

void user_pwm_init(void)
{
    uapi_pin_set_mode(USER_PWM2, 1);
    uapi_pwm_init();
    uapi_pwm_open(USER_PWM2, &PWM1_Level1);
    uapi_pwm_set_group(1, &channel_id, 1);
    uapi_pwm_start(PWM2_CHANNEL);
}

void user_key_callback_func(pin_t pin, uintptr_t param)
{
    unused(pin);
    unused(param);
}

/**
 * @brief  按键初始化函数
 * @note   并且有中断回调函数
 * @retval None
 */
void KEY_Init(void)
{
    uapi_pin_set_mode(KEY, PIN_MODE_0);

    // uapi_pin_set_mode(USER_KEY, 0);
    uapi_pin_set_pull(KEY, PIN_PULL_TYPE_DOWN);
    uapi_gpio_set_dir(KEY, GPIO_DIRECTION_INPUT);
    /* 注册指定GPIO下降沿中断，回调函数为gpio_callback_func */
    if (uapi_gpio_register_isr_func(KEY, GPIO_INTERRUPT_RISING_EDGE, user_key_callback_func) != 0) {
        printf("register_isr_func fail!\r\n");
        uapi_gpio_unregister_isr_func(KEY);
    }
    uapi_gpio_enable_interrupt(KEY);
}

void lcd_display(void)
{
    char lcd_display_buf[100];
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));
    sprintf(lcd_display_buf, "Liv_t:");
    LCD_ShowString(0, 56, strlen(lcd_display_buf), 12, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));
    sprintf(lcd_display_buf, "%.1f", sys_msg_data.temperature);
    LCD_ShowString(40, 56, strlen(lcd_display_buf), 12, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));

    sprintf(lcd_display_buf, "Liv_h:");
    LCD_ShowString(0, 69, strlen(lcd_display_buf), 12, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));
    sprintf(lcd_display_buf, "%.1f", sys_msg_data.humidity);
    LCD_ShowString(40, 69, strlen(lcd_display_buf), 12, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));

    sprintf(lcd_display_buf, "Bed_t:");
    LCD_ShowString(0, 82, strlen(lcd_display_buf), 12, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));
    sprintf(lcd_display_buf, "%.1f", sys_msg_data.temperature2);
    LCD_ShowString(40, 82, strlen(lcd_display_buf), 12, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));

    sprintf(lcd_display_buf, "Bed_h:");
    LCD_ShowString(0, 95, strlen(lcd_display_buf), 12, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));
    sprintf(lcd_display_buf, "%.1f", sys_msg_data.humidity2);
    LCD_ShowString(40, 95, strlen(lcd_display_buf), 12, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));

    if(sys_msg_data.selectedMode==0)
    {
        sprintf(lcd_display_buf, "Self-Defined");
    }
    else if(sys_msg_data.selectedMode==1)
    {
        sprintf(lcd_display_buf, "Stay-Living");
    }
    else if(sys_msg_data.selectedMode==2)
    {
        sprintf(lcd_display_buf, "E-Saving");
    }
    else if(sys_msg_data.selectedMode==3)
    {
        sprintf(lcd_display_buf, "OFF-Living");
    }
    LCD_ShowString(0, 15, strlen(lcd_display_buf), 16, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));

    sprintf(lcd_display_buf, "SMART HOME");
    LCD_ShowString(106, 10, strlen(lcd_display_buf), 24, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));

    sprintf(lcd_display_buf, "Liv_A:");
    LCD_ShowString(110, 56, strlen(lcd_display_buf), 12, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));
    sprintf(lcd_display_buf, "%dppm", sys_msg_data.AirQuality);
    LCD_ShowString(150, 56, strlen(lcd_display_buf), 12, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));

    sprintf(lcd_display_buf, "isAirDamage:");
    LCD_ShowString(110, 82, strlen(lcd_display_buf), 12, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));
    sprintf(lcd_display_buf, "%s", my_peripheral_statues.isAirDamage? "DANGER" : "SAFE");
    LCD_ShowString(110, 95, strlen(lcd_display_buf), 12, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));

    sprintf(lcd_display_buf, "isFire:");
    LCD_ShowString(210, 56, strlen(lcd_display_buf), 12, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));
    sprintf(lcd_display_buf, "%s", sys_msg_data.isFire? "YES" : "NO");
    LCD_ShowString(210, 69, strlen(lcd_display_buf), 12, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));

    sprintf(lcd_display_buf, "isCurtainOpen:");
    LCD_ShowString(210, 82, strlen(lcd_display_buf), 12, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));
    sprintf(lcd_display_buf, "%s", my_peripheral_statues.isCurtainOpen? "YES" : "NO");
    LCD_ShowString(210, 93, strlen(lcd_display_buf), 12, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));

    sprintf(lcd_display_buf, "isLamp_bed:");
    LCD_ShowString(0, 124, strlen(lcd_display_buf), 12, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));
    sprintf(lcd_display_buf, "%s", my_peripheral_statues.isLamp_bedroomOn? " ON" : "OFF");
    LCD_ShowString(68, 120, strlen(lcd_display_buf), 16, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));

    sprintf(lcd_display_buf, "isLamp_kit:");
    LCD_ShowString(0, 148, strlen(lcd_display_buf), 12, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));
    sprintf(lcd_display_buf, "%s", my_peripheral_statues.isLamp_kitchenOn? " ON" : "OFF");
    LCD_ShowString(68, 144, strlen(lcd_display_buf), 16, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));

    sprintf(lcd_display_buf, "isLamp_liv:");
    LCD_ShowString(0, 172, strlen(lcd_display_buf), 12, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));
    sprintf(lcd_display_buf, "%s", my_peripheral_statues.isLamp_livingroomOn? " ON" : "OFF");
    LCD_ShowString(68, 168, strlen(lcd_display_buf), 16, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));

    sprintf(lcd_display_buf, "isLamp_toi:");
    LCD_ShowString(0, 196, strlen(lcd_display_buf), 12, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));
    sprintf(lcd_display_buf, "%s", my_peripheral_statues.isLamp_toiletOn? " ON" : "OFF");
    LCD_ShowString(68, 192, strlen(lcd_display_buf), 16, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));

    sprintf(lcd_display_buf, "isAirC:");
    LCD_ShowString(110, 124, strlen(lcd_display_buf), 12, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));
    sprintf(lcd_display_buf, "%s", my_peripheral_statues.isFanOpen? " ON" : "OFF");
    LCD_ShowString(155, 120, strlen(lcd_display_buf), 16, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));

    sprintf(lcd_display_buf, "isHum:");
    LCD_ShowString(110, 148, strlen(lcd_display_buf), 12, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));
    sprintf(lcd_display_buf, "%s", my_peripheral_statues.isHumidifierOpen? " ON" : "OFF");
    LCD_ShowString(155, 144, strlen(lcd_display_buf), 16, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));

    sprintf(lcd_display_buf, "isFan:");
    LCD_ShowString(110, 172, strlen(lcd_display_buf), 12, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));
    sprintf(lcd_display_buf, "%s", my_peripheral_statues.isFanAirOpen? " ON" : "OFF");
    LCD_ShowString(155, 168, strlen(lcd_display_buf), 16, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));

    sprintf(lcd_display_buf, "FanLevel:");
    LCD_ShowString(110, 196, strlen(lcd_display_buf), 12, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));
    sprintf(lcd_display_buf, "%d", my_peripheral_statues.fan_level);
    LCD_ShowString(168, 192, strlen(lcd_display_buf), 16, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));

    sprintf(lcd_display_buf, "DoorAlertMode:");
    LCD_ShowString(210, 124, strlen(lcd_display_buf), 12, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));
    sprintf(lcd_display_buf, "%s", my_peripheral_statues.DoorAlertMode? "Mode2" : "Mode1");
    LCD_ShowString(210, 144, strlen(lcd_display_buf), 16, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));

    sprintf(lcd_display_buf, "ismanAround:");
    LCD_ShowString(210, 172, strlen(lcd_display_buf), 12, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));
    sprintf(lcd_display_buf, "%s", my_peripheral_statues.isPeopleAroundDoor? "YES" : "NO");
    LCD_ShowString(287, 168, strlen(lcd_display_buf), 16, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));

    sprintf(lcd_display_buf, "isDoorOpen:");
    LCD_ShowString(210, 196, strlen(lcd_display_buf), 12, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));
    sprintf(lcd_display_buf, "%s", my_peripheral_statues.isDoorOpen? "YES" : "NO");
    LCD_ShowString(287, 192, strlen(lcd_display_buf), 16, (uint8_t *)lcd_display_buf);
    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));

    memset(lcd_display_buf, 0, sizeof(lcd_display_buf));
    sprintf(lcd_display_buf, "temp:%.1f ps:%d als:%d hum:%.1f", sys_msg_data.threshold_value.temperatureThresholdMax,
            sys_msg_data.threshold_value.ps_threshold_value, sys_msg_data.threshold_value.als_threshold_value,
            sys_msg_data.threshold_value.humidityThresholdMax);
    LCD_ShowString(0, 212, strlen(lcd_display_buf), 16, (uint8_t *)lcd_display_buf);
}
 
 /*星闪接收解析函数*/
void senor_state_Parse(char *str)
{
    char *token = strtok(str,",");
    double numbers[37] = {0};
    int count = 0;

    while (token != NULL && count < 37) {
        numbers[count++] = atof(token);  // 自动处理整数和浮点数
        token = strtok(NULL,",");
    }

    my_peripheral_statues.isFanOpen = (bool)numbers[0];
    my_peripheral_statues.isFanAirOpen = (bool)numbers[1];
    my_peripheral_statues.beep_status = (bool)numbers[2];
    my_peripheral_statues.lamp_state = (bool)numbers[3];

    my_peripheral_statues.fan_level = (uint8_t)numbers[4];
    my_peripheral_statues.DoorAlertMode = (uint8_t)numbers[5];
    my_peripheral_statues.isPeopleAroundDoor = (bool)numbers[6];
    my_peripheral_statues.isAlert = (bool)numbers[7];

    my_peripheral_statues.isHumidifierOpen = (bool)numbers[8];
    my_peripheral_statues.isDoorOpen = (bool)numbers[9];
    my_peripheral_statues.isAirDamage = (bool)numbers[10];
    my_peripheral_statues.isLamp_livingroomOn = (bool)numbers[11];
    my_peripheral_statues.isLamp_bedroomOn = (bool)numbers[12];
    my_peripheral_statues.isLamp_kitchenOn = (bool)numbers[13];
    my_peripheral_statues.isLamp_toiletOn = (bool)numbers[14];
    my_peripheral_statues.isCurtainOpen = (bool)numbers[15];

    sys_msg_data.humidity = (float)numbers[16];
    sys_msg_data.temperature = (float)numbers[17];
    //sys_msg_data.humidity2 = (float)numbers[18];
    //sys_msg_data.temperature2 = (float)numbers[19];

    sys_msg_data.is_Body = (bool)numbers[20];
    sys_msg_data.isFire = (bool)numbers[21];

    sys_msg_data.selectedMode = (uint8_t)numbers[22];
    sys_msg_data.AirQuality = (uint32_t)numbers[23];
    sys_msg_data.AirQuality2 = (uint32_t)numbers[24];
    sys_msg_data.irData = (uint16_t)numbers[25];
    //sys_msg_data.irData2 = (uint16_t)numbers[26];
    sys_msg_data.alsData = (uint16_t)numbers[27];
    //sys_msg_data.alsData2 = (uint16_t)numbers[28];
    sys_msg_data.touch_key = (uint16_t)numbers[29];
    sys_msg_data.psData = (uint16_t)numbers[30];
    //sys_msg_data.psData2 = (uint16_t)numbers[31];

    // sys_msg_data.threshold_value.temperatureThresholdMax = (float)numbers[32];
    // sys_msg_data.threshold_value.ps_threshold_value = (uint16_t)numbers[33];
    // sys_msg_data.threshold_value.als_threshold_value = (uint16_t)numbers[34];
    // sys_msg_data.threshold_value.humidityThresholdMax = (float)numbers[35];
    come_home = (uint8_t)numbers[36];
}

// 发送数据包
uint32_t uart_send_buff(uint8_t *str, uint16_t len)
{
    uint32_t ret = 0;
    ret = uapi_uart_write(UART_ID, str, len, 0xffffffff);
    if (ret != 0) {
        printf("send lenth:%d\n", ret);
    }
    return ret;
}

// 解析语音模块包
void voice_control_data(uint8_t *pstr)
{
    memset(voice_send_command, 0, sizeof(voice_send_command));
    uint8_t temp=(uint8_t)sys_msg_data.temperature;
    uint8_t hum=(uint8_t)sys_msg_data.humidity;

    switch (pstr[0]) {
        case 0x01: //打开排气扇 
            sprintf_s(voice_send_command, sizeof(voice_send_command), "isFanAirOpen_ON");
            voice_sle_send_command.value = (uint8_t *)voice_send_command;
            voice_sle_send_command.value_len = strlen((char *)voice_send_command);
            client_send_command(voice_sle_send_command);
        break;

        case 0x00: //关闭排气扇 
            sprintf_s(voice_send_command, sizeof(voice_send_command), "isFanAirOpen_OFF");
            voice_sle_send_command.value = (uint8_t *)voice_send_command;
            voice_sle_send_command.value_len = strlen((char *)voice_send_command);
            client_send_command(voice_sle_send_command);
        break;

        case 0x02: //获取卧室温度
            cmd[2] = 0x01;
            cmd[3] = temp;
            uart_send_buff(cmd, sizeof(cmd));
        break;

        case 0x03: //获取客厅温度
            cmd[2] = 0x02;
            cmd[3] = (uint8_t)sys_msg_data.temperature2;
            uart_send_buff(cmd, sizeof(cmd));
        break;

        case 0x04: //获取客厅湿度
            cmd[2] = 0x03;
            cmd[3] = (uint8_t)sys_msg_data.humidity2;
            uart_send_buff(cmd, sizeof(cmd));
        break;

        case 0x05: //获取卧室湿度
            cmd[2] = 0x04;
            cmd[3] = hum;
            uart_send_buff(cmd, sizeof(cmd));
        break;

        case 0x06: //获取空气质量
            cmd[2] = 0x05;
            cmd[3] = sys_msg_data.AirQuality;
            uart_send_buff(cmd, sizeof(cmd));
        break;

        case 0x07: //开门
            sprintf_s(voice_send_command, sizeof(voice_send_command), "isDoorOpen_ON");
            voice_sle_send_command.value = (uint8_t *)voice_send_command;
            voice_sle_send_command.value_len = strlen((char *)voice_send_command);
            client_send_command(voice_sle_send_command);
        break;

        case 0x08: //关门
            sprintf_s(voice_send_command, sizeof(voice_send_command), "isDoorOpen_OFF");
            voice_sle_send_command.value = (uint8_t *)voice_send_command;
            voice_sle_send_command.value_len = strlen((char *)voice_send_command);
            client_send_command(voice_sle_send_command);
        break;

        case 0x09: //居家模式
            sprintf_s(voice_send_command, sizeof(voice_send_command), "selectedMode_2");
            voice_sle_send_command.value = (uint8_t *)voice_send_command;
            voice_sle_send_command.value_len = strlen((char *)voice_send_command);
            client_send_command(voice_sle_send_command);
        break;

        case 0x0A: //节能模式
            sprintf_s(voice_send_command, sizeof(voice_send_command), "selectedMode_3");
            voice_sle_send_command.value = (uint8_t *)voice_send_command;
            voice_sle_send_command.value_len = strlen((char *)voice_send_command);
            client_send_command(voice_sle_send_command);
        break;

        case 0x0B: //外出模式
            sprintf_s(voice_send_command, sizeof(voice_send_command), "selectedMode_4");
            voice_sle_send_command.value = (uint8_t *)voice_send_command;
            voice_sle_send_command.value_len = strlen((char *)voice_send_command);
            client_send_command(voice_sle_send_command);
        break;

        case 0x0C: //自定义模式
            sprintf_s(voice_send_command, sizeof(voice_send_command), "selectedMode_1");
            voice_sle_send_command.value = (uint8_t *)voice_send_command;
            voice_sle_send_command.value_len = strlen((char *)voice_send_command);
            client_send_command(voice_sle_send_command);
        break;

        case 0x0D://打开所有灯光
            printf("\nThis is one!\n");
            ili9341_FillFrame(0,14,98,31,DARKBLUE);
            sprintf_s(voice_send_command, sizeof(voice_send_command), "OPEN_ALL_THE_LAMP");
            voice_sle_send_command.value = (uint8_t *)voice_send_command;
            voice_sle_send_command.value_len = strlen((char *)voice_send_command);
            client_send_command(voice_sle_send_command);

        break;

        case 0x0E://关闭所有灯光
            sprintf_s(voice_send_command, sizeof(voice_send_command), "CLOSE_ALL_THE_LAMP");
            voice_sle_send_command.value = (uint8_t *)voice_send_command;
            voice_sle_send_command.value_len = strlen((char *)voice_send_command);
            client_send_command(voice_sle_send_command);
        break;

        case 0x0F:
            sprintf_s(voice_send_command, sizeof(voice_send_command), "isCurtainOpen_ON");
            voice_sle_send_command.value = (uint8_t *)voice_send_command;
            voice_sle_send_command.value_len = strlen((char *)voice_send_command);
            client_send_command(voice_sle_send_command);
        break;

        case 0x10:
            sprintf_s(voice_send_command, sizeof(voice_send_command), "isCurtainOpen_OFF");
            voice_sle_send_command.value = (uint8_t *)voice_send_command;
            voice_sle_send_command.value_len = strlen((char *)voice_send_command);
            client_send_command(voice_sle_send_command);
        break;

        case 0x11:
            sprintf_s(voice_send_command, sizeof(voice_send_command), "isLamp_kitchenOn_ON");
            voice_sle_send_command.value = (uint8_t *)voice_send_command;
            voice_sle_send_command.value_len = strlen((char *)voice_send_command);
            client_send_command(voice_sle_send_command);
        break;

        case 0x12:
            sprintf_s(voice_send_command, sizeof(voice_send_command), "isLamp_kitchenOn_OFF");
            voice_sle_send_command.value = (uint8_t *)voice_send_command;
            voice_sle_send_command.value_len = strlen((char *)voice_send_command);
            client_send_command(voice_sle_send_command);
        break;
    }
}

void recv_uart_hex(void)
{
    printf("\nvoice_recv:");
    for (uint16_t k = 0; k < voice_uart2_recv.recv_len; k++) {
        /* code */
        printf("%X ", voice_uart2_recv.recv[k]);
    }
    printf("\r\n");
    // 解析数据包
    voice_control_data(voice_uart2_recv.recv);
    voice_uart2_recv.recv_flag = 0;
}


