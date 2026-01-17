#ifndef __WS63_H
#define __WS63_H

#include <stdio.h>
#include <string.h>
#include "dma.h"
#include "usart.h"

extern DMA_HandleTypeDef hdma_usart3_rx;
extern DMA_HandleTypeDef hdma_usart3_tx;

extern uint8_t ReceiveData[1024];

void WS63_Init(void);
void WS63_SendDataToLamp(uint8_t* data, uint8_t size);

#endif
