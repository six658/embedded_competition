#include "chuangan.h"

uint8_t i = 1; //加湿状态 1:常通 ; 2:间隔通 ; 3: 关闭

uint16_t zhi = 0;
uint16_t turang(void)
{
    uint16_t data_01= 0;
    uapi_adc_init(ADC_CLOCK_500KHZ);  
    uapi_adc_power_en(AFE_SCAN_MODE_MAX_NUM, true); 
    uapi_adc_open_channel(0);
    adc_port_read(0,&data_01);
    //osal_mdelay(1000);
    //osal_msleep(10000);
    osal_printk("turangshidu: %d mv\r\n",data_01);
    uapi_adc_deinit();
    return data_01;
}

uint16_t yushui(void)
{
    uint16_t data_02= 0;
    uapi_adc_init(ADC_CLOCK_500KHZ);  
    uapi_adc_power_en(AFE_SCAN_MODE_MAX_NUM, true); 
    uapi_adc_open_channel(1);
    adc_port_read(1,&data_02);
    //osal_mdelay(1000);
    //osal_msleep(10000);
    osal_printk("yushui: %d mv\r\n",data_02);
    uapi_adc_deinit();
    return data_02;
}



uint16_t MQ2_co2(void)
{
    uint16_t data_03= 0;
    uapi_adc_init(ADC_CLOCK_500KHZ);  
    uapi_adc_power_en(AFE_SCAN_MODE_MAX_NUM, true); 
    uapi_adc_open_channel(2);
    adc_port_read(2,&data_03);
    //osal_mdelay(1000);
    //osal_msleep(10000);
    osal_printk("MQ2: %d mv\r\n",data_03);
    uapi_adc_deinit();
    return data_03;
}




uint16_t yangguang(void)
{
    uint16_t data_04= 0;
    uapi_adc_init(ADC_CLOCK_500KHZ);  
    uapi_adc_power_en(AFE_SCAN_MODE_MAX_NUM, true); 
    uapi_adc_open_channel(3);
    adc_port_read(3,&data_04);
    //osal_mdelay(1000);
    //osal_msleep(10000);
    osal_printk("yangguang: %d mv\r\n",data_04);
    uapi_adc_deinit();
    return data_04;
}


