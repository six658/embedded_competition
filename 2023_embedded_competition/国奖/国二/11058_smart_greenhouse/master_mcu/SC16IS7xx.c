
#include <SC16IS7xx.h>
#include "SC16IS7xxConf.h"
#include "hi_i2c.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>

#define SC16IS7XX_DEVICE_ADDR_1   0x9A
#define SC16IS7XX_DEVICE_ADDR_2   0x90
uint8_t sc16is7xxRegRead_1 (uint8_t   ucReg, uint8_t   ucChannel, uint8_t  *pucDat_1,uint8_t   ucNum)
{
uint8_t subAddr;        
#if __SPI_I2C

    /*****������Ӧ��������*****/    
    return TRUE;
    
#else
    if (!ucNum) {
        return 0;
    }
    subAddr = (ucReg << 3) | (ucChannel << 1);
    hi_i2c_data i2c_data;
    i2c_data.send_buf = (hi_u8*)&subAddr;
    i2c_data.send_len = 1;
    i2c_data.receive_len = ucNum;
    i2c_data.receive_buf = pucDat_1;
    uint32_t  retval= hi_i2c_writeread(HI_I2C_IDX_0, SC16IS7XX_DEVICE_ADDR_1, &i2c_data);
    if (retval != HI_ERR_SUCCESS) {
        printf("I2cWrite(%02X) failed, %0X!\n", pucDat_1[0], retval);
        return retval;
    }
    return HI_ERR_SUCCESS;                             
#endif
}
uint8_t sc16is7xxRegRead_2 (uint8_t   ucReg, uint8_t   ucChannel, uint8_t  *pucDat_1,uint8_t   ucNum)
{
uint8_t subAddr;        
#if __SPI_I2C

    /*****������Ӧ��������*****/    
    return TRUE;
    
#else
    if (!ucNum) {
        return 0;
    }
    subAddr = (ucReg << 3) | (ucChannel << 1);
    hi_i2c_data i2c_data;
    i2c_data.send_buf = (hi_u8*)&subAddr;
    i2c_data.send_len = 1;
    i2c_data.receive_len = ucNum;
    i2c_data.receive_buf = pucDat_1;
    uint32_t  retval= hi_i2c_writeread(HI_I2C_IDX_0, SC16IS7XX_DEVICE_ADDR_2, &i2c_data);
    if (retval != HI_ERR_SUCCESS) {
        printf("I2cWrite(%02X) failed, %0X!\n", pucDat_1[0], retval);
        return retval;
    }
    return HI_ERR_SUCCESS;                             
#endif
}
uint8_t sc16is7xxRegWrite_1 (uint8_t   ucReg,uint8_t   ucChannel,uint8_t  *pucDat_1,uint8_t   ucNum)
{
uint8_t subAddr;
uint8_t i=0;
#if __SPI_I2C

    /*****������Ӧ��������*****/    
    return TRUE;
#else
    if (!ucNum) {
        return 0;
    }
    subAddr = (ucReg << 3) | (ucChannel << 1);
    uint8_t pucDat[30]={0,};
    hi_i2c_data data = { 0 };
    for(i=0;i<ucNum+1;i++)
    {
      if(i==0)
      {pucDat[i]=subAddr ;
      }
      else{
        pucDat[i]=pucDat_1[i-1];
      }    
    }
    data.send_buf = pucDat;
    data.send_len = ucNum+1;
    uint32_t retval = hi_i2c_write(HI_I2C_IDX_0, SC16IS7XX_DEVICE_ADDR_1, &data);
   if (retval != HI_ERR_SUCCESS) {
        printf("I2cRead() failed, %0X!\n", retval);
        return retval;
    }
#endif
}
uint8_t sc16is7xxRegWrite_2 (uint8_t   ucReg,uint8_t   ucChannel,uint8_t  *pucDat_1,uint8_t   ucNum)
{
uint8_t subAddr;
uint8_t i=0;
#if __SPI_I2C

    /*****������Ӧ��������*****/    
    return TRUE;
#else
    if (!ucNum) {
        return 0;
    }
    printf("1\n");
    subAddr = (ucReg << 3) | (ucChannel << 1);
    uint8_t pucDat[30]={0,};
    hi_i2c_data data = { 0 };
    for(i=0;i<ucNum+1;i++)
    {
      if(i==0)
      {pucDat[i]=subAddr ;
      }
      else{
        pucDat[i]=pucDat_1[i-1];
      }    
    }
    data.send_buf = pucDat;
    data.send_len = ucNum+1;
    uint32_t retval = hi_i2c_write(HI_I2C_IDX_0, SC16IS7XX_DEVICE_ADDR_2, &data);
   if (retval != HI_ERR_SUCCESS) {
        printf("I2cRead() failed, %0X!\n", retval);
        return retval;
    }
#endif
}
void sc16is7xxDataRead_1 (uint8_t ucChannel, uint8_t* pucDat, uint8_t ucNum)
{
  sc16is7xxRegRead_1(SC16IS7XX_RHR, ucChannel, pucDat, ucNum); /* �������� */
}
void sc16is7xxDataRead_2 (uint8_t ucChannel, uint8_t* pucDat, uint8_t ucNum)
{
  sc16is7xxRegRead_2(SC16IS7XX_RHR, ucChannel, pucDat, ucNum); /* �������� */
}
void sc16is7xxDataWrite_1 (uint8_t ucChannel, uint8_t* pucDat, uint8_t ucNum)
{
  sc16is7xxRegWrite_1(SC16IS7XX_THR, ucChannel, pucDat, ucNum); /* �������� */
}
void sc16is7xxDataWrite_2 (uint8_t ucChannel, uint8_t* pucDat, uint8_t ucNum)
{
  sc16is7xxRegWrite_2(SC16IS7XX_THR, ucChannel, pucDat, ucNum); /* �������� */
}
void sc16is7xxInit_1(uint16_t bps,uint16_t channel)
{
  uint8_t ucTmp = 0x80;
  bps = SC16IS7XX_FXTAL / bps / 16;        
  if(channel == SC16IS7XX_CHA)
  {
    sc16is7xxRegWrite_1(SC16IS7XX_LCR, SC16IS7XX_CHA, &ucTmp, 1); /* LCR[7] ��������ʹ�� ������������Ĵ��� */
    ucTmp = (uint8_t)(bps >> 8);
    sc16is7xxRegWrite_1(SC16IS7XX_DLH, SC16IS7XX_CHA, &ucTmp, 1); /* ���ò����� ��λ */
    ucTmp = (uint8_t)bps;
    sc16is7xxRegWrite_1(SC16IS7XX_DLL, SC16IS7XX_CHA, &ucTmp, 1); /* ���ò����� ��λ */
    ucTmp = 0x03;                                               /* 8λ���� 1λֹͣ ����żУ�� */
    sc16is7xxRegWrite_1(SC16IS7XX_LCR, SC16IS7XX_CHA, &ucTmp, 1); /* ��������ͨѶ��ʽ */
    ucTmp = 0x07;
    sc16is7xxRegWrite_1(SC16IS7XX_FCR, SC16IS7XX_CHA, &ucTmp, 1); /* ʹ��RX TX FIFO */
  
    ucTmp = 0x01;                                               /*ʹ�� ���ձ���Ĵ����ж� ������״̬�ж� */                                                                                                                                  
    sc16is7xxRegWrite_1(SC16IS7XX_IER, SC16IS7XX_CHA, &ucTmp, 1); /* ʹ��RX TX FIFO */
    //return TRUE;
  }
  else if(channel == SC16IS7XX_CHB)
  {
    sc16is7xxRegWrite_1(SC16IS7XX_LCR, SC16IS7XX_CHB, &ucTmp, 1); /* LCR[7] ��������ʹ�� ������������Ĵ��� */
    ucTmp = (uint8_t)(bps >> 8);
    sc16is7xxRegWrite_1(SC16IS7XX_DLH, SC16IS7XX_CHB, &ucTmp, 1); /* ���ò����� ��λ */
    ucTmp = (uint8_t)bps;
    sc16is7xxRegWrite_1(SC16IS7XX_DLL, SC16IS7XX_CHB, &ucTmp, 1); /* ���ò����� ��λ */
  
    ucTmp = 0x03;                                               /* 8λ���� 1λֹͣ ����żУ�� */
    sc16is7xxRegWrite_1(SC16IS7XX_LCR, SC16IS7XX_CHB, &ucTmp, 1); /* ��������ͨѶ��ʽ */
    
    ucTmp = 0xc7;
    sc16is7xxRegWrite_1(SC16IS7XX_FCR, SC16IS7XX_CHB, &ucTmp, 1); /* ʹ��RX TX FIFO RX������56byte TXΪ8�ֽ�*/
  
    ucTmp = 0x01;                                               /*ʹ�� ���ձ���Ĵ����ж�  ������״̬�ж� */                                                                         
    sc16is7xxRegWrite_1(SC16IS7XX_IER, SC16IS7XX_CHB, &ucTmp, 1); /* ʹ��RX TX FIFO */
    //return TRUE;
  }
  //else 
    //return FALSE;
}
void sc16is7xxInit_2(uint16_t bps,uint16_t channel)
{
  uint8_t ucTmp = 0x80;
  bps = SC16IS7XX_FXTAL / bps / 16;        
  if(channel == SC16IS7XX_CHA)
  {
    sc16is7xxRegWrite_2(SC16IS7XX_LCR, SC16IS7XX_CHA, &ucTmp, 1); /* LCR[7] ��������ʹ�� ������������Ĵ��� */
    ucTmp = (uint8_t)(bps >> 8);
    sc16is7xxRegWrite_2(SC16IS7XX_DLH, SC16IS7XX_CHA, &ucTmp, 1); /* ���ò����� ��λ */
    ucTmp = (uint8_t)bps;
    sc16is7xxRegWrite_2(SC16IS7XX_DLL, SC16IS7XX_CHA, &ucTmp, 1); /* ���ò����� ��λ */
    ucTmp = 0x03;                                               /* 8λ���� 1λֹͣ ����żУ�� */
    sc16is7xxRegWrite_2(SC16IS7XX_LCR, SC16IS7XX_CHA, &ucTmp, 1); /* ��������ͨѶ��ʽ */
    ucTmp = 0x07;
    sc16is7xxRegWrite_2(SC16IS7XX_FCR, SC16IS7XX_CHA, &ucTmp, 1); /* ʹ��RX TX FIFO */
  
    ucTmp = 0x01;                                               /*ʹ�� ���ձ���Ĵ����ж� ������״̬�ж� */                                                                                                                                  
    sc16is7xxRegWrite_2(SC16IS7XX_IER, SC16IS7XX_CHA, &ucTmp, 1); /* ʹ��RX TX FIFO */
    //return TRUE;
  }
  else if(channel == SC16IS7XX_CHB)
  {
    sc16is7xxRegWrite_2(SC16IS7XX_LCR, SC16IS7XX_CHB, &ucTmp, 1); /* LCR[7] ��������ʹ�� ������������Ĵ��� */
    ucTmp = (uint8_t)(bps >> 8);
    sc16is7xxRegWrite_2(SC16IS7XX_DLH, SC16IS7XX_CHB, &ucTmp, 1); /* ���ò����� ��λ */
    ucTmp = (uint8_t)bps;
    sc16is7xxRegWrite_2(SC16IS7XX_DLL, SC16IS7XX_CHB, &ucTmp, 1); /* ���ò����� ��λ */
  
    ucTmp = 0x03;                                               /* 8λ���� 1λֹͣ ����żУ�� */
    sc16is7xxRegWrite_2(SC16IS7XX_LCR, SC16IS7XX_CHB, &ucTmp, 1); /* ��������ͨѶ��ʽ */
    
    ucTmp = 0xc7;
    sc16is7xxRegWrite_2(SC16IS7XX_FCR, SC16IS7XX_CHB, &ucTmp, 1); /* ʹ��RX TX FIFO RX������56byte TXΪ8�ֽ�*/
  
    ucTmp = 0x01;                                               /*ʹ�� ���ձ���Ĵ����ж�  ������״̬�ж� */                                                                         
    sc16is7xxRegWrite_2(SC16IS7XX_IER, SC16IS7XX_CHB, &ucTmp, 1); /* ʹ��RX TX FIFO */
    //return TRUE;
  }
  //else 
    //return FALSE;
}
 void  UART_expend_init_1()        //UART扩展模块的GPIO初始化：无外部中断；初始电平为0
 {
    uint8_t x=0xff;
    x=0xff;               //设置输出方向为输出
   sc16is7xxRegWrite_1(SC16IS7XX_IODIR, SC16IS7XX_CHA, &x, 1);
   x=0x00;               //设置初始电平为0
   sc16is7xxRegWrite_1(SC16IS7XX_IOSTATE, SC16IS7XX_CHA, &x, 1);
   x=0x00;               //失能引脚中断
   sc16is7xxRegWrite_1(SC16IS7XX_IOINTENA, SC16IS7XX_CHA, &x, 1);
   x=0x00;               //不使用额外功能
   sc16is7xxRegWrite_1(SC16IS7XX_IOCONTROL, SC16IS7XX_CHA, &x, 1);
 }
 void  UART_expend_init_2()        //UART扩展模块的GPIO初始化：无外部中断；初始电平为0
 {
    uint8_t x=0xff;
    x=0xff;               //设置输出方向为输出
   sc16is7xxRegWrite_2(SC16IS7XX_IODIR, SC16IS7XX_CHA, &x, 1);
   x=0x00;               //设置初始电平为0
   sc16is7xxRegWrite_2(SC16IS7XX_IOSTATE, SC16IS7XX_CHA, &x, 1);
   x=0x00;               //失能引脚中断
   sc16is7xxRegWrite_2(SC16IS7XX_IOINTENA, SC16IS7XX_CHA, &x, 1);
   x=0x00;               //不使用额外功能
   sc16is7xxRegWrite_2(SC16IS7XX_IOCONTROL, SC16IS7XX_CHA, &x, 1);
 }
