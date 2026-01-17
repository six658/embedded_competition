
#include <SC16IS7xx.h>
#include "SC16IS7xxConf.h"
#include "hi_i2c.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>

#define SC16IS7XX_DEVICE_ADDR   0x9A
#define SC16IS7XX_READ_ADDR     0x9b
#define SC16IS7XX_WRITE_ADDR    0x9a
uint8_t sc16is7xxRegRead (uint8_t   ucReg, uint8_t   ucChannel, uint8_t  *pucDat_1,uint8_t   ucNum)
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
    hi_i2c_data data = { 0 };
    data.send_buf = pucDat_1;
    data.send_len = ucNum;
    
    
    uint32_t retval = hi_i2c_write(HI_I2C_IDX_0, SC16IS7XX_DEVICE_ADDR, &data);
    if (retval != HI_ERR_SUCCESS) {
        printf("I2cWrite(%02X) failed, %0X!\n", pucDat_1[0], retval);
        return retval;
    }
     retval = hi_i2c_read(HI_I2C_IDX_0, SC16IS7XX_DEVICE_ADDR, &pucDat_1);
     printf("ssssssss");
    if (retval != HI_ERR_SUCCESS) {
        printf("I2cWrite(%02X) failed, %0X!\n", pucDat_1[0], retval);
        return retval;
    }
    return HI_ERR_SUCCESS;                             
    
    
#endif
}


uint8_t sc16is7xxRegWrite (uint8_t   ucReg,uint8_t   ucChannel,uint8_t  *pucDat_1,uint8_t   ucNum)
{
uint8_t subAddr;
uint8_t i=0;
#if __SPI_I2C

    /*****������Ӧ��������*****/    
    return TRUE;
    
#else
printf("sss2");
    if (!ucNum) {
        return 0;
    }
    printf("sss3");
    subAddr = (ucReg << 3) | (ucChannel << 1);
    uint8_t pucDat[30]={0,};
    hi_i2c_data data = { 0 };
    for(i=0;i<ucNum+1;i++)
    {
      printf("sss4\n");
      if(i==0)
      {pucDat[i]=subAddr ;
      printf("sss5\n");
      }
      else{
        printf("sss66\n");
        pucDat[i]=pucDat_1[i-1];
        printf("sss6\n");
      }
        
    }
    printf("sss1");

    data.send_buf = pucDat;
    data.send_len = ucNum+1;
    //hi_i2c_data data_1 = { 0 };

    uint32_t retval = hi_i2c_write(HI_I2C_IDX_0, SC16IS7XX_DEVICE_ADDR, &data);
    
   if (retval != HI_ERR_SUCCESS) {
        printf("I2cRead() failed, %0X!\n", retval);
        return retval;
    }
    printf("ssss");
   
    
#endif
}

void sc16is7xxDataRead (uint8_t ucChannel, uint8_t pucDat, uint8_t ucNum)
{
  sc16is7xxRegRead(SC16IS7XX_RHR, ucChannel, pucDat, ucNum); /* �������� */
}

void sc16is7xxDataWrite (uint8_t ucChannel, uint8_t* pucDat, uint8_t ucNum)
{
  sc16is7xxRegWrite(SC16IS7XX_THR, ucChannel, pucDat, ucNum); /* �������� */
}

void sc16is7xxInit(uint16_t bps,uint16_t channel)
{
  uint8_t ucTmp = 0x80;
  bps = SC16IS7XX_FXTAL / bps / 16;        
  printf("sss");
  if(channel == SC16IS7XX_CHA)
  {
    printf("sss");
    sc16is7xxRegWrite(SC16IS7XX_LCR, SC16IS7XX_CHA, &ucTmp, 1); /* LCR[7] ��������ʹ�� ������������Ĵ��� */
    printf("sss\n");printf("sss12\n");
    ucTmp = (uint8_t)(bps >> 8);
    sc16is7xxRegWrite(SC16IS7XX_DLH, SC16IS7XX_CHA, &ucTmp, 1); /* ���ò����� ��λ */
    printf("sss333\n");
    ucTmp = (uint8_t)bps;
    sc16is7xxRegWrite(SC16IS7XX_DLL, SC16IS7XX_CHA, &ucTmp, 1); /* ���ò����� ��λ */
  printf("sss4411\n");
    ucTmp = 0x03;                                               /* 8λ���� 1λֹͣ ����żУ�� */
    sc16is7xxRegWrite(SC16IS7XX_LCR, SC16IS7XX_CHA, &ucTmp, 1); /* ��������ͨѶ��ʽ */
    ucTmp = 0xc7;
    sc16is7xxRegWrite(SC16IS7XX_FCR, SC16IS7XX_CHA, &ucTmp, 1); /* ʹ��RX TX FIFO */
  
    ucTmp = 0x01;                                               /*ʹ�� ���ձ���Ĵ����ж� ������״̬�ж� */                                                                                                                                  
    sc16is7xxRegWrite(SC16IS7XX_IER, SC16IS7XX_CHA, &ucTmp, 1); /* ʹ��RX TX FIFO */
    printf("sss1111\n");
    //return TRUE;
  }
  else if(channel == SC16IS7XX_CHB)
  {
    sc16is7xxRegWrite(SC16IS7XX_LCR, SC16IS7XX_CHB, &ucTmp, 1); /* LCR[7] ��������ʹ�� ������������Ĵ��� */
    ucTmp = (uint8_t)(bps >> 8);
    sc16is7xxRegWrite(SC16IS7XX_DLH, SC16IS7XX_CHB, &ucTmp, 1); /* ���ò����� ��λ */
    ucTmp = (uint8_t)bps;
    sc16is7xxRegWrite(SC16IS7XX_DLL, SC16IS7XX_CHB, &ucTmp, 1); /* ���ò����� ��λ */
  
    ucTmp = 0x03;                                               /* 8λ���� 1λֹͣ ����żУ�� */
    sc16is7xxRegWrite(SC16IS7XX_LCR, SC16IS7XX_CHB, &ucTmp, 1); /* ��������ͨѶ��ʽ */
    
    ucTmp = 0xc7;
    sc16is7xxRegWrite(SC16IS7XX_FCR, SC16IS7XX_CHB, &ucTmp, 1); /* ʹ��RX TX FIFO RX������56byte TXΪ8�ֽ�*/
  
    ucTmp = 0x01;                                               /*ʹ�� ���ձ���Ĵ����ж�  ������״̬�ж� */                                                                         
    sc16is7xxRegWrite(SC16IS7XX_IER, SC16IS7XX_CHB, &ucTmp, 1); /* ʹ��RX TX FIFO */
    //return TRUE;
  }
  //else 
    //return FALSE;
}




/*********************************************************************************************************
  END FILE
*********************************************************************************************************/