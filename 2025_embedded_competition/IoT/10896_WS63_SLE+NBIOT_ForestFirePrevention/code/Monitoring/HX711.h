#ifndef __HX711_H
#define __HX711_H

void Get_Weight(void);
void Get_MP(void);
unsigned long HX711_Read(void);
void HX711_Init(void);
float HX711_ReadData(void);

#endif
