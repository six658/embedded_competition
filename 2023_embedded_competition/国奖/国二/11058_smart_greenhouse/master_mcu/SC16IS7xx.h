/****************************************Copyright (c)****************************************************
**                            Guangzhou ZHIYUAN electronics Co.,LTD.
**                                      
**                                 http://www.embedtools.com
**
**--------------File Info---------------------------------------------------------------------------------
** File name:               SC16IS7xx.h
** Latest modified Date:    2007-09-17
** Latest Version:          1.0
** Descriptions:            The Soft Pack Of SC16IS752/762 Chip
**
**--------------------------------------------------------------------------------------------------------
** Created by:              Zhangxiaomeng
** Created date:            2007-09-17
** Version:                 1.0
** Descriptions:            The original version
**
**--------------------------------------------------------------------------------------------------------
** Modified by:                 
** Modified date:               
** Version:                 
** Descriptions:            
**
*********************************************************************************************************/
#ifndef SC16IS7xx_H
#define SC16IS7xx_H
#include <stdint.h>
/*********************************************************************************************************
  General Register
*********************************************************************************************************/
#define    SC16IS7XX_RHR         0x00                                   /*  Read only Receive,Holding   */
                                                                        /*  Register                    */
#define    SC16IS7XX_THR         0x00                                   /*  Write only,Transmit Holding */
                                                                        /*  Register                    */
#define    SC16IS7XX_IER         0x01                                   /*  Read or Write,Interrupt     */
                                                                        /*  Enable Register             */
#define    SC16IS7XX_FCR         0x02                                   /*  Write only,FIFO Control     */
                                                                        /*  Register                    */
#define    SC16IS7XX_IIR         0x02                                   /*  Read only,Interrupt         */
                                                                        /*  Identification Register     */
#define    SC16IS7XX_LCR         0x03                                   /*  Read or Write,Line Control  */
                                                                        /*  Register                    */
#define    SC16IS7XX_MCR         0x04                                   /*  Read or Write,Modem Control */
                                                                        /*  Register                    */
#define    SC16IS7XX_LSR         0x05                                   /*  Read only,Line Status       */
                                                                        /*  Register                    */
#define    SC16IS7XX_MSR         0x06                                   /*  Read only,Modem Status      */
                                                                        /*  Register                    */
#define    SC16IS7XX_SPR         0x07                                   /*  Read or Write,Scratchpad    */
                                                                        /*  Register                    */
#define    SC16IS7XX_TCR         0x06                                   /*  Read or Write,Transmission  */
                                                                        /*  Control Register            */
#define    SC16IS7XX_TLR         0x07                                   /*  Read or Write,Trigger Lever */ 
                                                                        /*  Register                    */
#define    SC16IS7XX_TXLVL       0x08                                   /*  Read only,Transmitter FIFO  */
                                                                        /*  Level Register              */
#define    SC16IS7XX_RXLVL       0x09                                   /*  Read only,Receiver FIFO     */
                                                                        /*  Level Register              */
#define    SC16IS7XX_IODIR       0x0A                                   /*  Read or Write,Programmable  */
                                                                        /*  I/O pins Direction register */
#define    SC16IS7XX_IOSTATE     0x0B                                   /*  Read or Write,Programmable  */
                                                                        /*  I/O pins State register     */
#define    SC16IS7XX_IOINTENA    0x0C                                   /*  Read or Write,I/O Interrupt */
                                                                        /*  Enable register             */
#define    SC16IS7XX_IOCONTROL   0x0E                                   /*  Read or Write,I/O Control   */
                                                                        /*  Register                    */
#define    SC16IS7XX_EFCR        0x0F                                   /*  read or write,Extra Features*/ 
                                                                        /*  Control Register            */
/*********************************************************************************************************
  Special Register
*********************************************************************************************************/
#define    SC16IS7XX_DLL         0x00                                   /*  Read or Write,Divisor       */
                                                                        /*  Latch LSB                   */
#define    SC16IS7XX_DLH         0x01                                   /*  Read or Write,Divisor       */
                                                                        /*  Latch MSB                   */
/*********************************************************************************************************
  Enhanced Register
*********************************************************************************************************/
#define    SC16IS7XX_EFR         0x02                                   /*  Read or Write,Enhanced      */
                                                                        /*  Features Register           */
#define    SC16IS7XX_XON1        0x04                                   /*  Read or Write,Xon1 word     */
#define    SC16IS7XX_XON2        0x05                                   /*  Read or Write,Xon2 word     */
#define    SC16IS7XX_XOFF1       0x06                                   /*  Read or Write,Xoff1 word    */
#define    SC16IS7XX_XOFF2       0x07                                   /*  Read or Write,Xoff2 word    */

