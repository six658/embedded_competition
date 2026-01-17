#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifiiot_errno.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "wifiiot_adc.h"
#include "wifiiot_uart.h"
#include "project.h"
#include "temperature.h"
#include "flash_project.h"
#include "IO_Project.h"

int orp_data[24]={0};
float ph_data[24]={0};

int orp_data2[24]={0};
float ph_data2[24]={0};
float orp_min,orp_pin = 0;
float ph_min,ph_pin = 0;


unsigned char USART1_senddata[128];
unsigned char USART1_readdata[128];
int USART1_stage,CG_stage=0;
char buf1[30] = {0};
char buf2[30] = {0};
char change_buf[30];

float shuzi_data2;

float zhongjian = 0;
int data_qian,data_hou;
int  i3,h,mm;
int16_t WENDUDATA_CHANGE;
extern float WENDU;
extern float WENDU_SET;
int task_temp = 0;
unsigned char hdmi_recv_buf[100] = {0};
unsigned char hdmi_data_buf[100] = {0};
void *hdl1;


void uart_config(void)
{
    uint32_t ret;
    WifiIotUartAttribute uart_attr = {

        //baud_rate: 9600
        .baudRate = 115200,

        //data_bits: 8bits
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };

    //Initialize uart driver
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_0,WIFI_IOT_IO_FUNC_GPIO_0_UART1_TXD);
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_1,WIFI_IOT_IO_FUNC_GPIO_1_UART1_RXD);
    ret = UartInit(WIFI_IOT_UART_IDX_1, &uart_attr, NULL);
    if (ret != WIFI_IOT_SUCCESS)
    {
        printf("Failed to init uart! Err code = %d\n", ret);
        return;
    }
}
/*
static void hdmi_main_changepic(int id)
{
 //   printf("--------------------------------->hdmi_main_changepic\n");

    USART1_senddata[0]=0x6D;
    USART1_senddata[1]=0x61;
    USART1_senddata[2]=0x69;
    USART1_senddata[3]=0x6E;
    USART1_senddata[4]=0x2E;
    USART1_senddata[5]=0x70;
    USART1_senddata[6]=0x30;
    USART1_senddata[7]=0x2E;
    USART1_senddata[8]=0x70;
    USART1_senddata[9]=0x69;
    USART1_senddata[10]=0x63;
    USART1_senddata[11]=0x3D;
    USART1_senddata[12]=0x30 + id/10;
    USART1_senddata[13]=0x30 + id%10;
    USART1_senddata[14]=0xff;
    USART1_senddata[15]=0xff;
    USART1_senddata[16]=0xff;

    UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)USART1_senddata, 17);

}
*/

void hdmi_main_strdata(int id,char *data)
{
    uint8_t arry_len = 0;
    char *data_temp = data;
//    printf("--------------------------------->hdmi_main_strdata\n");
    USART1_senddata[0]=0x6D;
    USART1_senddata[1]=0x61;
    USART1_senddata[2]=0x69;
    USART1_senddata[3]=0x6E;
    USART1_senddata[4]=0x2E;
    USART1_senddata[5]=0x74;
    USART1_senddata[6]=id+0x30; ///id
    USART1_senddata[7]=0x2E;
    USART1_senddata[8]=0x74;
    USART1_senddata[9]=0x78;
    USART1_senddata[10]=0x74;
    USART1_senddata[11]=0x3D;
    USART1_senddata[12]=0x22;

    UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)USART1_senddata, 13);
//    printf("------------>data send before\n");
    for(;*data_temp!='\0';data_temp++)
    {
        arry_len++;
    }
//   printf("data gai %s arry_len %d\n",data,arry_len);
    UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)data, arry_len);
    USART1_senddata[0]=0x22;
    USART1_senddata[1]=0xff;
    USART1_senddata[2]=0xff;
    USART1_senddata[3]=0xff;
//    printf("------------>data send\n");

    UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)USART1_senddata, 4);
