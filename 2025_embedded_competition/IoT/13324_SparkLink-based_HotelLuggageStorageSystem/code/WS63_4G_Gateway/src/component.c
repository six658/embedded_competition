
#include "component.h"
uint32_t convert4BToUint32(const uint8_t Bytes[4]) {
    uint32_t num_32 = 0;
    if(Bytes != NULL)
    {    num_32 = (Bytes[0] << 24) |
        (Bytes[1] << 16) |
        (Bytes[2] << 8)  |
        (Bytes[3] << 0);
    }

    return num_32;
}

uint16_t convert2BToUint16(const uint8_t Bytes[2]) {
    uint16_t  num_16 = 0;
    if(Bytes != NULL)
    {
        num_16 = (Bytes[0] << 8) |
        (Bytes[1] << 0);
    }

    return num_16;
}



uint64_t convert8BToUint64(const uint8_t buffer[sizeof(uint64_t)])
{
    uint64_t result = 0;
    for (size_t i = 0; i < sizeof(uint64_t); ++i) {
        result = (result << 8) | buffer[i];
    }
    return result;
}


void convertUint64To6B(uint64_t value, uint8_t result[6])
{
    // 提取低 48 位，并存储到 uint8_t 数组中
    for (int i = 0; i < 6; ++i)
    {
        result[i] = (value >> (8 * (5 - i))) & 0xFF;
    }
}

void convertUint16To2B(uint16_t value, uint8_t *num)
{
    num[0] = (value >> 8) & 0xFF; // 获取高8位
    num[1] = value & 0xFF;        // 获取低8位
}

void mac_to_str_A(uint8_t *mac_str,uint8_t *mac,uint8_t mac_str_size)
{
    for (int i = 0; i < 6; i++) {
        sprintf((char *)mac_str + i * 2, "%02X", mac[i]); // 使用 %02X 输出大写
    }
}

void mac_to_str_a(uint8_t *mac_str,uint8_t *mac,uint8_t mac_str_size)
{
    for (int i = 0; i < 6; i++) {
        sprintf((char *)mac_str + i * 2, "%02x", mac[i]); 
    }
}

void hexstr_to_bytes(const char* hexString, uint8_t* bytes, uint8_t length) {
    for (uint8_t i = 0; i < length; ++i) {
        sscanf(hexString + i * 2, "%2hhx", &bytes[i]);
    }
}

uint32_t bytes_to_num(uint8_t num[], size_t size) {
    uint32_t decimal = 0;
    for (size_t i = 0; i < size; ++i) {
        decimal = (decimal << 8) | num[i];
    }
    return decimal;
}


uint8_t print_double(double double_num ,uint8_t *double_str )
{
     
    sprintf(double_str, "%.4f", double_num); 
    // sle_print("double_num:%s\r\n", double_str);
    return strlen(double_str);
}