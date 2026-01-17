#include "ws63.h"

uint8_t receiveData[1024];

uint8_t temp_buf[5];

void WS63_Init(void){
    HAL_UARTEx_ReceiveToIdle_DMA(&huart3, receiveData, sizeof(receiveData));
    __HAL_DMA_DISABLE_IT(&hdma_usart3_rx, DMA_IT_HT);
}

void WS63_SendDataToLamp(uint8_t* data, uint8_t size){
    HAL_UART_Transmit_DMA(&huart3, data, size);
}

// int len = 10;
// printf("%.*s\n", len, receiveData);  // 打印最多 len 个字符
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size){
    if(huart == &huart3){
        printf("接收到的数据为：%s\n", receiveData);
/*=================================LampToHome数据处理区==========================================*/
        if(strstr((char*)receiveData, "fan_on") != NULL){
            printf("fan_on\n");
            Fan_ON();
        }   
        if(strstr((char*)receiveData, "fan_off") != NULL){
            printf("fan_on\n");
            Fan_OFF();
        }
        if(strstr((char*)receiveData, "room_on") != NULL){
            printf("room_on\n");
            LED_ON();
        }   
        if(strstr((char*)receiveData, "room_off") != NULL){
            printf("room_on\n");
            LED_OFF();
        }
/*===============================================================================================*/
        memset(receiveData, 0, 1024);
        HAL_UARTEx_ReceiveToIdle_DMA(&huart3, receiveData, sizeof(receiveData));
        __HAL_DMA_DISABLE_IT(&hdma_usart3_rx, DMA_IT_HT);
    }
}