//    printf("------------>data send succ\n");

}
/*
static void hdmi_main_timedata(char *data1,char *data2)
{
    uint8_t arry1_len = 0;
    uint8_t arry2_len = 0;
    char *data1_temp = data1;
    char *data2_temp = data2;
    printf("--------------------------------->hdmi_main_timedata\n");
    USART1_senddata[0]=0x6D;
    USART1_senddata[1]=0x61;
    USART1_senddata[2]=0x69;
    USART1_senddata[3]=0x6E;
    USART1_senddata[4]=0x2E;
    USART1_senddata[5]=0x74;
    USART1_senddata[6]=0x36;
    USART1_senddata[7]=0x2E;
    USART1_senddata[8]=0x74;
    USART1_senddata[9]=0x78;
    USART1_senddata[10]=0x74;
    USART1_senddata[11]=0x3D;
    USART1_senddata[12]=0x22;

    UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)USART1_senddata, 13);
    for(;*data1_temp!='\0';data1_temp++)
    {
        arry1_len++;
    }
    printf("--------------------->arry1 send before\n");

    UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)data1, arry1_len);
    USART1_senddata[13] = 0x3A;

    UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)USART1_senddata, 1);
    for(;*data2_temp!='\0';data2_temp++)
    {
        arry2_len++;
    }
    printf("--------------------->arry2 send before\n");

    UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)data2, arry2_len);
    USART1_senddata[0]=0x22;
    USART1_senddata[1]=0xff;
    USART1_senddata[2]=0xff;
    USART1_senddata[3]=0xff;

    UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)USART1_senddata, 4);
}
*/
static void hdmi_PAGEx_strdata(int page,int id,char *data)
{
    char *data_temp = data;
    printf("in hdmi_PAGEx_strdata\n");
    printf("hdmi_PAGEx_strdata data %s",data);
    uint8_t arry_len = 0;

    USART1_senddata[0]=0x70;
    USART1_senddata[1]=0x61;
    USART1_senddata[2]=0x67;
    USART1_senddata[3]=0x65;
    USART1_senddata[4]=page+0x30;//page
    USART1_senddata[5]=0x2E;
    USART1_senddata[6]=0x74;
    USART1_senddata[7]=id+0x30; ///id
    USART1_senddata[8]=0x2E;
    USART1_senddata[9]=0x74;
    USART1_senddata[10]=0x78;
    USART1_senddata[11]=0x74;
    USART1_senddata[12]=0x3D;
    USART1_senddata[13]=0x22;

    UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)USART1_senddata, 14);
    printf("write1 succ/n");
    for(;*data_temp!='\0';data_temp++)
    {
        arry_len++;
    }
    printf("arry data %s",data);
    UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)data, arry_len);
    printf("write2 succ/n");
    USART1_senddata[0]=0x22;
    USART1_senddata[1]=0xff;
    USART1_senddata[2]=0xff;
    USART1_senddata[3]=0xff;

    UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)USART1_senddata, 4);
    printf("write3 succ/n");

    arry_len = 0;
    printf("page %d,id %d,data %s",page,id,data);
}

void hdmi_PAGE8(int id,char *data)
{
    char *data_temp = data;
    uint8_t arry_len = 0;
    if(id<10)
    {
        USART1_senddata[0]=0x70;
        USART1_senddata[1]=0x61;
        USART1_senddata[2]=0x67;
        USART1_senddata[3]=0x65;
        USART1_senddata[4]=0x38;
        USART1_senddata[5]=0x2E;
        USART1_senddata[6]=0x74;
        USART1_senddata[7]=id+0x30; ///id
        USART1_senddata[8]=0x2E;
        USART1_senddata[9]=0x74;
        USART1_senddata[10]=0x78;
        USART1_senddata[11]=0x74;
        USART1_senddata[12]=0x3D;
        USART1_senddata[13]=0x22;
        UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)USART1_senddata, 14);
        for(;*data_temp!='\0';data_temp++)
        {
            arry_len++;
        }
        UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)data, arry_len);
        USART1_senddata[0]=0x22;
        USART1_senddata[1]=0xff;
        USART1_senddata[2]=0xff;
        USART1_senddata[3]=0xff;    
        UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)USART1_senddata, 4);
        arry_len = 0;
    }
    else
    {
        USART1_senddata[0]=0x70;
        USART1_senddata[1]=0x61;
        USART1_senddata[2]=0x67;
        USART1_senddata[3]=0x65;
        USART1_senddata[4]=0x38;
        USART1_senddata[5]=0x2E;
        USART1_senddata[6]=0x74;
        USART1_senddata[7]=id/10+0x30; ///id
        USART1_senddata[8]=id%10+0x30; ///id
        USART1_senddata[9]=0x2E;
        USART1_senddata[10]=0x74;
        USART1_senddata[11]=0x78;
        USART1_senddata[12]=0x74;
        USART1_senddata[13]=0x3D;
        USART1_senddata[14]=0x22;
        UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)USART1_senddata, 15);
        for(;*data_temp!='\0';data_temp++)
        {
            arry_len++;
        }
        UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)data, arry_len);
        USART1_senddata[0]=0x22;
        USART1_senddata[1]=0xff;
        USART1_senddata[2]=0xff;
        USART1_senddata[3]=0xff;    
        UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)USART1_senddata, 4);
        arry_len = 0;
    }
}