/*********************************************************************************************************
  The Channel
*********************************************************************************************************/
#define    SC16IS7XX_CHA         0x00                                   /*  Channel A                   */
#define    SC16IS7XX_CHB         0x01                                   /*  Channel B                   */

/*********************************************************************************************************
  The Config File
*********************************************************************************************************/
//#include "SC16IS7xxConf.h"
//#include "I2CINT.h"

/*********************************************************************************************************
** Function name:           sc16is7xxRegRead
**
** Descriptions:            ��SC16IS7xx�ڲ��Ĵ���
**
** Input parameters:        ucReg       �Ĵ���
**                          ucChannel   0    ͨ��A
**                                      1    ͨ��B 
**                          ucNum       Ҫ�������ݵ��ֽڸ���
**
** Output parameters:       pucDat      ���������ݻ�����
**                          
** Returned value:          FALSE       ����ʧ��
**                          TRUE        �����ɹ�
**
** Created by:              Zhangxiaomeng
** Created Date:            2007/09/17
**--------------------------------------------------------------------------------------------------------
** Modified by:
** Modified date:
**--------------------------------------------------------------------------------------------------------
*********************************************************************************************************/
extern uint8_t sc16is7xxRegRead_1 (uint8_t ucReg,
                               uint8_t ucChannel,
                               uint8_t  *pucDat_1,
                               uint8_t ucNum);
extern uint8_t sc16is7xxRegRead_2 (uint8_t ucReg,
                               uint8_t ucChannel,
                               uint8_t  *pucDat_1,
                               uint8_t ucNum);

/*********************************************************************************************************
** Function name:           sc16is7xxRegWrite
**
** Descriptions:            дSC16IS7xx�ڲ��Ĵ���
**
** Input parameters:        ucReg        �Ĵ���
**                          ucChannel    0    ͨ��A
**                                       1    ͨ��B 
**                          pucDat       �������ݻ�����
**                          ucNum        Ҫд�����ݵ��ֽڸ���
**
** Output parameters:       NONE
**                          
** Returned value:          FALSE       ����ʧ��
**                          TRUE        �����ɹ�
**
** Created by:              Zhangxiaomeng
** Created Date:            2007/09/17
**--------------------------------------------------------------------------------------------------------
** Modified by:
** Modified date:
**--------------------------------------------------------------------------------------------------------
*********************************************************************************************************/
extern uint8_t sc16is7xxRegWrite_1 (uint8_t   ucReg,
                                uint8_t   ucChannel,
                                uint8_t  *pucDat_1,
                                uint8_t   ucNum);
extern uint8_t sc16is7xxRegWrite_2 (uint8_t   ucReg,
                                uint8_t   ucChannel,
                                uint8_t  *pucDat_1,
                                uint8_t   ucNum);
/*********************************************************************************************************
** Function name:           sc16is7xxInit
**
** Descriptions:            ��ʼ��ͨ��A
**
** Input parameters:        bps        ������
**                          channel    0    ͨ��A
**                                     1    ͨ��B 
**
** Output parameters:       NONE
**                          
** Returned value:          NONE
**
** Created by:              Zhangxiaomeng
** Created Date:            2007/09/17
**--------------------------------------------------------------------------------------------------------
** Modified by:
** Modified date:
**--------------------------------------------------------------------------------------------------------
*********************************************************************************************************/
extern void sc16is7xxInit_1(uint16_t bps,uint16_t channel);
extern void sc16is7xxDataRead_1 (uint8_t ucChannel, uint8_t *pucDat, uint8_t ucNum);
extern void sc16is7xxDataWrite_1 (uint8_t ucChannel, uint8_t* pucDat, uint8_t ucNum); 
extern void  UART_expend_init_1();    
extern void set_expend_gpio_1(uint8_t pins,uint8_t vaule);   


extern void sc16is7xxInit_2(uint16_t bps,uint16_t channel);
extern void sc16is7xxDataRead_2 (uint8_t ucChannel, uint8_t *pucDat, uint8_t ucNum);
extern void sc16is7xxDataWrite_2 (uint8_t ucChannel, uint8_t* pucDat, uint8_t ucNum); 
extern void  UART_expend_init_2();    
extern void set_expend_gpio_2(uint8_t pins,uint8_t vaule);   
#endif

/*********************************************************************************************************
  END FILE
*********************************************************************************************************/