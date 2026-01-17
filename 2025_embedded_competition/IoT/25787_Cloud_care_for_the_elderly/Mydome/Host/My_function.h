#ifndef MY_FUNCTION_H
#define MY_FUNCTION_H


typedef enum{
   measure_body_temperature,
   measure_blood_pressure,
   seek_help,
   Mqtt_pub_dat,
   _none
}Key_function;

typedef struct {
    uint16_t high_pressure;
    uint16_t low_pressure; 
} blood_pressure_data;

void Key_Init(gpio_callback_t Key1callback,gpio_callback_t Key2callback,gpio_callback_t Key3callback);
void Uart2_init(void);
void Clear_Rx_buf(void);
int Get_Body_Temp(uint8_t *data, size_t len, uint16_t *BodyTemp);
void Blood_Init(void);
int Get_Blood_data(blood_pressure_data *data);
#endif