static void HMI_DATA_service(void)
{
    for(int i3 = 0;USART1_readdata[i3+1] != 0x00;i3++)
    {
        change_buf[i3] = USART1_readdata[i3+1];
    }
    shuzi_data2=atof(change_buf);
    printf("shuzi_data2 %f USART1_readdata[0] %x\n",shuzi_data2,USART1_readdata[0]);
//////////对应参数赋值//////////
	switch(USART1_readdata[0])
	{
		case 0x01:     //PH模式开关
            PH.MODEL=USART1_readdata[1];
			break;
		case 0x02:     //PH校准
            if(PH.CHANGE == shuzi_data2)break;
            PH.CHANGE = (float)shuzi_data2;
            // printf("PH.SET1 %f",PH.SET);
            // printf("PH.REAL1 %f",PH.REAL);
			PH.SET =(float)(PH.CHANGE - PH.REAL + PH.SET);
            usleep(100);
            // printf("PH.SET2 %f",PH.SET);
            // printf("PH.REAL2 %f",PH.REAL);
			// printf("PH.CHANGE %f\n",PH.CHANGE);
			break;
		case 0x03:     //PH手动模式运行时间
            PH.mule_time = shuzi_data2;
			break;
		case 0x04:     //手动继电器开关
            TIME.all_mode = USART1_readdata[1];
            // printf("mode %x\n",TIME.all_mode);
			break;
        case 0x05:     //4号继电器时间
            TIME.CA_time = shuzi_data2;
            // printf("TIME.CA_time %d\n",TIME.CA_time);
			break;
		case 0x06:     //5号继电器时间
            TIME.MG_time = shuzi_data2;
			break;
		case 0x07:     //6号继电器时间
            TIME.KH_time = shuzi_data2;
			break;
        case 0x21:     //4号继电器开关
            TIME.CA_mode = USART1_readdata[1];
			break;
		case 0x22:     //5号继电器开关
            TIME.MG_mode = USART1_readdata[1];
			break;
		case 0x23:     //6号继电器开关
            TIME.KH_mode = USART1_readdata[1];
			break;
        case 0x09:     //温度设置

			break;
		case 0x10:     //时间设置
            TM.SET_Hour = (USART1_readdata[1] - 0x30)*10 + USART1_readdata[2] - 0x30;
            TM.SET_Minute = (USART1_readdata[4] - 0x30)*10 + USART1_readdata[5] - 0x30;
            TIME_SET();
			break;
		case 0x11:     //OPR校准
            if(OPR.CHANGE == shuzi_data2)break;
            OPR.CHANGE = shuzi_data2;
            // printf("OPR.CHANGE %f\n",OPR.CHANGE);
            // printf("OPR.SET1 %f\n",OPR.SET);
            // printf("OPR.REAL %f\n",OPR.REAL);
			OPR.SET = OPR.CHANGE - OPR.REAL + OPR.SET;
            // printf("OPR.SET2 %f/n/r",OPR.SET);
			break;
		default:break;
	}
    shuzi_data2 = 0;
}

void hmiData_init(void)
{

}

static void hdmi_uart_recv(void)
{
    printf("-------------------->hdmi_uart_recv\n");
    //int send_buf[64];	//DMA发送需要4字节对齐
    int len;
    int i;
    int j;
    uint8_t *uart_buff_ptr = hdmi_recv_buf;
    while(1){
            printf("task_temp %d",task_temp);
        if(task_temp)
        {
            /* 5 . 接收数据 */
            memset(hdmi_recv_buf,0,100);
            len = UartRead(WIFI_IOT_UART_IDX_1, uart_buff_ptr, 72);            
            printf("-------------------->hdmi_recv_again\n");

            printf("\n hdmi uart data processing = %d\n", len);
            for(i = 0; i<72;i++)
            {
                if(hdmi_recv_buf[i]==0xdf&&hdmi_recv_buf[i+1]==0xdf&&hdmi_recv_buf[i+2]==0xdf)
                {
                    printf("\n ------------------------------->RIGHT DATA\n");
                    h = 0;
                    for(j = 0;hdmi_recv_buf[i+j+3]!=0xAA;j++)
                    {
                        USART1_readdata[j] = hdmi_recv_buf[i+j+3];
                    }
                    HMI_DATA_service();
                    Data_flash_change();
                    hmiData_init();
                    

                    memset(USART1_readdata,0,j);
                    memset(change_buf,0,20);

                }
                
            }
            memset(hdmi_recv_buf,0,72);

        }

        usleep(100);
    }
}


