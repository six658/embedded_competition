#ifndef BSP_HX711_H
#define BSP_HX711_H

#define GapValue 430

#define HX711_SCK IOT_IO_NAME_GPIO_7
#define HX711_DT IOT_IO_NAME_GPIO_5


void Init_Hx711(void);
unsigned long HX711_Read(void);
void Get_Maopi(void);
long Get_Weight(void);
uint8_t getLevel(unsigned int id);


#endif