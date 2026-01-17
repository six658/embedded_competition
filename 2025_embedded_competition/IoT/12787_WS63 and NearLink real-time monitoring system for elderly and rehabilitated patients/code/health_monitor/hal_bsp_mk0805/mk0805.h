
#ifndef MK0805_H
#define MK0805_H

#include <stdint.h>
#include <stdbool.h>
#include "errcode.h"
#include "uart.h"

#ifdef __cplusplus
extern "C" {
#endif


#define ERRCODE_GPIO_ERROR         (ERRCODE_FAIL + 0x100)
#define ERRCODE_UART_ERROR         (ERRCODE_FAIL + 0x101)
#define ERRCODE_NOT_INIT           (ERRCODE_FAIL + 0x102)
#define ERRCODE_TIMEOUT            (ERRCODE_FAIL + 0x103)
#define ERRCODE_DATA_ERROR         (ERRCODE_FAIL + 0x104)


#define MK0805_UART_BUS            UART_BUS_2   
#define MK0805_BAUD_RATE           115200       
#define MK0805_DATA_BITS           UART_DATA_BIT_8  
#define MK0805_STOP_BITS           UART_STOP_BIT_1  
#define MK0805_PARITY              UART_PARITY_NONE 


#define MK0805_TX_PIN              GPIO_08      
#define MK0805_RX_PIN              GPIO_07      


#define MK0805_FRAME_HEADER        0xFD        
#define MK0805_FRAME_LENGTH        6           
#define MK0805_CMD_LENGTH          6           


typedef struct {
    uint8_t systolic;   
    uint8_t diastolic;  
    uint8_t heartRate;  
} mk0805_data_t;



errcode_t mk0805_init(void);


errcode_t mk0805_deinit(void);


errcode_t mk0805_request_data(void);


errcode_t mk0805_receive_data(mk0805_data_t *data, uint32_t timeout);


errcode_t mk0805_parse_data(const uint8_t *buffer, uint16_t length, mk0805_data_t *data);


bool mk0805_is_data_valid(const mk0805_data_t *data);


errcode_t mk0805_get_last_valid_data(mk0805_data_t *data);


errcode_t mk0805_register_data_callback(void (*callback)(mk0805_data_t *data));

#ifdef __cplusplus
}
#endif

#endif 