void one_second_send(int time_hour,int time_minter,float wengdu,float ph,int opr)
{
	sprintf(buf1, "%2d:%2d",time_hour,time_minter);
    hdmi_main_strdata(0,buf1);
    
    sprintf(buf1, "%.1f",wengdu);
    hdmi_main_strdata(7,buf1);
	
    sprintf(buf1, "%.2f",ph);
    hdmi_main_strdata(5,buf1);
	
    sprintf(buf1, "%d",opr);
    hdmi_main_strdata(6,buf1);
    
    if(PH.MODEL == 0x00) ////off
    {
      char data_send[] = {0xB9,0xD8,'\0'};
      char data_send2[] = {0xD7,0xD4,0xB6,0xAF,0xC4,0xA3,0xCA,0xBD,'\0'};
	  hdmi_main_strdata(8,data_send);
      hdmi_PAGEx_strdata(6,2,data_send2);
    }
    else if(PH.MODEL == 0x11)  ////on
    {
      char data_send[] = {0xBF,0xAA,'\0'};
      char data_send2[] = {0xCA,0xD6,0xB6,0xAF,0xC4,0xA3,0xCA,0xBD,'\0'};
	  hdmi_main_strdata(8,data_send);
      hdmi_PAGEx_strdata(6,2,data_send2);
    }
}

void DATA_SEND(void)
{
    for(int i=0;i<24;i++)
    {
        sprintf(buf1, "%d",orp_data[i]);
        hdmi_PAGE8(i,buf1);
        sprintf(buf1, "%.2f",ph_data[i]);
        hdmi_PAGE8(i+24,buf1);
        orp_data2[i]=orp_data[i];
        ph_data2[i]=ph_data[i];
    }
    for(int data_qian=0;data_qian<24;data_qian++)
    {   
        for(data_hou=data_qian+1;data_hou<24;data_hou++)
        {
            if(orp_data2[data_qian]>orp_data2[data_hou])     //如果前一个数比后一个大，则调换值
            {
                zhongjian=orp_data2[data_qian];
                orp_data2[data_qian]=orp_data2[data_hou];
                orp_data2[data_hou]=zhongjian;
            }
        }
    }
    for(int data_qian=0;data_qian<24;data_qian++)
    {   
        for(data_hou=data_qian+1;data_hou<24;data_hou++)
        {
            if(ph_data2[data_qian]>ph_data2[data_hou])     //如果前一个数比后一个大，则调换值
            {
                zhongjian=ph_data2[data_qian];
                ph_data2[data_qian]=ph_data2[data_hou];
                ph_data2[data_hou]=zhongjian;
            }
        }
    }
    for(int x = 0;x<24;x++)
    {
        if(ph_data2[x]!=0)
        {
            ph_min = ph_data2[x];
            break;
        }
    }
    for(int x = 0;x<24;x++)
    {
        if(orp_data2[x]!=0)
        {
            orp_min = orp_data2[x];
            break;
        }
    }
    ph_pin = (ph_data[0]+ph_data[1]+ph_data[2]+ph_data[3]+ph_data[4]+ph_data[5]+ph_data[6]+ph_data[7]+ph_data[8]+ph_data[9]+ph_data[10]+ph_data[11]+ph_data[12]+
              ph_data[13]+ph_data[14]+ph_data[15]+ph_data[16]+ph_data[17]+ph_data[18]+ph_data[19]+ph_data[20]+ph_data[21]+ph_data[22]+ph_data[23])/24;
    orp_pin = (orp_data[0]+orp_data[1]+orp_data[2]+orp_data[3]+orp_data[4]+orp_data[5]+orp_data[6]+orp_data[7]+orp_data[8]+orp_data[9]+orp_data[10]+orp_data[11]+orp_data[12]+
              orp_data[13]+orp_data[14]+orp_data[15]+orp_data[16]+orp_data[17]+orp_data[18]+orp_data[19]+orp_data[20]+orp_data[21]+orp_data[22]+orp_data[23])/24;
    sprintf(buf1, "%.2f",orp_min);
    hdmi_PAGE8(48,buf1);
    sprintf(buf1, "%.2f",orp_pin);
    hdmi_PAGE8(49,buf1);
    sprintf(buf1, "%.2f",ph_min);
    hdmi_PAGE8(50,buf1);
    sprintf(buf1, "%.2f",ph_pin);
    hdmi_PAGE8(51,buf1);
}

static void UARTPRoject(void)
{
    osThreadAttr_t attr;

    attr.name = "hdmi_uart_recv";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024 * 8;
    attr.priority = 30;

    if (osThreadNew((osThreadFunc_t)hdmi_uart_recv, NULL, &attr) == NULL)
    {
        printf("Falied to create hdmi_uart_recv!\n");
    }
}

APP_FEATURE_INIT(UARTPRoject);