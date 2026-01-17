#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifiiot_flash.h"
#include "temperature.h"
#include "project.h"
//flash地址0x400000 - 0x600000


unsigned char buff[4] = {0};

void in_flash_read(uint32_t addr,uint8_t *buf,uint16_t len)
{
    FlashRead(addr-0x400000,len,(uint8_t*)buf);
}
void in_flash_write(uint32_t addr,uint8_t *buf,uint16_t len)
{
    //参数1是flash偏移量
    FlashWrite(addr-0x400000,len,(uint8_t*)buf,1);
}

void Data_flash_change(void)
{

    buff[0] = (unsigned char)(PH.SET * 100);
    buff[1] =(unsigned char)(PH.SET * 100/256);

    buff[2] = (unsigned char)OPR.SET;
    buff[3] = (unsigned char)(OPR.SET/256);
    //1.初始化flash硬件，并读取ID、容量等
    for(int i = 0;i<4;i++)
    {
//        printf("TEXT_Buffer[%d] = %d\n",i,buff[i]);
    }
    //初始化flash硬件，并读取ID、容量等

    //2.写数据
    in_flash_write(0x600000-200,(uint8_t*)buff,4);
    
}

void READ_FLASH(void)
{
    //1.初始化flash硬件，并读取ID、容量等

    //3.读数据
    in_flash_read(0x600000-200,(uint8_t*)buff,200);
    printf("flash read\n");
    if(buff[1]>128)buff[1]=buff[1]-1;
    PH.SET         = (float)(buff[0]|buff[1]<<8);
    if(PH.SET>5000)PH.SET=PH.SET-65535;

    if(buff[3]>128)buff[3]=buff[3]-1;
    OPR.SET        = buff[2]|buff[3]<<8;
    if(OPR.SET>5000)OPR.SET=OPR.SET-65535;

/*
	printf("PH.DAY_H %f\n",PH.DAY_H);
	printf("PH.DAY_L %f\n",PH.DAY_L);
	printf("PH.NIG_H %f\n",PH.NIG_H);
	printf("PH.NIG_L %f\n",PH.NIG_L);
	printf("PH.SET %f\n",PH.SET);
	printf("WENDU_SET %d\n",WENDU_SET);
	printf("OPR.SET %d\n",OPR.SET);
	printf("PH.DAY_BEGIN %d\n",PH.DAY_BEGIN);
	printf("PH.DAY_END %d\n",PH.DAY_END);
	printf("PH.NIGHT_BEGIN %d\n",PH.NIGHT_BEGIN);
	printf("PH.NIGHT_END %d\n",PH.NIGHT_END);
*/

    PH.SET = PH.SET/100;
    for(int i = 0;i<16;i++)
    {
        //printf("RT_Buffer[%d] = %d\n",i,buff[i]);
    }
}
