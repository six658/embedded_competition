#include "pinctrl.h"
#include "common_def.h"
#include "uart.h"
#include "watchdog.h"
#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "myuart.h"

_SaveData Save_Data;
char *my_strstr(const char *haystack, const char *needle) {
    // 处理空字符串的特殊情况
    if (*needle == '\0') return (char *)haystack;
    
    while (*haystack) {
        const char *h = haystack;
        const char *n = needle;
        
        // 逐字符比较
        while (*h && *n && *h == *n) {
            h++;
            n++;
        }
        
        // 如果子字符串完全匹配
        if (*n == '\0') return (char *)haystack;
        
        haystack++;
    }
    
    return NULL; // 未找到匹配
}

char g_app_uart_rx_buff[UART_TRANSFER_SIZE] = { 0 };

uart_buffer_config_t g_app_uart_buffer_config = {
    .rx_buffer = g_app_uart_rx_buff,
    .rx_buffer_size = UART_TRANSFER_SIZE
};


void usr_uart_init_pin(void)
{
    uapi_pin_set_mode(CONFIG_UART_TXD_PIN, PIN_MODE_1);
    uapi_pin_set_mode(CONFIG_UART_RXD_PIN, PIN_MODE_1);
}

void usr_uart_init_config(void)
{
    uart_attr_t attr = {
        .baud_rate = UART_BAUDRATE,
        .data_bits = UART_DATA_BITS,
        .stop_bits = UART_STOP_BITS,
        .parity = UART_PARITY_BIT
    };

    uart_pin_config_t pin_config = {
        .tx_pin = CONFIG_UART_TXD_PIN,
        .rx_pin = CONFIG_UART_RXD_PIN,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE
    };
    uapi_uart_deinit(CONFIG_UART_BUS_ID); 
    uapi_uart_init(CONFIG_UART_BUS_ID, &pin_config, &attr, NULL, &g_app_uart_buffer_config);
}

void usr_uart_write_int_handler(const void *buffer, uint32_t length, const void *params)
{
    unused(params);
    uint8_t *buff = (void *)buffer;
    for (uint32_t i = 0; i < length; i++) {
        osal_printk("uart%d write data[%d] = %d\r\n", CONFIG_UART_BUS_ID, i, buff[i]);
    }
}

uint8_t g_app_uart_int_rx_flag = 0;
uint8_t flag_1=0;
void usr_uart_read_int_handler(const void *buffer, uint16_t length, bool error)
{
    unused(error);
    if (buffer == NULL || length == 0) {
        osal_printk("uart%d int mode transfer illegal data!\r\n", CONFIG_UART_BUS_ID);
        return;
    }

    uint8_t *buff = (uint8_t *)buffer;
    if (memcpy_s(g_app_uart_rx_buff, length, buff, length) != EOK) {
        osal_printk("uart%d int mode data copy fail!\r\n", CONFIG_UART_BUS_ID);
        return;
    }
    memcpy_s(g_app_uart_rx_buff, length, buff, length);
	// osal_printk("%c",buff);
	// osal_printk("%s",g_app_uart_rx_buff);
	flag_1=1;
    
    g_app_uart_int_rx_flag = 1;
    
    return ;
}

void uart_init(void)
{
    usr_uart_init_pin();
    usr_uart_init_config();
    if (uapi_uart_register_rx_callback(CONFIG_UART_BUS_ID, UART_RX_CONDITION_FULL_OR_IDLE,
                                    1, usr_uart_read_int_handler) == ERRCODE_SUCC) {
        osal_printk("uart%d int mode register receive callback succ!\r\n", CONFIG_UART_BUS_ID);
        }
    return ;
}

void clrStruct()
{
	Save_Data.isGetData = false;
	Save_Data.isParseData = false;
	Save_Data.isUsefull = false;
	memset(Save_Data.GPS_Buffer, 0, GPS_Buffer_Length);      //清空
	memset(Save_Data.UTCTime, 0, UTCTime_Length);
	memset(Save_Data.latitude, 0, latitude_Length);
	memset(Save_Data.N_S, 0, N_S_Length);
	memset(Save_Data.longitude, 0, longitude_Length);
	memset(Save_Data.E_W, 0, E_W_Length);
	
}

void errorLog(int num)
{
	
	while (1)
	{
	  	osal_printk("ERROR%d\r\n",num);
	}
}

