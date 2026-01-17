#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include "ohos_init.h"//系统初始化库
#include "cmsis_os2.h"//标准接口库
#include "iot_i2c.h"//物联网设备i2c库
#include "iot_pwm.h"//物联网设备PWM库
#include "iot_gpio.h"//物联网设备GPIO接口
#include "iot_errno.h"//物联网平台错误码
#include "iot_uart.h"
#include "hi_io.h"//海思IO接口库
#include "hi_gpio.h"//海思IO接口库
#include "hi_adc.h"//海思ADC库
#include "hi_uart.h"
#include "wifi_device.h"
#include "lwip/netifapi.h"
#include "lwip/api_shell.h"
#include "lwip/sockets.h"
#include "cJSON.h"
#include "Environment.h"
#include "Oled.h"
#include "Weather.h"
#include "Uart.h"
#include "DS3231.h"
//主程序宏定义
#define MS_PER_S 1000
#define BEEP_TIMES    3
#define BEEP_DURATION 100
#define BEEP_PWM_DUTY 50
#define BEEP_PWM_FREQ 4000
#define BEEP_PIN_NAME 9
#define BEEP_PIN_FUNCTION 5
#define BEEP_DELAY_TIME 100000
#define WIFI_IOT_PWM_PORT_PWM0 0
#define GAS_SENSOR_CHAN_NAME 5
#define AHT20_BAUDRATE (400*1000)
#define AHT20_I2C_IDX  0
#define ADC_RESOLUTION 2048
#define IDX_0          0
#define IDX_1          1
#define IDX_2          2
#define IDX_3          3
#define IDX_4          4
#define IDX_5          5
#define IDX_6          6
#define VOLTAGE_5V     (5.0)
#define EPS            (1e-7)
#define temperature_up_limit 35
#define temperature_low_limit 5
#define humidity_up_limit 70
#define humidity_low_limit 30
//Wifi宏定义
#define STACK_SIZE     32768
#define AP_SSID        "OnePlus11"       // 替换为你的WiFi名称
#define AP_SKEY        "zxcvbnm12345"   // 替换为你的WiFi密码
// 心知天气API配置 - 替换为你的API密钥
#define API_KEY        "SU4u9OrT3MNKu_dC0"
#define LOCATION       "shanghai"    // 替换为查询地点
// API端点定义
#define API_NOW        "/v3/weather/now.json?key=" API_KEY "&location=" LOCATION "&language=en&unit=c"
#define API_DAILY      "/v3/weather/daily.json?key=" API_KEY "&location=" LOCATION "&language=en&unit=c&start=0&days=3"
// 延迟时间定义
#define DELAY_TICKS_10     (10)
#define DELAY_TICKS_50     (50)
#define DELAY_TICKS_100    (100)
#define DELAY_TICKS_200    (200)
#define DELAY_TICKS_500    (500)
#define MAX_JSON_SIZE      2048
#define API_SERVER_IP      "116.62.81.138" // api.seniverse.com的IP
//UART宏定义
#define HI_UART_IDX_2 2
#define BAUDRATE 115200
#define UART2_TXD 11
#define UART2_RXD 12
uint8_t g_sensorStatus=0;
osThreadId_t Project_Task_ID;
//室内环境结构体
struct IndoorEnvironment{
    float temperature;
    float humidity;
    float gasSensorResistance;
};
static float ConvertToVoltage(unsigned short data){
    return (float)data*1.8*4/4096;
}
//室内报警提示
static void Indoor_Environment_alarm(float temperature,float humidity,float gasSensorResistance){
    //温度报警
    if(temperature>temperature_up_limit){
        g_sensorStatus++;
        OledShowString(0,IDX_4,"HIGH TEMP!       ",1);
    }
    else if(temperature<temperature_low_limit){
        g_sensorStatus++;
        OledShowString(0,IDX_4,"LOW TEMP!        ",1);
    }
    else{
        OledShowString(0,IDX_4,"NORMAL TEMP!     ",1);
    }
    //湿度报警
    if(humidity>humidity_up_limit){
        g_sensorStatus++;
        OledShowString(0,IDX_5,"DAMP!            ",1);
    }
    else if(humidity<humidity_low_limit){
        g_sensorStatus++;
        OledShowString(0,IDX_5,"DRY!             ",1);
    }
    else{
        OledShowString(0,IDX_5,"NORMAL HUMIDITY! ",1);
    }
    //蜂鸣器警报
    if(g_sensorStatus>0){
        IoTPwmStart(WIFI_IOT_PWM_PORT_PWM0,BEEP_PWM_DUTY,BEEP_PWM_FREQ);
        usleep(BEEP_DELAY_TIME);
        IoTPwmStop(WIFI_IOT_PWM_PORT_PWM0);
        g_sensorStatus=0;
    }
}
//室外报警提示
static void Outdoor_Environment_alarm(float temperature){
    //温度报警
    if(temperature>temperature_up_limit){
        g_sensorStatus++;
        OledShowString(0,IDX_4,"HIGH TEMP!       ",1);
    }
    else if(temperature<temperature_low_limit){
        g_sensorStatus++;
        OledShowString(0,IDX_4,"LOW TEMP!        ",1);
    }
    else{
        OledShowString(0,IDX_4,"NORMAL TEMP!     ",1);
    }
    OledShowString(0,IDX_5,"                 ",1);
    OledShowString(0,IDX_6,"                 ",1);
}
//室内环境显示
static void Indoor_Environment_show(void){
    struct IndoorEnvironment room;
    uint32_t retval_Measure=AHT20_StartMeasure();
    char line_Measure[32]={0};
    if(retval_Measure!=IOT_SUCCESS){
        printf("trigger measure failed!\r\n");
    }
    retval_Measure=AHT20_GetMeasureResult(&room.temperature,&room.humidity);
    if(retval_Measure!=IOT_SUCCESS){
        printf("get data failed!\r\n");
    }
    unsigned short data=0;
    int ret_Measure=hi_adc_read(GAS_SENSOR_CHAN_NAME,&data,HI_ADC_EQU_MODEL_4,HI_ADC_CUR_BAIS_DEFAULT,0);
    if(ret_Measure==IOT_SUCCESS){
        float Vx=ConvertToVoltage(data);
        if(abs(Vx)>EPS){
            room.gasSensorResistance=VOLTAGE_5V/Vx-1;
            printf("\r\n hi_adc_read ok,data=%hu,vx=%f,gasSensorResistance=%f\r\n",data,Vx,room.gasSensorResistance);
        }
    }else{
        printf("\r\n hi_adc_read fail,ret_Measure=%d",ret_Measure);
    }
    OledShowString(0,IDX_0,"Indoor:         ",1);
    ret_Measure=snprintf_s(line_Measure,sizeof(line_Measure),sizeof(line_Measure)-1,"temp:%.1f           ",room.temperature);
    OledShowString(0,IDX_1,line_Measure,1);
    ret_Measure=snprintf_s(line_Measure,sizeof(line_Measure),sizeof(line_Measure)-1,"humi:%.1f%%          ",room.humidity);
    OledShowString(0,IDX_2,line_Measure,1);
    ret_Measure=snprintf_s(line_Measure,sizeof(line_Measure),sizeof(line_Measure)-1,"gas:%.1f kom        ",room.gasSensorResistance);
    OledShowString(0,IDX_3,line_Measure,1);
    OledShowString(0,IDX_4,"                    ",1);
    OledShowString(0,IDX_5,"                    ",1);
    OledShowString(0,IDX_6,"                    ",1);
    Indoor_Environment_alarm(room.temperature,room.humidity,room.gasSensorResistance);
    int temperature_yuyin=(int)room.temperature;
    int humidity_yuyin=(int)room.humidity;
    char temperature_string[5];
    char humidity_string[5];
    char result[10];
    sprintf(temperature_string,"%d",temperature_yuyin);
    sprintf(humidity_string,"%d",humidity_yuyin);
    snprintf(result,sizeof(result),"%s%s",temperature_string,humidity_string);
    printf("Result is %s\r\n",result);
    int ret_uart=hi_uart_write(HI_UART_IDX_2,result,strlen(result));
    if(ret_uart<=0){
        printf("UART_SEND_FAILED\r\n");
    }else{
        printf("UART_SEND_SUCCESSFULLY\r\n");
    }
    sleep(10);
}
//室外环境显示
static void Outdoor_Environment_show(void){
    // 联网业务开始
    struct netif* iface = netifapi_netif_find("wlan0");
    if (iface) {
        err_t ret = netifapi_dhcp_start(iface);
        printf("DHCP start: %d\r\n", ret);
        osDelay(DELAY_TICKS_500); // 等待DHCP分配IP
        // 显示IP信息
        printf("IP Address: %s\n", ip4addr_ntoa(&iface->ip_addr));
        printf("Netmask: %s\n", ip4addr_ntoa(&iface->netmask));
        printf("Gateway: %s\n", ip4addr_ntoa(&iface->gw));
        // 获取并显示各种天气数据
        printf("\nFetching current weather data...\n");
        FetchAPI(API_NOW, ParseNowWeather);
        printf("!!!Current weather: %s %s, Temp: %s°C,Temp=%d\n", 
        env.weather_state, env.weather_code,env.temperature,env.temperature_num);
    }
    char line_Weather[32]={0};
    int ret_Weather;
    OledShowString(0,IDX_0,"Outdoor:            ",1);
    OledShowString(0,IDX_1,"Weather:            ",1);
    ret_Weather=snprintf_s(line_Weather,sizeof(line_Weather),sizeof(line_Weather)-1,"%s                  ",env.weather_state);
    OledShowString(0,IDX_2,line_Weather,1);
    ret_Weather=snprintf_s(line_Weather,sizeof(line_Weather),sizeof(line_Weather)-1,"temp:%s             ",env.temperature);
    OledShowString(0,IDX_3,line_Weather,1);
    OledShowString(0,IDX_4,"                    ",1);
    OledShowString(0,IDX_5,"                    ",1);
    OledShowString(0,IDX_6,"                    ",1);
    Outdoor_Environment_alarm(env.temperature_num);
    char weather_code_[6];
    char result[6];
    int code = atoi(env.weather_code);  // 字符串转数字
    sprintf(weather_code_, "%02d", code);  // 格式化为两位数，不足补零
    snprintf(result,sizeof(result),"%s%s",weather_code_,env.temperature);
    int ret_uart=hi_uart_write(HI_UART_IDX_2,result,strlen(result));
    if(ret_uart<=0){
        printf("UART_SEND_FAILED\r\n");
    }else{
        printf("UART_SEND_SUCCESSFULLY\r\n");
    }
    sleep(10);
}
//时间显示
static void Time_show(void){
    char time_now[30]={0};
    if(ds3231_read_time(time_now)==HI_ERR_SUCCESS){
        printf("Time:%s\n",time_now);
    }else{
        printf("Read failed!\n");
    }
    static char part1[21],part2[21];
    // 安全格式化
    snprintf(part1,sizeof(part1),"%.10s          ",time_now);
    snprintf(part2,sizeof(part2),"%s          ",time_now+10);
    OledShowString(0,IDX_0,"Time:               ",1);
    OledShowString(0,IDX_1,part1,1);
    OledShowString(0,IDX_2,part2,1);
    OledShowString(0,IDX_3,"                    ",1);
    OledShowString(0,IDX_4,"                    ",1);
    OledShowString(0,IDX_5,"                    ",1);
    OledShowString(0,IDX_6,"                    ",1);
    int ret_uart=hi_uart_write(HI_UART_IDX_2,time_now,strlen(time_now));
    if(ret_uart<=0){
        printf("UART_SEND_FAILED\r\n");
    }else{
        printf("UART_SEND_SUCCESSFULLY\r\n");
    }
    sleep(10);
}
//出行报告
static void GO_OUT(void){
    //室内温湿度数据获取
    struct IndoorEnvironment room;
    room.gasSensorResistance=0;
    uint32_t retval_Measure=AHT20_StartMeasure();
    char line_Measure[32]={0};
    char line_Weather[32]={0};
    if(retval_Measure!=IOT_SUCCESS){
        printf("trigger measure failed!\r\n");
    }
    retval_Measure=AHT20_GetMeasureResult(&room.temperature,&room.humidity);
    if(retval_Measure!=IOT_SUCCESS){
        printf("get data failed!\r\n");
    }
    //天气数据获取
    //联网业务开始
    struct netif* iface = netifapi_netif_find("wlan0");
    if (iface) {
        err_t ret = netifapi_dhcp_start(iface);
        printf("DHCP start: %d\r\n", ret);
        osDelay(DELAY_TICKS_500); // 等待DHCP分配IP
        // 显示IP信息
        printf("IP Address: %s\n", ip4addr_ntoa(&iface->ip_addr));
        printf("Netmask: %s\n", ip4addr_ntoa(&iface->netmask));
        printf("Gateway: %s\n", ip4addr_ntoa(&iface->gw));
        // 获取并显示各种天气数据
        printf("\nFetching current weather data...\n");
        FetchAPI(API_NOW, ParseNowWeather);
        printf("!!!Current weather: %s %s, Temp: %s°C,Temp=%d\n", 
        env.weather_state, env.weather_code,env.temperature,env.temperature_num);
    }
    OledShowString(0,IDX_0,"Indoor:         ",1);
    int ret_Measure=snprintf_s(line_Measure,sizeof(line_Measure),sizeof(line_Measure)-1,"temp:%.1f           ",room.temperature);
    OledShowString(0,IDX_1,line_Measure,1);
    OledShowString(0,IDX_2,"Outdoor:            ",1);
    OledShowString(0,IDX_3,"Weather:            ",1);
    int ret_Weather=snprintf_s(line_Weather,sizeof(line_Weather),sizeof(line_Weather)-1,"%s                  ",env.weather_state);
    OledShowString(0,IDX_4,line_Weather,1);
    ret_Weather=snprintf_s(line_Weather,sizeof(line_Weather),sizeof(line_Weather)-1,"temp:%s              ",env.temperature);
    OledShowString(0,IDX_5,line_Weather,1);
    char tempcompare[10];
    char compare[2];
    if(env.temperature_num-room.temperature>3){
        strcpy(compare,"2"); //外界温度大于室内温度
        strcpy(tempcompare,"HOTTER");
    }
    else if(env.temperature_num-room.temperature<-3){
        strcpy(compare,"0"); //外界温度小于室内温度
        strcpy(tempcompare,"COLDER");
    }
    else{
        strcpy(compare,"1"); //外界温度与室内温度相近
        strcpy(tempcompare,"ALMOST");
    }
    OledShowString(0,IDX_6,tempcompare,1);
    char room_temperature[5];
    sprintf(room_temperature,"%d",(int)room.temperature);
    char weather_code_[6];
    char result1[8];
    char result2[8];
    char result[10];
    int code=atoi(env.weather_code);  //字符串转数字
    sprintf(weather_code_,"%02d",code);  //格式化为两位数，不足补零
    snprintf(result1,sizeof(result1),"%s%s",weather_code_,env.temperature);
    snprintf(result2,sizeof(result2),"%s%s",result1,room_temperature);
    snprintf(result,sizeof(result),"%s%s",result2,compare);
    int ret_uart=hi_uart_write(HI_UART_IDX_2,result,strlen(result));
    if(ret_uart<=0){
        printf("UART_SEND_FAILED\r\n");
    }else{
        printf("UART_SEND_SUCCESSFULLY\r\n");
    }
    sleep(15);
}
//获取明天天气
static void GetWeather_DAY1(void){
    // 联网业务开始
    struct netif* iface = netifapi_netif_find("wlan0");
    if (iface) {
        err_t ret = netifapi_dhcp_start(iface);
        printf("DHCP start: %d\r\n", ret);
        osDelay(DELAY_TICKS_500); // 等待DHCP分配IP
        // 显示IP信息
        printf("IP Address: %s\n", ip4addr_ntoa(&iface->ip_addr));
        printf("Netmask: %s\n", ip4addr_ntoa(&iface->netmask));
        printf("Gateway: %s\n", ip4addr_ntoa(&iface->gw));
        // 获取并显示各种天气数据
        printf("\nFetching current weather data...\n");
        // 获取明天天气（i=1）
        FetchAPI(API_DAILY,ParseDailyWeather,1);
        printf("!!!Current weather: %s %s, Temp_low: %s°C,Temp_high=%s,Temp_low: %d°C,Temp_high: %d°C\n", 
        forecast.weather_state, forecast.weather_code,forecast.temperature_low,forecast.temperature_high,forecast.temperature_low_num,forecast.temperature_high_num);
    }
    char line_Weather[32]={0};
    int ret_Weather;
    OledShowString(0,IDX_0,"DAY1:                 ",1);
    OledShowString(0,IDX_1,"Weather:              ",1);
    ret_Weather=snprintf_s(line_Weather,sizeof(line_Weather),sizeof(line_Weather)-1,"%s             ",forecast.weather_state);
    OledShowString(0,IDX_2,line_Weather,1);
    ret_Weather=snprintf_s(line_Weather,sizeof(line_Weather),sizeof(line_Weather)-1,"temp_high:%s           ",forecast.temperature_high);
    OledShowString(0,IDX_3,line_Weather,1);
    ret_Weather=snprintf_s(line_Weather,sizeof(line_Weather),sizeof(line_Weather)-1,"temp_low:%s            ",forecast.temperature_low);
    OledShowString(0,IDX_4,line_Weather,1);
    OledShowString(0,IDX_5,"                    ",1);
    OledShowString(0,IDX_6,"                    ",1);
    char weather_code_[6];
    char result1[6];
    char result[8];
    int code=atoi(forecast.weather_code);  // 字符串转数字
    sprintf(weather_code_,"%02d",code);  // 格式化为两位数，不足补零
    snprintf(result1,sizeof(result1),"%s%s",weather_code_,forecast.temperature_high);
    snprintf(result,sizeof(result),"%s%s",result1,forecast.temperature_low);
    int ret_uart=hi_uart_write(HI_UART_IDX_2,result,strlen(result));
    if(ret_uart<=0){
        printf("UART_SEND_FAILED\r\n");
    }else{
        printf("UART_SEND_SUCCESSFULLY\r\n");
    }
    sleep(10);
}
//获取后天天气
static void GetWeather_DAY2(void){
    // 联网业务开始
    struct netif* iface = netifapi_netif_find("wlan0");
    if (iface) {
        err_t ret = netifapi_dhcp_start(iface);
        printf("DHCP start: %d\r\n", ret);
        osDelay(DELAY_TICKS_500); // 等待DHCP分配IP
        // 显示IP信息
        printf("IP Address: %s\n", ip4addr_ntoa(&iface->ip_addr));
        printf("Netmask: %s\n", ip4addr_ntoa(&iface->netmask));
        printf("Gateway: %s\n", ip4addr_ntoa(&iface->gw));
        // 获取并显示各种天气数据
        printf("\nFetching current weather data...\n");
        // 获取后天天气（i=2）
        FetchAPI(API_DAILY,ParseDailyWeather,2);
        printf("!!!Current weather: %s %s, Temp_low: %s°C,Temp_high=%s,Temp_low: %d°C,Temp_high: %d°C\n", 
        forecast.weather_state, forecast.weather_code,forecast.temperature_low,forecast.temperature_high,forecast.temperature_low_num,forecast.temperature_high_num);
    }
    char line_Weather[32]={0};
    int ret_Weather;
    OledShowString(0,IDX_0,"DAY2:                 ",1);
    OledShowString(0,IDX_1,"Weather:              ",1);
    ret_Weather=snprintf_s(line_Weather,sizeof(line_Weather),sizeof(line_Weather)-1,"%s             ",forecast.weather_state);
    OledShowString(0,IDX_2,line_Weather,1);
    ret_Weather=snprintf_s(line_Weather,sizeof(line_Weather),sizeof(line_Weather)-1,"temp_high:%s           ",forecast.temperature_high);
    OledShowString(0,IDX_3,line_Weather,1);
    ret_Weather=snprintf_s(line_Weather,sizeof(line_Weather),sizeof(line_Weather)-1,"temp_low:%s            ",forecast.temperature_low);
    OledShowString(0,IDX_4,line_Weather,1);
    OledShowString(0,IDX_5,"                    ",1);
    OledShowString(0,IDX_6,"                    ",1);
    char weather_code_[6];
    char result1[6];
    char result[8];
    int code=atoi(forecast.weather_code);  // 字符串转数字
    sprintf(weather_code_,"%02d",code);  // 格式化为两位数，不足补零
    snprintf(result1,sizeof(result1),"%s%s",weather_code_,forecast.temperature_high);
    snprintf(result,sizeof(result),"%s%s",result1,forecast.temperature_low);
    int ret_uart=hi_uart_write(HI_UART_IDX_2,result,strlen(result));
    if(ret_uart<=0){
        printf("UART_SEND_FAILED\r\n");
    }else{
        printf("UART_SEND_SUCCESSFULLY\r\n");
    }
    sleep(10);
}
//获取大后天天气
static void GetWeather_DAY3(void){
    // 联网业务开始
    struct netif* iface = netifapi_netif_find("wlan0");
    if (iface) {
        err_t ret = netifapi_dhcp_start(iface);
        printf("DHCP start: %d\r\n", ret);
        osDelay(DELAY_TICKS_500); // 等待DHCP分配IP
        // 显示IP信息
        printf("IP Address: %s\n", ip4addr_ntoa(&iface->ip_addr));
        printf("Netmask: %s\n", ip4addr_ntoa(&iface->netmask));
        printf("Gateway: %s\n", ip4addr_ntoa(&iface->gw));
        // 获取并显示各种天气数据
        printf("\nFetching current weather data...\n");
        // 获取大后天天气（i=3）
        FetchAPI(API_DAILY,ParseDailyWeather,3);
        printf("!!!Current weather: %s %s, Temp_low: %s°C,Temp_high=%s,Temp_low: %d°C,Temp_high: %d°C\n", 
        forecast.weather_state, forecast.weather_code,forecast.temperature_low,forecast.temperature_high,forecast.temperature_low_num,forecast.temperature_high_num);
    }
    char line_Weather[32]={0};
    int ret_Weather;
    OledShowString(0,IDX_0,"DAY3:                 ",1);
    OledShowString(0,IDX_1,"Weather:              ",1);
    ret_Weather=snprintf_s(line_Weather,sizeof(line_Weather),sizeof(line_Weather)-1,"%s             ",forecast.weather_state);
    OledShowString(0,IDX_2,line_Weather,1);
    ret_Weather=snprintf_s(line_Weather,sizeof(line_Weather),sizeof(line_Weather)-1,"temp_high:%s           ",forecast.temperature_high);
    OledShowString(0,IDX_3,line_Weather,1);
    ret_Weather=snprintf_s(line_Weather,sizeof(line_Weather),sizeof(line_Weather)-1,"temp_low:%s            ",forecast.temperature_low);
    OledShowString(0,IDX_4,line_Weather,1);
    OledShowString(0,IDX_5,"                    ",1);
    OledShowString(0,IDX_6,"                    ",1);
    char weather_code_[6];
    char result1[6];
    char result[8];
    int code=atoi(forecast.weather_code);  // 字符串转数字
    sprintf(weather_code_,"%02d",code);  // 格式化为两位数，不足补零
    snprintf(result1,sizeof(result1),"%s%s",weather_code_,forecast.temperature_high);
    snprintf(result,sizeof(result),"%s%s",result1,forecast.temperature_low);
    int ret_uart=hi_uart_write(HI_UART_IDX_2,result,strlen(result));
    if(ret_uart<=0){
        printf("UART_SEND_FAILED\r\n");
    }else{
        printf("UART_SEND_SUCCESSFULLY\r\n");
    }
    sleep(10);
}
//待机显示
static void print_rest(void){
    OledShowString(0,IDX_0,"Have a Good Day!   ",1);
    OledShowString(0,IDX_1,"                      ",1);
    OledShowString(0,IDX_2,"                      ",1);
    OledShowString(0,IDX_3,"                      ",1);
    OledShowString(0,IDX_4,"                      ",1);
    OledShowString(0,IDX_5,"                      ",1);
    OledShowString(0,IDX_6,"                      ",1);
}
//任务主体
static void ProjectTask(void){
    //传感器配置、显示屏配置
    int ret=0;
    uint32_t retval=0;
    float humidity=0.0f;
    float temperature=0.0f;
    float gasSensorResistance=0.0f;
    static char line[32]={0};
    OledInit();
    OledFillScreen(0);
    IoTI2cInit(AHT20_I2C_IDX,AHT20_BAUDRATE);
    IoTGpioInit(BEEP_PIN_NAME);
    retval=hi_io_set_func(BEEP_PIN_NAME,BEEP_PIN_FUNCTION);
    if (retval!=IOT_SUCCESS){
        printf("IoTGpioInit(9) failed, %0X!\n",retval);
    }
    IoTGpioSetDir(BEEP_PIN_NAME,IOT_GPIO_DIR_OUT);
    IoTPwmInit(WIFI_IOT_PWM_PORT_PWM0);
    for(int i=0;i<BEEP_TIMES;i++){
        ret=snprintf_s(line,sizeof(line),sizeof(line)-1,"beep %d/%d",(i+1),BEEP_TIMES);
        if(ret<0){
            continue;
        }
        OledShowString(0,IDX_0,line,1);
        IoTPwmStart(WIFI_IOT_PWM_PORT_PWM0,BEEP_PWM_DUTY,BEEP_PWM_FREQ);
        usleep(BEEP_DURATION*MS_PER_S);
        IoTPwmStop(WIFI_IOT_PWM_PORT_PWM0);
        usleep((MS_PER_S-BEEP_DURATION)*MS_PER_S);
    }
    while(IOT_SUCCESS!=AHT20_Calibrate()){
        printf("AHT20 sensor init failed!\r\n");
        usleep(MS_PER_S);
    }
    //Wifi配置
    WifiErrorCode errCode;
    WifiEvent eventListener = {
        .OnWifiConnectionChanged = OnWifiConnectionChanged,
        .OnWifiScanStateChanged = OnWifiScanStateChanged
    };
    WifiDeviceConfig apConfig = {};
    int netId = -1;
    osDelay(DELAY_TICKS_10);
    errCode = RegisterWifiEvent(&eventListener);
    printf("RegisterWifiEvent: %d\r\n", errCode);
    // 配置要连接的热点的账号密码
    strcpy_s(apConfig.ssid, WIFI_MAX_SSID_LEN, AP_SSID);
    strcpy_s(apConfig.preSharedKey, WIFI_MAX_KEY_LEN, AP_SKEY);
    apConfig.securityType = WIFI_SEC_TYPE_PSK;
    // 打开wifi
    errCode = EnableWifi();
    printf("EnableWifi: %d\r\n", errCode);
    osDelay(DELAY_TICKS_10);
    // 添加热点配置
    errCode = AddDeviceConfig(&apConfig, &netId);
    printf("AddDeviceConfig: %d\r\n", errCode);
    g_connected = 0;
    // 连接热点
    errCode = ConnectTo(netId);
    printf("ConnectTo(%d): %d\r\n", netId, errCode);
    // 等待wifi连接
    while (!g_connected) {
        osDelay(DELAY_TICKS_10);
    }
    printf("WiFi connected!\r\n");
    osDelay(DELAY_TICKS_50);
    //UART配置
    ret=UartInitDevice();
    if(ret!=HI_ERR_SUCCESS){
        printf("UART_FAILED\r\n");
    }else{
        printf("UART2 initialized successfully(TX:GPIO%d,RX:GPIO%d)\n",UART2_TXD,UART2_RXD);
    }
    //主循环
    while(1){
        //UART
        print_rest();
        UartProcess();
        if(ResponseState==1){
            Outdoor_Environment_show();
        }
        else if(ResponseState==2){
            Time_show();
        }
        else if(ResponseState==3){
            GO_OUT();
        }
        else if(ResponseState==4){
            GetWeather_DAY1();
        }
        else if(ResponseState==5){
            GetWeather_DAY2();
        }
        else if(ResponseState==6){
            GetWeather_DAY3();
        }
        else if(ResponseState==7){
            Indoor_Environment_show();
        }
        g_sensorStatus=0;
    }
}
//创建任务
static void ProjectDemo(void)
{
    osThreadAttr_t taskOptions;
    IoTGpioInit(BEEP_PIN_NAME);
    hi_io_set_func(BEEP_PIN_NAME, BEEP_PIN_FUNCTION);
    IoTPwmInit(WIFI_IOT_PWM_PORT_PWM0);
    taskOptions.name="Project";
    taskOptions.attr_bits=0U;
    taskOptions.cb_mem=NULL;
    taskOptions.cb_size=0U;
    taskOptions.stack_mem=NULL;
    taskOptions.stack_size=STACK_SIZE;
    taskOptions.priority=osPriorityNormal;
    Project_Task_ID=osThreadNew((osThreadFunc_t)ProjectTask,NULL,&taskOptions);
    if(Project_Task_ID!=NULL){
        printf("Success_Project\r\n");
    }else{
        printf("Fail_Project\r\n");
    }
}
SYS_RUN(ProjectDemo);