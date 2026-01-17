#ifndef HX_711_H
#define HX_711_H

#define GapValue 430

#define HX711_SCK IOT_IO_NAME_GPIO_13
#define HX711_DT IOT_IO_NAME_GPIO_14


void Init_Hx711(void);
unsigned long HX711_Read(void);
void Get_Maopi(void);
long Get_Weight(void);
uint8_t getLevel(unsigned int id);


#endif