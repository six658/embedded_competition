#ifndef MQ_H
#define MQ_H

typedef struct {
    float Mq2_value;     
    float Mq7_value;     
    float Mq2_value_Th;        
    float Mq7_value_Th;      
} Mq_data;

float MQ2_GetPPM(uint16_t ADC_vol);
float MQ7_GetPPM(uint16_t ADC_vol);
#endif