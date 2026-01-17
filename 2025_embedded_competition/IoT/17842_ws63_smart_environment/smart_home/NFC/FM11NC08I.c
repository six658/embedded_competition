/**
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 *
 * Description: I2C Sample Source. \n
 *
 * History: \n
 * 2023-05-25, Create file. \n
 */
#include "pinctrl.h"
#include "i2c.h"
#include "soc_osal.h"
#include "app_init.h"
#if defined(CONFIG_I2C_SUPPORT_DMA) && (CONFIG_I2C_SUPPORT_DMA == 1)
#include "dma.h"
#endif

#include "gpio.h"
#include "hal_gpio.h"

#define I2C_MASTER_ADDR                   0x0
#define I2C_SET_BAUDRATE                  100000  //非接触端波特率推荐为106Kbps
#define I2C_TASK_DURATION_MS              500
#define I2C_TASK_PRIO                     24
#define I2C_TASK_STACK_SIZE               0x1000

#define CONFIG_I2C_SCL_MASTER_PIN 15
#define CONFIG_I2C_SDA_MASTER_PIN 16
#define CONFIG_I2C_MASTER_PIN_MODE 2
#define CONFIG_I2C_MASTER_BUS_ID 1

#define CONFIG_I2C_TRANSFER_LEN  64

 
// FM11NC08寄存器地址定义
#define NFC_EERROM_BASE_ADD              (0x0010)
#define NFC_EERROM_FINALY_ADDR           (0x0384)
#define NFC_EERROM_ONE_ADDR              (0x0381)
#define NFC_EERROM_TWO_ADDR              (0x0385)
#define NFC_CMD_LEN                      (2)

#define NFC_TAOBAO_NDEF_LEN              (37)
#define NFC_WECHAT_NDEF_LEN              (34)
#define NFC_YUEQIAN_NDEF_LEN             (18)
#define NFC_HUAWEI_NDEF_LEN              (17)
#define NFC_EERROM_READ_BUFF_LEN_MAX     (888)
#define C081_NFC_ADDR                    (0x57) //b101_0111
#define I2C_WR                           (0x00)
#define I2C_RD                           (0x01)
#define C081_NFC_WRITE_ADDR              ((C081_NFC_ADDR<<1) | I2C_WR)
#define C081_NFC_READ_ADDR               ((C081_NFC_ADDR<<1) | I2C_RD)
#define FM11_E2_USER_ADDR                (0x0010)
#define FM11_E2_MAUNF_ADDR               (0x03FF)
#define FM11_E2_BLOCK_SIZE               (16)
#define DEFAULT_MD_LEN                   (128)
#define RIGHR_MOVE_8_BIT                 (8)
#define NFC_NDEF_MAX_LEN                 (64)
#define NFC_REGISTER1                    (0x05)//0000 0101
#define NFC_REGISTER2                    (0x78)//0111 1000
#define NFC_REGISTER3                    (0xF7)//1111 0111
#define NFC_REGISTER4                    (0x90)//1001 0000
#define NFC_REGISTER5                    (0x02)//0000 0010
#define NFC_CS_HIGH                      (0x01)
#define NFC_CS_LOW                       (0x00)

#define FM11NC08_FIFO_ACCESS_ADDRESS        0xFFF0
#define FM11NC08_MAIN_IRQ_ADDRESS           0xFFF7
#define FM11NC08_FIFO_WORDCNT_ADDRESS       0xFFF2
#define FM11NC08_AUX_IRQ_ADDRESS            0xFFF9
#define FM11NC08_FIFO_IRQ_MASK_ADDRESS      0xFFFB
#define FM11NC08_AUX_IRQ_MASK_ADDRESS       0xFFFC
#define FM11NC08_REGU_CFG_ADDRESS           0xFFFE

#define GPIO_NFC_IRQ    GPIO_07             //中断信号输出，低电平有效
#define GPIO_NFC_CSN    GPIO_09             //接触端电源开关使能信号(低电平有效)