void parseGpsBuffer()
{
	char *subString;
	char *subStringNext;
	char i = 0;
	if (Save_Data.isGetData)
	{
		Save_Data.isGetData = false;
		osal_printk("**************\r\n");
		osal_printk(Save_Data.GPS_Buffer);
		for (i = 0 ; i <= 6 ; i++)
		{
			if (i == 0)
			{
				if ((subString = my_strstr(Save_Data.GPS_Buffer, ",")) == NULL)
					errorLog(1);	//解析错误
			}
			else
			{
				subString++;
				if ((subStringNext = my_strstr(subString, ",")) != NULL)
				{
					char usefullBuffer[2]; 
					switch(i)
					{
						case 1:memcpy(Save_Data.UTCTime, subString, subStringNext - subString);break;	//获取UTC时间
						case 2:memcpy(usefullBuffer, subString, subStringNext - subString);break;	//获取UTC时间
						case 3:memcpy(Save_Data.latitude, subString, subStringNext - subString);break;	//获取纬度信息
						case 4:memcpy(Save_Data.N_S, subString, subStringNext - subString);break;	//获取N/S
						case 5:memcpy(Save_Data.longitude, subString, subStringNext - subString);break;	//获取经度信息
						case 6:memcpy(Save_Data.E_W, subString, subStringNext - subString);break;	//获取E/W

						default:break;
					}

					subString = subStringNext;
					Save_Data.isParseData = true;
					if(usefullBuffer[0] == 'A')
						Save_Data.isUsefull = true;
					else if(usefullBuffer[0] == 'V')
						Save_Data.isUsefull = false;

				}
				else
				{
					errorLog(2);	//解析错误
				}
			}
		}
	}
}

double Convert_to_degrees(char* data)
{
	double temp_data = atof(data);
	int degree = (int)(temp_data / 100);
	double f_degree = (temp_data / 100.0 - degree)*100/60.0;
	double result = degree + f_degree;
	return result;
}

void printGpsBuffer()
{
	double f_latitude = 0.0;
	double f_longitude = 0.0;
	
	if (Save_Data.isParseData)
	{
		Save_Data.isParseData = false;
		
		osal_printk("Save_Data.UTCTime = ");
		osal_printk(Save_Data.UTCTime);
		osal_printk("\r\n");

		if(Save_Data.isUsefull)
		{
			Save_Data.isUsefull = false;
			osal_printk("Save_Data.latitude = ");
			// printf(Save_Data.latitude);
			// printf("--");
			f_latitude = Convert_to_degrees(Save_Data.latitude);
			print_leg(f_latitude);
			osal_printk("%s",Save_Data.N_S);
			osal_printk("\r\n");

			osal_printk("Save_Data.N_S = ");
			osal_printk(Save_Data.N_S);
			osal_printk("\r\n");

			osal_printk("Save_Data.longitude = ");
			// printf(Save_Data.longitude);
			// printf("--");
			f_longitude = Convert_to_degrees(Save_Data.longitude);
			print_leg(f_longitude);
			osal_printk("%s",Save_Data.E_W);
			osal_printk("\r\n");

			osal_printk("Save_Data.E_W = ");
			osal_printk(Save_Data.E_W);
			osal_printk("\r\n");
			clrStruct();
		}
		else
		{
			osal_printk("GPS DATA is not usefull!\r\n");
		}
	}
}

void uart_proc()
{
	
	if(flag_1==1)
	{
		for(int i=0;i<1024;i++)
		{
			if(g_app_uart_rx_buff[i]=='$'&&g_app_uart_rx_buff[i+4]=='M'&&g_app_uart_rx_buff[i+5]=='C')
    		{
    		    memset(Save_Data.GPS_Buffer, 0, GPS_Buffer_Length);      //清空
				for(int j=0;j<150;j++)
				{
					if(g_app_uart_rx_buff[i+j]!='\n')
					{
						Save_Data.GPS_Buffer[j]=g_app_uart_rx_buff[i+j]; 	//保存数据
					}
					else if(g_app_uart_rx_buff[i+j]=='\n')
					{
						Save_Data.GPS_Buffer[j]='\n';
						Save_Data.isGetData = true;
						memset(g_app_uart_rx_buff,0,1024);      //清空
						flag_1=0;
						break;
					}
				}
    		}
		}
	}
	osal_printk("%s",Save_Data.GPS_Buffer);
}

void print_leg(double temp) {
    int int_part = (int)temp;
    int decimal_part = (int)((temp - int_part) * 100);
    
    // 边界值处理
    if (decimal_part >= 100) {
        decimal_part = 99;
        int_part++;
    } else if (decimal_part < 0) {
        decimal_part = 0;
    }
    
    // 使用整数格式打印（避免%f）
    osal_printk("%d.%02d", int_part, decimal_part);
}