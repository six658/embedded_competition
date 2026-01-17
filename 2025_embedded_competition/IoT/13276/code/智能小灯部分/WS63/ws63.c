#include "ws63.h"

uint8_t ReceiveData[1024];

void WS63_Init(void){
    HAL_UARTEx_ReceiveToIdle_DMA(&huart3, ReceiveData, sizeof(ReceiveData));
    __HAL_DMA_DISABLE_IT(&hdma_usart3_rx, DMA_IT_HT);
}

void WS63_SendDataToLamp(uint8_t* data, uint8_t size){
    HAL_UART_Transmit_DMA(&huart3, data, size);
}
