#include "main.h"
#include <math.h>

osThreadId_t task1_ID; // 任务1





ssapc_write_param_t *sle_uart_send_param = NULL;
#define DELAY_TIME_MS 1 // 延时时间，单位为毫秒




uint8_t uart_Send1[6]={0XAA,0X55,0X02,0X00,0X55,0XAA};//允许变道
uint8_t uart_Send2[6]={0XAA,0X55,0X01,0X00,0X55,0XAA};//不具备变道条件


uint8_t uart_Send4[6]={0xAA,0x55,0x03,0x00,0x55,0xAA};//解锁
uint8_t uart_Send5[6]={0xAA,0x55,0x04,0x00,0x55,0xAA};//上锁

uint8_t uart_Send6[10]={0xAA,0x55,0x05,0x00,0x01,0x00,0x00,0x00,0x55,0xAA};//解析的广播数据有车辆有右变道的趋势,AA 55 05 00 01 00 00 00 55 AA   0x01代表距离为1米
uint8_t uart_Send7[10]={0xAA,0x55,0x06,0x00,0x01,0x00,0x00,0x00,0x55,0xAA};//解析的广播数据有车辆有左变道的趋势



uint8_t uart_Send8[14]={0xAA,0X55,0X00,0X01,0X02,0X00,0X00,0X00,0X03,0X00,0X00,0X00,0X55,0XAA}; //右转获得发的雷达数据  AA 55 00 01 02 00 00 00 03 00 00 00 55 AA
uint8_t uart_Send9[14]={0xAA,0X55,0X01,0X01,0X02,0X00,0X00,0X00,0X03,0X00,0X00,0X00,0X55,0XAA}; //左转获得的雷达数据    AA 55 01 01 02 00 00 00 03 00 00 00 55 AA

uint8_t uart_Send10[10]={0xAA,0x55,0x07,0x00,0x01,0x00,0x00,0x00,0x55,0xAA};//解析的广播数据有超车趋势
uint8_t uart_Send11[10]={0xAA,0x55,0x08,0x00,0x01,0x00,0x00,0x00,0x55,0xAA};//解析的广播数据有车辆求救


uint8_t uart_Send_EC6001[1]={0X20}; //发送0X20的指令给EC600n,使EC600执行电话，短信，定位功能
uint8_t uart_Send_EC6002[1]={0X21}; //发送0X21的指令给EC600n,使EC600执行短信，定位功能

uint8_t uart_Send_EC6003[1]={0X01};  //发送解锁指令
uint8_t uart_Send_EC6004[1]={0X02};  //发送上锁指令


uint8_t uart_Send_EC6005[1]={0X10};  //进入调试模式，手动将车辆位置偏移5000米

uint8_t uart_Send_EC6006[1]={0X40};  //发送获取定位的指令
void Client_Send(msg_data_t msg_data,uint16_t conn_ID)
{
    
    if (msg_data.value != NULL)
    {
       
        ssapc_write_param_t *sle_uart_send_param = &g_sle_send_param;
        sle_uart_send_param->data_len = msg_data.value_len;
        sle_uart_send_param->data = msg_data.value;
        ssapc_write_cmd(0, conn_ID, sle_uart_send_param);//数据写入服务端特征值,该函 数通过SSAP（StarLight Service Access Protocol）协议，将客户端数据写入到服务端指定的特征值句柄​（sle_uart_send_param->handle）。写入操作基于星闪的GATT-like服务模型，通过预发现的特征句柄实现端点定位

    }

}



