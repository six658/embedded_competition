#include "main.h"

#define AHT20_BAUDRATE (400 * 1000)
#define AHT20_I2C_IDX 0
#define MAX_BRIGHTNESS 255

/* 创建所有任务 */
static void StartTask(void)
{
    uint32_t ret = 0;

    // 初始化

    // OLED初始化
    OledInit();
    OledFillScreen(0);

    SHT20_Init();

    // 灯初始化
    IoTGpioInit(IOT_IO_NAME_GPIO_9);
    IoSetFunc(IOT_IO_NAME_GPIO_9, IOT_IO_FUNC_GPIO_9_GPIO);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_9, IOT_GPIO_DIR_OUT);

    IoTGpioInit(IOT_IO_NAME_GPIO_5);
    IoSetFunc(IOT_IO_NAME_GPIO_5, IOT_IO_FUNC_GPIO_5_GPIO);
    IoTGpioRegisterIsrFunc(IOT_IO_NAME_GPIO_5, IOT_INT_TYPE_EDGE, IOT_GPIO_EDGE_FALL_LEVEL_LOW,
                           OnButtonPressed2, NULL);

    // 对UART1的一些初始化 Some initialization of UART1
    Uart1GpioInit();
    // 对UART1参数的一些配置 Some configurations of UART1 parameters
    Uart1Config();

    IoTWatchDogDisable();

    // // MAX30102 INT口初始化
    // IoTGpioInit(IOT_IO_NAME_GPIO_11);
    // IoSetFunc(IOT_IO_NAME_GPIO_11, IOT_IO_FUNC_GPIO_11_GPIO);
    // IoTGpioSetDir(IOT_IO_NAME_GPIO_11, IOT_GPIO_DIR_IN);

    // // MAX30102初始化
    // if (!maxim_max30102_reset())
    // {
    //     printf("reset error \r\n");
    // } // resets the MAX30102

    // // read and clear status register
    // uint8_t uch_dummy;
    // maxim_max30102_read_reg(0, &uch_dummy);
    // printf("reg status: %x \r\n", uch_dummy);

    // if (!maxim_max30102_init())
    // {
    //     printf("init error\r\n");
    // } // initializes the MAX30102

    // int32_t n_brightness = 0;
    // int32_t un_min = 0x3FFFF;
    // int32_t un_max = 0;

    // int n_ir_buffer_length = 500; // buffer length of 100 stores 5 seconds of samples running at 100sps
    // uint32_t aun_red_buffer[500]; // Red LED sensor data
    // uint32_t aun_ir_buffer[500];  // IR LED sensor data
    // int i = 0;
    // uint32_t un_prev_data;
    // float f_temp;
    // int32_t n_sp02;       // SPO2 value
    // int8_t ch_spo2_valid; // indicator to show if the SP02 calculation is valid
    // int32_t n_heart_rate; // heart rate value
    // int8_t ch_hr_valid;   // indicator to show if the heart rate calculation is valid

    // // read the first 500 samples, and determine the signal range
    // for (i = 0; i < n_ir_buffer_length; i++)
    // {
    //     while (1)
    //     {
    //         unsigned char data = 0;
    //         IoTGpioGetInputVal(IOT_IO_NAME_GPIO_11, &data);
    //         if (!data)
    //         {
    //             break;
    //         }
    //     } // wait until the interrupt pin asserts

    //     maxim_max30102_read_fifo((aun_red_buffer + i), (aun_ir_buffer + i)); // read from MAX30102 FIFO

    //     if (un_min > aun_red_buffer[i])
    //         un_min = aun_red_buffer[i]; // update signal min
    //     if (un_max < aun_red_buffer[i])
    //         un_max = aun_red_buffer[i]; // update signal max
    //     // printf("red=");
    //     // printf("%i", aun_red_buffer[i]);
    //     // printf(", ir=");
    //     // printf("%i\n\r", aun_ir_buffer[i]);
    // }
    // un_prev_data = aun_red_buffer[i];

    // // calculate heart rate and SpO2 after first 500 samples (first 5 seconds of samples)
    // maxim_heart_rate_and_oxygen_saturation(aun_ir_buffer, n_ir_buffer_length, aun_red_buffer, &n_sp02, &ch_spo2_valid, &n_heart_rate, &ch_hr_valid);

    // // Continuously taking samples from MAX30102.  Heart rate and SpO2 are calculated every 1 second
    // while (1)
    // {
    //     i = 0;
    //     un_min = 0x3FFFF;
    //     un_max = 0;

    //     // dumping the first 100 sets of samples in the memory and shift the last 400 sets of samples to the top
    //     for (i = 100; i < 500; i++)
    //     {
    //         aun_red_buffer[i - 100] = aun_red_buffer[i];
    //         aun_ir_buffer[i - 100] = aun_ir_buffer[i];

    //         // update the signal min and max
    //         if (un_min > aun_red_buffer[i])
    //             un_min = aun_red_buffer[i];
    //         if (un_max < aun_red_buffer[i])
    //             un_max = aun_red_buffer[i];
    //     }

    //     // take 100 sets of samples before calculating the heart rate.
    //     for (i = 400; i < 500; i++)
    //     {
    //         un_prev_data = aun_red_buffer[i - 1];
    //         while (1)
    //         {
    //             unsigned char data = 0;
    //             IoTGpioGetInputVal(IOT_IO_NAME_GPIO_11, &data);
    //             if (!data)
    //             {
    //                 break;
    //             }
    //         } // wait until the interrupt pin asserts
    //         maxim_max30102_read_fifo((aun_red_buffer + i), (aun_ir_buffer + i));

    //         if (aun_red_buffer[i] > un_prev_data) // just to determine the brightness of LED according to the deviation of adjacent two AD data
    //         {
    //             f_temp = aun_red_buffer[i] - un_prev_data;
    //             f_temp /= (un_max - un_min);
    //             f_temp *= MAX_BRIGHTNESS;
    //             n_brightness -= (int)f_temp;
    //             if (n_brightness < 0)
    //                 n_brightness = 0;
    //         }
    //         else
    //         {
    //             f_temp = un_prev_data - aun_red_buffer[i];
    //             f_temp /= (un_max - un_min);
    //             f_temp *= MAX_BRIGHTNESS;
    //             n_brightness += (int)f_temp;
    //             if (n_brightness > MAX_BRIGHTNESS)
    //                 n_brightness = MAX_BRIGHTNESS;
    //         }

    //         // printf("n_brightness: %d\r\n", n_brightness);

    //         // send samples and calculation result to terminal program through UART
    //         // printf("red=");
    //         // printf("%i", aun_red_buffer[i]);
    //         // printf(", ir=");
    //         // printf("%i", aun_ir_buffer[i]);
    //         // printf(", HR=%i, ", n_heart_rate);
    //         // printf("HRvalid=%i, ", ch_hr_valid);
    //         // printf("SpO2=%i, ", n_sp02);
    //         // printf("SPO2Valid=%i\n\r", ch_spo2_valid);
    //     }
    //     maxim_heart_rate_and_oxygen_saturation(aun_ir_buffer, n_ir_buffer_length, aun_red_buffer, &n_sp02, &ch_spo2_valid, &n_heart_rate, &ch_hr_valid);

    //     printf(", HR=%i, ", n_heart_rate);
    //     printf("HRvalid=%i, ", ch_hr_valid);
    //     printf("SpO2=%i, ", n_sp02);
    //     printf("SPO2Valid=%i\n\r", ch_spo2_valid);
    // }

    /********************************* NFC碰一碰联网 *********************************/
    //     nfc_Init();               // NFC 初始化
    //     uint8_t ndefLen = 0;      // ndef包的长度
    //     uint8_t ndef_Header = 0;  // ndef消息开始标志位-用不到
    //     uint32_t result_code = 0; // 函数的返回值
    //     // 读整个数据的包头部分，读出整个数据的长度
    //     if (result_code = NT3HReadHeaderNfc(&ndefLen, &ndef_Header) != true)
    //     {
    //         printf("NT3HReadHeaderNfc is failed. result_code = %d", result_code);
    //         return;
    //     }
    //     ndefLen += NDEF_HEADER_SIZE; // 加上头部字节

    //     uint8_t *ndefBuff = (uint8_t *)malloc(ndefLen + 1);
    //     if (ndefBuff == NULL)
    //     {
    //         console_log_error("ndefBuff malloc is Falied!");
    //         return;
    //     }

    //     if (result_code = get_NDEFDataPackage(ndefBuff, ndefLen) != HI_ERR_SUCCESS)
    //     {
    //         printf("get_NDEFDataPackage is failed. result_code = %d", result_code);
    //         return;
    //     }

    //     printf("start print ndefBuff.");
    //     for (size_t i = 0; i < ndefLen; i++)
    //     {
    //         printf("0x%x ", ndefBuff[i]);
    //     }
    //     printf("\n");

    // CONNECT_WIFI:
    //     if (NFC_configuresWiFiNetwork(ndefBuff) != HI_ERR_SUCCESS)
    //     {
    //         printf("nfc connect wifi is failed!");
    //         sleep(1);
    //         goto CONNECT_WIFI;
    //     }
    //     else
    //     {
    //         printf("nfc connect wifi is SUCCESS");
    //         sleep(1);
    //     }

    // LedControlTask();

    // WifiHotspotDemo();

    // OledDemo();

    // ButtonExample();

    // UartExampleEntry();

    // UDPTransport();

    // NfcExampleEntry();
    // C081NFCExampleEntry();

    WifiDemo();

    // AppDemoIot();

    // SHTDemo();
}

SYS_RUN(StartTask);