static void app_i2c_init_pin(void)
{
    /* I2C pinmux. */
    uapi_pin_set_mode(CONFIG_I2C_SCL_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    uapi_pin_set_mode(CONFIG_I2C_SDA_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
}


unsigned char ndefFile[][NFC_NDEF_MAX_LEN] = {
    {/*淘宝 TaoBao*/
    0x03, 0x23, //0x23: 后续35字节
    0xd4, 0x0f, 0x11, //0x11::com.taobao.taobao 17字节
    0x61, 0x6e, 0x64, 0x72, 0x6f, 0x69, 0x64, 0x2e, 0x63, 0x6f, 0x6d, 0x3a, 0x70, 0x6b, 0x67, //Type==> android.com:pkg
    0x63, 0x6f, 0x6d, 0x2e,0x74, 0x61,0x6f, 0x62, 0x61, 0x6f, 0x2e,0x74, 0x61, 0x6f,0x62, 0x61, 0x6f//Payload==> com.taobao.taobao
    }, 
    {/* wechat */
    0x03, 0x20,//0x20: 后续32字节
    0xd4, 0x0f, 0x0e, //com.tencent.mm 14字节
    0x61, 0x6e, 0x64, 0x72, 0x6f, 0x69, 0x64, 0x2e, 0x63, 0x6f, 0x6d, 0x3a, 0x70, 0x6b,0x67,  //Type==> android.com:pkg
    0x63, 0x6f, 0x6d, 0x2e,0x74, 0x65, 0x6e, 0x63, 0x65, 0x6e, 0x74, 0x2e, 0x6d, 0x6d //Payload==> com.tencent.mm
    
    },
    {
    /* https://www.huawei.com */
    0x03, 0x0F,//0x0F: 后续15字节
    0xD1, 0x01, 0x0B, 0x55, 0x02, 
    'h','u','a','w','e','i','.','c','o','m'
    },
    {
    /* https://www.gec-edu.org */
    0x03, 0x10,//0x10: 后续16字节
    0xD1, 0x01, 0x0C, 0x55, 0x02,
    'g', 'e', 'c', '-', 'e', 'd', 'u', '.', 'o', 'r', 'g'
    }  
};

static void PullUpCsn(void)
{
    uapi_gpio_set_val(GPIO_NFC_CSN, NFC_CS_HIGH);
}

static void PullDownCsn(void)
{
    uapi_gpio_set_val(GPIO_NFC_CSN, NFC_CS_LOW);
}

static unsigned int C081NfcI2cWrite(unsigned char regHigh8bitCmd,
    unsigned char regLow8bitCmd, unsigned char* sendData, unsigned char sendLen)
{
    unsigned int status = 0;
    i2c_data_t c081NfcI2cWriteCmdAddr = { 0 };
    unsigned char sendUserCmd[64] = {regHigh8bitCmd, regLow8bitCmd};

    c081NfcI2cWriteCmdAddr.send_buf = sendUserCmd;
    c081NfcI2cWriteCmdAddr.send_len = 2 + sendLen; // 2代表两位地址长度，2 represents the two bit address length
    for (unsigned int i = 0; i < sendLen; i++) {
        sendUserCmd[ 2 + i] = *(sendData + i); // 2代表两位地址长度，2 represents the two bit address length
    }
    status = uapi_i2c_master_write(CONFIG_I2C_MASTER_BUS_ID, C081_NFC_ADDR, &c081NfcI2cWriteCmdAddr);
    if (status != ERRCODE_SUCC) {
        printf("uapi_i2c_master_write(%02X) failed, %0X! (%s %d)\n", sendUserCmd[0], status, __FUNCTION__, __LINE__);
        return status;
    }
    else 
    {
        printf("uapi_i2c_master_write(%02X) success!, %0X! (%s %d)\n", sendUserCmd[0], status, __FUNCTION__, __LINE__);
    }
    return ERRCODE_SUCC;
}

/*
 * @berf EEPROM page write
 * @param unsigned char *pBuffer: Send data buff
 * @param unsigned short WriteAddr:Send register address
 * @param unsigned char datalen:Sending data length
 */
void EepWritePage(unsigned char *pBuffer, unsigned short WriteAddr, unsigned char datalen)
{
    unsigned int status;
    if (pBuffer == NULL) {
        printf("eepWritePage buffer is null\r\n");
    }
    PullDownCsn();
    osal_msleep(100);
    /* 代表地址高8位和低8位，2代表发送的数据长度 */
    /* represents the high and low 8 bits of the address, and 2 represents the length of the data sent */
    status = C081NfcI2cWrite((unsigned char)((WriteAddr & 0xFF00) >> 8),
                             (unsigned char)(WriteAddr & 0x00FF), pBuffer, datalen);
    if (status != ERRCODE_SUCC) {
        printf("write failed %s %d\r\n", __FUNCTION__, __LINE__);
    }
    osal_msleep(100); // The delay time must be 10ms
    PullUpCsn();
}


/*
 * @berf write EEPROM
 * @param unsigned short addr:eeprom address
 * @param unsigned int len:Write data length
 * @param unsigned char *wbuf:write data buff
 */
void Fm11nt081dWriteEeprom(unsigned short baseAddr, unsigned int len, unsigned char *wbuf)
{
    unsigned char offset = 0;
    unsigned char *writeBuff = wbuf;
    unsigned int writeLen = len;
    unsigned short addr = baseAddr;
    if (writeBuff == NULL) {
        printf("write ndef is null\r\n");
        return;
    }
    if (addr < FM11_E2_USER_ADDR || addr >= FM11_E2_MAUNF_ADDR) {
        offset = FM11_E2_BLOCK_SIZE - (addr % FM11_E2_BLOCK_SIZE);
        printf("offset = %d, writeLen = %d\r\n", offset, writeLen);
        if (writeLen > offset) {
            EepWritePage(writeBuff, addr, offset);
            addr += offset;
            writeBuff += offset;
            writeLen -= offset;
        } else {
            EepWritePage(writeBuff, addr, writeLen);
            writeLen = 0;
        }
    }
    while (writeLen) {
        if (writeLen >= FM11_E2_BLOCK_SIZE) {
            EepWritePage(writeBuff, addr, FM11_E2_BLOCK_SIZE);
            addr += FM11_E2_BLOCK_SIZE;
            writeBuff += FM11_E2_BLOCK_SIZE;
            writeLen -= FM11_E2_BLOCK_SIZE;
        } else {
            EepWritePage(writeBuff, addr, writeLen);
            writeLen = 0;
        }
    }
}

/*
 * @berf i2c read
 * @param unsigned char reg_high_8bit_cmd:Transmit register value 8 bits high
 * @param unsigned char reg_low_8bit_cmd:Transmit register value low 8 bits
 * @param unsigned char* recv_data:Receive data buff
 * @param unsigned char send_len:Sending data length
 * @param unsigned char read_len:Length of received data
 */
unsigned int WriteRead(unsigned char regHigh8bitCmd, unsigned char regLow8bitCmd,
    unsigned char sendLen, unsigned char readLen, unsigned char *recvbuf)
{
    unsigned int status = 0;
    
    i2c_data_t c081NfcI2cWriteCmdAddr = { 0 };
    unsigned char sendUserCmd[2] = {regHigh8bitCmd, regLow8bitCmd};

    c081NfcI2cWriteCmdAddr.send_buf = sendUserCmd;
    c081NfcI2cWriteCmdAddr.send_len = sendLen;

    c081NfcI2cWriteCmdAddr.receive_buf = recvbuf;
    c081NfcI2cWriteCmdAddr.receive_len = readLen;

    status = uapi_i2c_master_writeread(CONFIG_I2C_MASTER_BUS_ID, C081_NFC_ADDR, &c081NfcI2cWriteCmdAddr);
    if (status != ERRCODE_SUCC) {
        printf("uapi_i2c_master_writeread failed, %0X! (%s %d)\n", status, __FUNCTION__, __LINE__);
        return status;
    }
    return ERRCODE_SUCC;
}

/*
 * @berf read EEPROM
 * @param unsigned char *dataBuff:Read data and save it in buff
 * @param unsigned short ReadAddr:Read address
 * @param unsigned short len:Read length
 */
unsigned int Fm11nt081ReadEep(unsigned short ReadAddr, unsigned short len,  unsigned char *recvbuf)
{
    unsigned int status;
    /* 左移8位代表地址高8位和低8位，2代表发送的数据长度 */
    /* represents the high and low 8 bits of the address, and 2 represents the length of the data sent */
    PullDownCsn();
    osal_msleep(100); // The delay time must be 10ms
    status = WriteRead((unsigned char)((ReadAddr & 0xFF00) >> 8), (unsigned char)(ReadAddr & 0x00FF), 2, len, recvbuf);
    if (status != ERRCODE_SUCC) {
        osal_printk("===========Fm11nt081ReadEep failed! (%s %d)============\r\n", __FUNCTION__, __LINE__);
        return status;
    }
    osal_msleep(100); // The delay time must be 10ms
    PullUpCsn();
    return  ERRCODE_SUCC;
}

unsigned int Fm11nt081dReadRegister(unsigned short RegisterAddr, unsigned int len, unsigned char *wbuf)
{
    unsigned int status;
    PullUpCsn();
    osal_msleep(100); // The delay time must be 10ms
    /* 左移8位代表地址高8位和低8位，2代表发送的数据长度 */
    /* represents the high and low 8 bits of the address, and 2 represents the length of the data sent */
    status = WriteRead((unsigned char)((RegisterAddr & 0xFF00) >> 8), (unsigned char)(RegisterAddr & 0x00FF), 2, len, wbuf);
    if (status != ERRCODE_SUCC) {
        return status;
    }
    osal_msleep(100); // The delay time must be 10ms
    PullDownCsn();
    return  ERRCODE_SUCC;

}
unsigned int Fm11nt081dReadFifo(unsigned int len, unsigned char *wbuf)
{
    unsigned int status;
    PullUpCsn();
    osal_msleep(100); // The delay time must be 10ms
    /* 左移8位代表地址高8位和低8位，2代表发送的数据长度 */
    /* represents the high and low 8 bits of the address, and 2 represents the length of the data sent */
    status = WriteRead((unsigned char)((FM11NC08_FIFO_ACCESS_ADDRESS & 0xFF00) >> 8), (unsigned char)(FM11NC08_FIFO_ACCESS_ADDRESS & 0x00FF), 2, len, wbuf);
    if (status != ERRCODE_SUCC) {
        return status;
    }
    osal_msleep(100); // The delay time must be 10ms
    PullDownCsn();
    return  ERRCODE_SUCC;

}

void Fm11nt081dWriteFifo(unsigned int len, unsigned char *wbuf)
{
    unsigned int status;
    PullUpCsn();
    osal_msleep(100); // The delay time must be 10ms
    /* 代表地址高8位和低8位，2代表发送的数据长度 */
    /* represents the high and low 8 bits of the address, and 2 represents the length of the data sent */
    status = C081NfcI2cWrite((unsigned char)((FM11NC08_FIFO_ACCESS_ADDRESS & 0xFF00) >> 8),
                             (unsigned char)(FM11NC08_FIFO_ACCESS_ADDRESS & 0x00FF), wbuf, len);
    if (status != ERRCODE_SUCC) {
        printf("write failed %s %d\r\n", __FUNCTION__, __LINE__);
    }
    osal_msleep(100); // The delay time must be 10ms
    PullDownCsn();

}


/* NFC chip configuration, usually do not call NFC init */
void NFCInit(void)
{
    unsigned char recvbuf[128]={0};
/*
外部主控 MCU 在 FM11NC08I 没有进场的情况下主动发起访问时（读写寄存器或者 EEPROM）， 
此时 FM11NC08I 处于下电状态，主控 MCU 需要先拉低 CSN 引脚触发 FM11NC08I 的主电源上电， 
然后再发起 I2C 通信。这种情况下 FM11NC08I 的上电准备时间小于 100us。 
在 FM11NC08I 进场的情况下，用 FIFO 进行双向数据传输时，需将 CSN 引脚置高或悬空。
*/

    uapi_pin_set_mode(GPIO_NFC_IRQ, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(GPIO_NFC_IRQ, GPIO_DIRECTION_INPUT);
    uapi_pin_set_pull(GPIO_NFC_IRQ, PIN_PULL_TYPE_UP);

    uapi_pin_set_mode(GPIO_NFC_CSN, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(GPIO_NFC_CSN, GPIO_DIRECTION_OUTPUT);
    osal_msleep(100);

    app_i2c_init_pin();
    if(uapi_i2c_master_init(CONFIG_I2C_MASTER_BUS_ID, I2C_SET_BAUDRATE, I2C_MASTER_ADDR) !=ERRCODE_SUCC)
    {
        printf("===========uapi_i2c_master_init failed! (%s %d)============\r\n", __FUNCTION__, __LINE__);
    }
    // Chip default configuration，wbuf len 5
    unsigned char wbuf[5] = {NFC_REGISTER1, NFC_REGISTER2, NFC_REGISTER3, NFC_REGISTER4, NFC_REGISTER5};
    /* The CSN pin is masked when the byte is read and turned on when the EEP is written */
    osal_udelay(100); // 延时100us读写数据,wait 100us read write data
    Fm11nt081dWriteEeprom(NFC_EERROM_ONE_ADDR, 1, &wbuf[1]);
    Fm11nt081dWriteEeprom(NFC_EERROM_TWO_ADDR, 1, &wbuf[3]); // wbuf第3个
    Fm11nt081dWriteEeprom(NFC_EERROM_BASE_ADD, NFC_TAOBAO_NDEF_LEN, ndefFile[0]);

    Fm11nt081ReadEep(NFC_EERROM_BASE_ADD, NFC_TAOBAO_NDEF_LEN, recvbuf);
    printf("=======read eeprom: %s=========\r\n",  recvbuf+1); 
}

void NFC_Set(const char *Set_What)
{
    unsigned char recvbuf[128]={0};
    printf("=================NFC_SET=============%s %d\n",__FUNCTION__, __LINE__);
    printf("=================SET_WHAT:%s=============\n",Set_What);

     unsigned char wbuf[5] = {NFC_REGISTER1, NFC_REGISTER2, NFC_REGISTER3, NFC_REGISTER4, NFC_REGISTER5};
    /* The CSN pin is masked when the byte is read and turned on when the EEP is written */
    osal_udelay(100); // 延时100us读写数据,wait 100us read write data
    Fm11nt081dWriteEeprom(NFC_EERROM_ONE_ADDR, 1, &wbuf[1]);
    Fm11nt081dWriteEeprom(NFC_EERROM_TWO_ADDR, 1, &wbuf[3]); // wbuf第3个

    if(strcmp(Set_What, "NFC_Set_Taobao") == 0)
    {
        Fm11nt081dWriteEeprom(NFC_EERROM_BASE_ADD, NFC_TAOBAO_NDEF_LEN, ndefFile[0]);
        Fm11nt081ReadEep(NFC_EERROM_BASE_ADD, NFC_TAOBAO_NDEF_LEN, recvbuf);
    
    }
    else if(strcmp(Set_What, "NFC_Set_Weixin") == 0)
    {
        Fm11nt081dWriteEeprom(NFC_EERROM_BASE_ADD, NFC_WECHAT_NDEF_LEN, ndefFile[1]);
        Fm11nt081ReadEep(NFC_EERROM_BASE_ADD, NFC_WECHAT_NDEF_LEN, recvbuf);
    }
    else if(strcmp(Set_What, "NFC_Set_Huawei") == 0)
    {
        Fm11nt081dWriteEeprom(NFC_EERROM_BASE_ADD, NFC_YUEQIAN_NDEF_LEN, ndefFile[2]);  
         Fm11nt081ReadEep(NFC_EERROM_BASE_ADD, NFC_YUEQIAN_NDEF_LEN, recvbuf);
    }   
    else if(strcmp(Set_What, "NFC_Set_Yueqian") == 0)
    {
        Fm11nt081dWriteEeprom(NFC_EERROM_BASE_ADD, NFC_YUEQIAN_NDEF_LEN, ndefFile[3]);  
         Fm11nt081ReadEep(NFC_EERROM_BASE_ADD, NFC_YUEQIAN_NDEF_LEN, recvbuf);
    }      
}
static void NFC_task(void)
{
    i2c_data_t data = { 0 };

     NFCInit();

    /* I2C data config. */
    uint8_t tx_buff[CONFIG_I2C_TRANSFER_LEN] = { "are you ok?"  };
    uint8_t rx_buff[CONFIG_I2C_TRANSFER_LEN] = { 0};

    data.send_buf = tx_buff;
    data.send_len = CONFIG_I2C_TRANSFER_LEN;
    data.receive_buf = rx_buff;
    data.receive_len = CONFIG_I2C_TRANSFER_LEN;
    (void)data;

    uapi_gpio_set_val(GPIO_NFC_CSN, NFC_CS_HIGH);//FM11NC08I进场 FIFO双向通信
    osal_mdelay(1000); 

    while (1) {
        osal_msleep(I2C_TASK_DURATION_MS);
        
        printf("i2c%d master receive start!\r\n", CONFIG_I2C_MASTER_BUS_ID);
        while(uapi_gpio_get_val(GPIO_NFC_IRQ) == 1);
        
        printf("===========GPIO_NFC_IRQ============\r\n");
        unsigned char main_irq;
        Fm11nt081dReadRegister(FM11NC08_MAIN_IRQ_ADDRESS, 1, &main_irq);
        printf("=====Fm11nt081dReadRegister FM11NC08_MAIN_IRQ_ADDRESS success! main_irq:%x====\r\n", main_irq);
        if(main_irq & (1<<1))//FIFO有中断产生
        {
            printf("=============FIFO中断产生=============\n");
        }
        else if(main_irq & (1<<3))//当前数据发送完成
        {
            printf("=============当前数据发送完成=============\n");
        }
        else if(main_irq & (1<<4))//当前数据接收完成
        {
            printf("=============当前数据接收完成=============\n");
            unsigned char wordcnt;
            Fm11nt081dReadRegister(FM11NC08_FIFO_WORDCNT_ADDRESS, 1, &wordcnt);
            unsigned char buf[32]={0};
            Fm11nt081dReadFifo(wordcnt, buf);
            printf("=============当前接收数据:%s=============\n", buf);
        }
        else if(main_irq & (1<<7))//芯片进场标志位
        {
            printf("=============芯片进场标志位=============\n");

        }
        

        if (uapi_i2c_master_read(CONFIG_I2C_MASTER_BUS_ID, FM11NC08_FIFO_ACCESS_ADDRESS, &data) == ERRCODE_SUCC) {
            for (uint32_t i = 0; i < data.receive_len; i++) {
                printf("i2c%d master receive data is %x\r\n", CONFIG_I2C_MASTER_BUS_ID, data.receive_buf[i]);
            }
            printf("i2c%d master receive succ!\r\n", CONFIG_I2C_MASTER_BUS_ID);
        }
        
        
    }

}

void NFC_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)NFC_task, 0, "NFC_task", I2C_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, I2C_TASK_PRIO);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();
}