#ifndef COMPONENT_H__
#define COMPONENT_H__


#include "app_init.h"   //app入口函数库
#include "common_def.h" //std_int
#include "stdint.h"
#include <stdio.h>
/***************LOG************************/
#define DEBUG_LOG 1

#define sle_print(fmt, args...)                 \
    do                                          \
    {                                           \
        if (DEBUG_LOG == 1)                     \
        {                                       \
        osal_printk(fmt, ##args);               \
        }                                       \
        \                    
                       \
    } while (0)


//**********************数制转换****************************/
uint16_t convert2BToUint16(const uint8_t Bytes[2]) ;
uint32_t convert4BToUint32(const uint8_t Bytes[4]) ;
uint64_t convert8BToUint64(const uint8_t buffer[sizeof(uint64_t)]);
void convertUint64To6B(uint64_t value, uint8_t result[6]);
void convertUint16To2B(uint16_t value, uint8_t *num);

void mac_to_str_A(uint8_t *mac_str,uint8_t *mac,uint8_t mac_str_size);
void mac_to_str_a(uint8_t *mac_str,uint8_t *mac,uint8_t mac_str_size);
void hexstr_to_bytes(const char* hexString, uint8_t* bytes, uint8_t length);
uint32_t bytes_to_num(uint8_t num[], size_t size) ;
uint8_t print_double(double double_num ,uint8_t *double_str );
#endif