void OLED_chuanganqi(void)
{
    uapi_pin_set_mode(CONFIG_I2C_SCL_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    uapi_pin_set_mode(CONFIG_I2C_SDA_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    uint32_t baudrate = I2C_SET_BANDRATE;
    uint32_t hscode = I2C_MASTER_ADDR;
    errcode_t ret = uapi_i2c_master_init(1, baudrate, hscode);
    if (ret != 0) {
        printf("i2c init failed, ret = %0x\r\n", ret);
    }
    uint16_t data_10 = 0;
    uint16_t data_11 = 0;
    uint16_t data_12 = 0;
    uint16_t data_13 = 0;
    uint32_t retval = 0;
    float temp = 0.0f;
    float humi = 0.0f;
    static char templine[32] = {0};
    static char humiline[32] = {0};

    static char RainfallRate[32] = {0};
    static char turangshi[32] = {0};
    static char MQ2shu[32] = {0};
    static char yangguangzhi[32] = {0};
    
    data_10 = turang();
    data_11 = yushui();
    data_12 = MQ2_co2();
    data_13 = yangguang();
    retval = AHT20_StartMeasure();
    retval = AHT20_GetMeasureResult(&temp, &humi);

    uint16_t vlaue_0 = 100 - (data_10*100 / 4095);
    uint16_t vlaue_1 = 100 - (data_11*100 / 4095);
    uint16_t vlaue_2 = data_12*100 / 4095;
    uint16_t vlaue_3 = 100 - (data_13*100 / 4095);


    //ret = sprintf(turangshi,"soilmoisture:%dPct", vlaue_0);

    //ret = sprintf(RainfallRate,"RainfallRate:%dPct", vlaue_1);

    //ret = sprintf(MQ2shu,"SmokeLevel:%dppm",vlaue_2);

    //ret = sprintf(yangguangzhi,"Illuminance:%dCd", vlaue_3);

    ssd1306_Init();
    ssd1306_Fill(Black);
    ssd1306_SetCursor(0, 0);
    ret = sprintf(turangshi,"soilmoisture:%dPct", vlaue_0);
    ssd1306_DrawString(turangshi, Font_7x10, White);

    ssd1306_SetCursor(0, 10);
    ret = sprintf(RainfallRate,"RainfallRate:%dPct", vlaue_1);
    ssd1306_DrawString(RainfallRate, Font_7x10, White);

 
    ssd1306_SetCursor(0, 20);
    ret = sprintf(yangguangzhi,"Illuminance:%dCd", vlaue_3);
    ssd1306_DrawString(yangguangzhi, Font_7x10, White);

    ssd1306_SetCursor(0, 30);
    ret = sprintf(MQ2shu,"SmokeLevel:%dppm",vlaue_2);
    ssd1306_DrawString(MQ2shu, Font_7x10, White);
    while (AHT20_Calibrate() != 0) {
        printf("AHT20 sensor init failed!\r\n");
        osal_mdelay(100); // 10ms在判断设备是否复位成功
    }
    ssd1306_SetCursor(0, 40);
    retval = AHT20_StartMeasure();
    printf("AHT20_StartMeasure: %d\r\n", retval);
    if (retval != 0) {
        printf("get humidity data failed!\r\n");
    }

    ret = sprintf(templine, "temp:%.2f", temp);
    ssd1306_DrawString(templine , Font_7x10, White);

    ssd1306_SetCursor(0, 50);
    ret = sprintf(humiline, "hum: %.2f", humi);
    ssd1306_DrawString(humiline, Font_7x10, White);

    printf("temp = %s, humi = %s\r\n", templine, humiline);
    ssd1306_UpdateScreen();

}

void chuanganq_driver(uint16_t turang_data,uint16_t yushui_data,uint16_t mq2_data,uint16_t yangguang_data,uint32_t wendudata,uint32_t shidudata)
{
    uint16_t data_1;
    uint16_t data_2;
    uint16_t data_3;
    uint16_t data_4;
    float temp = 0.0f;
    float humi = 0.0f;
    AHT20_Calibrate();
    AHT20_StartMeasure();
    AHT20_GetMeasureResult(&temp, &humi);
    data_1 = turang();
    data_2 = yushui();
    data_3 = MQ2_co2();
    data_4 = yangguang();
    
    uint16_t vlaue_0 = data_1*100 / 4095;
    uint16_t vlaue_1 = data_2*100 / 4095;
    uint16_t vlaue_2 = data_3*100 / 4095;
    uint16_t vlaue_3 = data_4*100 / 4095;
    if(((100-vlaue_0) <= turang_data) || (vlaue_2 >= mq2_data))
    {
        uapi_gpio_init();
        uapi_gpio_set_dir(0,GPIO_DIRECTION_OUTPUT);
        uapi_gpio_set_val(0,1);
        uapi_gpio_deinit();   
    }
    else{
        uapi_gpio_init();
        uapi_gpio_set_dir(0,GPIO_DIRECTION_OUTPUT);
        uapi_gpio_set_val(0,0);
        uapi_gpio_deinit();   
    }
    if((100-vlaue_1) >= yushui_data)
    {
        uapi_gpio_init();
        uapi_gpio_set_dir(1,GPIO_DIRECTION_OUTPUT);
        uapi_gpio_set_val(1,1);
        uapi_gpio_deinit();   
    }
    else{
        uapi_gpio_init();
        uapi_gpio_set_dir(1,GPIO_DIRECTION_OUTPUT);
        uapi_gpio_set_val(1,0);
        uapi_gpio_deinit();   
    }
    if(vlaue_2 >= mq2_data)
    {
        uapi_gpio_init();
        uapi_gpio_set_dir(2,GPIO_DIRECTION_OUTPUT);
        uapi_gpio_set_val(2,1);
        uapi_gpio_deinit();   
    }
    else{
        uapi_gpio_init();
        uapi_gpio_set_dir(2,GPIO_DIRECTION_OUTPUT);
        uapi_gpio_set_val(2,0);
        uapi_gpio_deinit();   
    }
    if((100-vlaue_3) <= yangguang_data)
    {
        uapi_gpio_init();
        uapi_gpio_set_dir(3,GPIO_DIRECTION_OUTPUT);
        uapi_gpio_set_val(3,0);
        uapi_gpio_deinit();   
    }
    else{
        uapi_gpio_init();
        uapi_gpio_set_dir(3,GPIO_DIRECTION_OUTPUT);
        uapi_gpio_set_val(3,1);
        uapi_gpio_deinit();   
    }
    if(temp <= wendudata) 
    {
        uapi_gpio_init();
        uapi_gpio_set_dir(6,GPIO_DIRECTION_OUTPUT);
        uapi_gpio_set_val(6,1);
        uapi_gpio_deinit();   
    }
    else{
        uapi_gpio_init();
        uapi_gpio_set_dir(6,GPIO_DIRECTION_OUTPUT);
        uapi_gpio_set_val(6,0);
        uapi_gpio_deinit();   
    }
    if((humi >= shidudata) && (humi <= 64.0))
    { 
        uapi_gpio_init();
        uapi_gpio_set_dir(11,GPIO_DIRECTION_OUTPUT);
        if(i == 1)
        {
            uapi_gpio_set_val(11,1);
            osal_mdelay(200);
            uapi_gpio_set_val(11,0);
            osal_mdelay(1000);
            uapi_gpio_set_val(11,1);
            osal_mdelay(200);
            uapi_gpio_set_val(11,0);
            i = 3;
        }
        else if(i == 2)
        {
            uapi_gpio_set_val(11,1);
            osal_mdelay(200);
            uapi_gpio_set_val(11,0);
            i = 3;
        }
        else if(i == 3)
        {
            uapi_gpio_set_val(11,0);
        }
        uapi_gpio_set_dir(12,GPIO_DIRECTION_OUTPUT);
        uapi_gpio_set_val(12,0);
        uapi_gpio_deinit();   
    }
    else if(humi > 64.0)
    {  //开风扇  humi >= 60.0
        uapi_gpio_init();
        uapi_gpio_set_dir(12,GPIO_DIRECTION_OUTPUT);//12除湿风扇11加湿器
        uapi_gpio_set_val(12,1);
        uapi_gpio_set_dir(11,GPIO_DIRECTION_OUTPUT);
        if(i == 1)
        {
            uapi_gpio_set_val(11,1);
            osal_mdelay(200);
            uapi_gpio_set_val(11,0);
            osal_mdelay(1000);
            uapi_gpio_set_val(11,1);
            osal_mdelay(200);
            uapi_gpio_set_val(11,0);
            i = 3;
        }
        else if(i == 2)
        {
            uapi_gpio_set_val(11,1);
            osal_mdelay(200);
            uapi_gpio_set_val(11,0);
            i = 3;
        }
        else if(i == 3)
        {
            uapi_gpio_set_val(11,0);
        }
        //uapi_gpio_deinit();   
    }
    else if(humi < shidudata)
    {  //开加湿器  humi <= shidudata
        uapi_gpio_init();
        uapi_gpio_set_dir(11,GPIO_DIRECTION_OUTPUT);//12除湿风扇11加湿器
        if(i != 1)
        {
            uapi_gpio_set_val(11,1);
            osal_mdelay(200);
            uapi_gpio_set_val(11,0);
        }
        uapi_gpio_set_dir(12,GPIO_DIRECTION_OUTPUT);
        uapi_gpio_set_val(12,0);
        uapi_gpio_deinit();  
        i = 1; 
    }

}