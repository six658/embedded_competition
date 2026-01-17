#ifndef CLOUD_STRING_DECODE_H
#define CLOUD_STRING_DECODE_H
typedef struct {
    unsigned char mode;
    unsigned char temp_1;
    unsigned short water_1;
    unsigned char temp_2;
    unsigned short water_2;
    unsigned char temp_3;
    unsigned short water_3;
    unsigned char powder;
    float speed;
    unsigned char split;
}make_coffee_struct;

#endif