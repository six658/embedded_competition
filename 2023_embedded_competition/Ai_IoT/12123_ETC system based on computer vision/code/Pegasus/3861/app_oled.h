/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef APP_OLED_H
#define APP_OLED_H
typedef enum {
    HI_GPIO_0 = 0,
    HI_GPIO_1,
    HI_GPIO_2,
    HI_GPIO_3,
    HI_GPIO_4,
    HI_GPIO_5,
    HI_GPIO_6,
    HI_GPIO_7,
    HI_GPIO_8,
    HI_GPIO_9,
    HI_GPIO_10,
    HI_GPIO_11,
    HI_GPIO_12,
    HI_GPIO_13,
    HI_GPIO_14
} HiGpioNum;
typedef enum {
    HI_I2C_SDA_SCL = 6,
} HiI2cConfig;

extern  unsigned char mString[];
extern  unsigned char mStr1[];
extern unsigned char CopyString[];
unsigned char DelayCheckKey(unsigned int delayTime);
void OledShowStr(unsigned char x, unsigned char y, unsigned char *chr, unsigned char charSize);
void OledPositionCleanScreen(unsigned char fillData, unsigned char line, unsigned char pos, unsigned char len);
unsigned int OledInit(void);
void firstpage(void);
void second(unsigned long Weight_sw,const unsigned char* extractedValues);
void witecarnumber(const unsigned char* extractValues, char* mString);
#endif