void set_expend_gpio_1(uint8_t pins,uint8_t vaule)
 {
    uint8_t former_vaule=0;
    if(pins<0|pins>7)
    {
        uint16_t reval=HI_FALSE;
    }
    else
    {
        sc16is7xxRegRead_1(SC16IS7XX_IOSTATE,0,&former_vaule,1);
        if(vaule==1)
        {
            former_vaule=(former_vaule| (1 << pins));
            sc16is7xxRegWrite_1(SC16IS7XX_IOSTATE, SC16IS7XX_CHA, &former_vaule, 1);
        }
        if(vaule==0)
        {
            former_vaule=(former_vaule & (0 << pins));
            sc16is7xxRegWrite_1(SC16IS7XX_IOSTATE, SC16IS7XX_CHA, &former_vaule, 1);
        }
    }
 }
void set_expend_gpio_2(uint8_t pins,uint8_t vaule)
 {
    uint8_t former_vaule=0;
    if(pins<0|pins>7)
    {
        uint16_t reval=HI_FALSE;
    }
    else
    {
        sc16is7xxRegRead_2(SC16IS7XX_IOSTATE,0,&former_vaule,1);
        if(vaule==1)
        {
            former_vaule=(former_vaule| (1 << pins));
            sc16is7xxRegWrite_2(SC16IS7XX_IOSTATE, SC16IS7XX_CHA, &former_vaule, 1);
        }
        if(vaule==0)
        {
            former_vaule=(former_vaule & (0 << pins));
            sc16is7xxRegWrite_2(SC16IS7XX_IOSTATE, SC16IS7XX_CHA, &former_vaule, 1);
        }
    }
 }


/*********************************************************************************************************
  END FILE
*********************************************************************************************************/