static void Main_task(void)
{
   
    
    uint16_t i;
    unused(i);
   
    uart1_init();
    uart2_init();
    sle_client_init();
    Light_Init();
   
    while(1)
    {
        switch(voice_Cmd)
        {
          case 1:
          Client_Send(mag_Send_data1,0);//判断右向车道有无来车
          printf("rght");
          voice_Cmd=0;
          break;

          case 2:
          Client_Send(mag_Send_data2,0);//判断左向车道有无来车
          printf("left");
          
          voice_Cmd=0;
          break;
        
        case 6://超车
          Client_Send(mag_Send_data6,0);
          
          voice_Cmd=0;
          break;

        case 7://语音求救
           SOS_Light();                          
            uapi_uart_write(UART_BUS_2,uart_Send_EC6006,1,0xffffffff);
            osDelay(500);
            printf("12345\r\n");
             GPS_Info();
           
            
            Client_Send(mag_Send_data10,0);//发送定位
            uapi_uart_write(UART_BUS_2,uart_Send_EC6001,1,0xffffffff);
            voice_Cmd=0;
          break;

          case 8:
          uapi_uart_write(UART_BUS_2,uart_Send_EC6005,1,0xffffffff);
          voice_Cmd=0;
        }

        switch(flag)
        {
    
            case 3:
            printf("MPU6050");
            if(LOCK_state==1) //解锁状态下，检测到陀螺仪倾倒，说明发生事故了，拨通紧急联系人电话，发送定位短信，
            {
              
             SOS_Light();
             uapi_uart_write(UART_BUS_2,uart_Send_EC6006,1,0xffffffff);
             osDelay(500);
            
             GPS_Info();
            Client_Send(mag_Send_data10,0);//发送定位
            uapi_uart_write(UART_BUS_2,uart_Send_EC6001,1,0xffffffff);
            }
            
            if(LOCK_state==0) //上锁状态下，检测到陀螺仪倾倒，说明车可能因为意外倾倒了
            {
               uapi_uart_write(UART_BUS_2,uart_Send_EC6002,1,0xffffffff);
            }
            flag=0;
            break;


            case 4:
            uapi_uart_write(UART_BUS_1,uart_Send4,6,0xffffffff);//发送解锁语音
            uapi_uart_write(UART_BUS_2,uart_Send_EC6003,1,0xffffffff);//向EC600发送解锁指令
            Client_Send(mag_Send_data9,0);//解锁
            flag=0;
            break;


            case 5:
            uapi_uart_write(UART_BUS_1,uart_Send5,6,0xffffffff);//发送上锁语音
            uapi_uart_write(UART_BUS_2,uart_Send_EC6004,1,0xffffffff);//向EC600发送上锁指令，每隔一段时间获取定位
            Client_Send(mag_Send_data8,0);//上锁
            flag=0;
            break;

             case 6:                          //播报右变道时，右后方车辆信息
            
             uart_Send8[4]=distance;
             uart_Send8[8]=speeed;
             printf("distance=%d,speeed=%d,row=%d",distance,speeed,row);
             uapi_uart_write(UART_BUS_1,uart_Send8,14,0xffffffff); 
            flag=0;
            break;

            case 7:                            //播报左变道时，右后方车辆信息
           
             uart_Send9[4]=distance;
             uart_Send9[8]=speeed;
             printf("distance=%d,speeed=%d,row=%d",distance,speeed,row);
            uapi_uart_write(UART_BUS_1,uart_Send9,14,0xffffffff);
            flag=0;
            break;

        }

          switch(Sle_Anounce_Flag)
        {
            case 1:                                   //接收到附近车辆左转广播
            uart_Send6[4]=(uint8_t)rssi_distance;
            printf("Z turn right\r\n");
            for(int i=0;i<10;i++)
            {
                printf("uart_Send6 %02x\r\n",uart_Send6[i]);
            }
            uapi_uart_write(UART_BUS_1,uart_Send6,10,0xffffffff);
            Sle_Anounce_Flag=0;
            break;

            case 2:                                     //接收到附近车辆右转广播
            uart_Send7[4]=(uint8_t)rssi_distance;
            printf("z turn left\r\n");
            uapi_uart_write(UART_BUS_1,uart_Send7,10,0xffffffff);
            Sle_Anounce_Flag=0;
            break;

            case 3:                                      //接收到附近车辆超车广播
            uart_Send10[4]=(uint8_t)rssi_distance;
            printf("overtake\r\n");
            uapi_uart_write(UART_BUS_1,uart_Send10,10,0xffffffff);
            Sle_Anounce_Flag=0;
            break;

            case 4:                                        //接收到附近车辆求救广播
            uart_Send11[4]=(uint8_t)rssi_distance;
            printf("sos/r/n");
            uapi_uart_write(UART_BUS_1,uart_Send11,10,0xffffffff);
        
            Sle_Anounce_Flag=0;
            break;
        }
        osDelay(DELAY_TIME_MS);
        
    }

}



static void kernel_task_example(void)
{

  
    osThreadAttr_t attr;
    attr.name = "Task1";              // 任务的名字
    attr.attr_bits = 0U;              // 属性位
    attr.cb_mem = NULL;               // 堆空间地址
    attr.cb_size = 0U;                // 堆空间大小
    attr.stack_mem = NULL;            // 栈空间地址
    attr.stack_size = 0x1000;         // 栈空间大小 单位:字节
    attr.priority = osPriorityNormal1; // 任务的优先级，数据越大，优先级越高

    task1_ID = osThreadNew((osThreadFunc_t)Main_task, NULL, &attr); // 创建任务1
    if (task1_ID != NULL) {
        printf("ID = %d, Create task1_ID is OK!\n", task1_ID);
    }


   
    

   

}

/* Run the sample. */
app_run(kernel_task_example);