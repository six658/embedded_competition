#ifndef __PSTWO_H
#define __PSTWO_H
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdint.h>
#include "hi_spi.h"


//These are our button constants
#define PSB_SELECT      1
#define PSB_L3          2
#define PSB_R3          3
#define PSB_START       4
#define PSB_PAD_UP      5
#define PSB_PAD_RIGHT   6
#define PSB_PAD_DOWN    7
#define PSB_PAD_LEFT    8
#define PSB_L2          9
#define PSB_R2          10
#define PSB_L1          11
#define PSB_R1          12
#define PSB_GREEN       13
#define PSB_RED         14
#define PSB_BLUE        15
#define PSB_PINK        16
#define PSB_TRIANGLE    13
#define PSB_CIRCLE      14
#define PSB_CROSS       15
#define PSB_SQUARE      26

void PS2_gpio_Init(void);
void PS2_Cmd(uint8_t cmd);
void PS2_Read(hi_spi_idx id);
uint8_t PS2_DataKey(void);
void PS2_DataClear(void);

#endif

