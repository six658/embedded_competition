#include "max30102.h"

int prev_ir_value = 0;
int prev_red_value = 0;


uint32_t MAX_Write_Data(uint8_t regAddr, uint8_t data, unsigned int dataLen)
{
    uint8_t buffer[2];
	buffer[0] = regAddr;
	buffer[1] = data;


	hi_i2c_data Data = { 0 };
    Data.send_buf = buffer;
    Data.send_len = 2;
    // uint32_t retval = hi_i2c_write(HI_I2C_IDX_0, MAX30102_WRITE_ADDR, &Data);
    // if (retval != HI_ERR_SUCCESS) {
    //     printf("wrong at MAX_WRITE_DATA!\n");
	// 	return 0;
    // }

	// return 1;

	return hi_i2c_write(HI_I2C_IDX_0, MAX30102_WRITE_ADDR, &Data);
}


uint32_t MAX_Read_Data(uint8_t regAddr, uint8_t* data, unsigned int dataLen)
{
	// printf("into EAD_Data!\n");
	uint8_t buffer[1];
	buffer[0] = regAddr;

	hi_i2c_data Data = { 0 };
    Data.send_buf = buffer;
    Data.send_len = 1;
	Data.receive_buf = data;
	Data.receive_len = dataLen;
    // uint32_t retval = hi_i2c_writeread(HI_I2C_IDX_0, MAX30102_WRITE_ADDR, &Data);
    // if (retval != HI_ERR_SUCCESS) {
    //     printf("wrong at MAX_READ_Data!\n");
	// 	return 0;
    // }

	// return 1;
	return hi_i2c_writeread(HI_I2C_IDX_0, MAX30102_WRITE_ADDR, &Data);
}


void max30102_reset(void)
{
	MAX_Write_Data(REG_MODE_CONFIG, 0x40, 1);
}

void max30102_init(void)
{ 
	uint8_t data;
	
	MAX_Write_Data(MODE_CONFIGURATION,0x40,1);  //reset the device
	
	MAX_Write_Data(INTERRUPT_ENABLE1,0xE0,1);
	MAX_Write_Data(INTERRUPT_ENABLE2,0x00,1);  //interrupt enable: FIFO almost full flag, new FIFO Data Ready,
																						 	//                   ambient light cancellation overflow, power ready flag, 
	sleep(1);																		//						    		internal temperature ready flag
	
	MAX_Write_Data(FIFO_WR_POINTER,0x00,1);
	MAX_Write_Data(FIFO_OV_COUNTER,0x00,1);
	MAX_Write_Data(FIFO_RD_POINTER,0x00,1);   //clear the pointer
	
	MAX_Write_Data(FIFO_CONFIGURATION,0x4F,1); //FIFO configuration: sample averaging(1),FIFO rolls on full(0), FIFO almost full value(15 empty data samples when interrupt is issued)  
	
	MAX_Write_Data(MODE_CONFIGURATION,0x03,1);  //MODE configuration:SpO2 mode
	
	MAX_Write_Data(SPO2_CONFIGURATION,0x2A,1); //SpO2 configuration:ACD resolution:15.63pA,sample rate control:200Hz, LED pulse width:215 us 
	
	MAX_Write_Data(LED1_PULSE_AMPLITUDE,0x2f,1);	//IR LED
	MAX_Write_Data(LED2_PULSE_AMPLITUDE,0x2f,1); //RED LED current
	
	MAX_Write_Data(TEMPERATURE_CONFIG,0x01,1);   //temp
	
	MAX_Read_Data(INTERRUPT_STATUS1,&data,1);
	MAX_Read_Data(INTERRUPT_STATUS2,&data,1);  //clear status
	
	
}


void max30102_FIFO_Read_Data(float *RED_channel_data, float *IR_channel_data)
{
	uint8_t buff[6]; //LSB

	int res;
	res = MAX_Read_Data(REG_FIFO_DATA, buff ,6);

	if(res == 0 )
	{
       *RED_channel_data=((buff[0]<<16)|(buff[1]<<8)|(buff[2]) & 0x03ffff);  //buff[0-2] 组合
	   *IR_channel_data=((buff[3]<<16)|(buff[4]<<8)|(buff[5]) & 0x03ffff);  //buff[3-5] 组合
	}

}

void process_data(int ir_value, int red_value, int* heart_rate, float* spo2) {
    // 计算当前的心率
    int delta = red_value - prev_red_value;
    if (delta > 10) {
        heart_rate = 60;
    } else if (delta < -10) {
        heart_rate = 0;
    } else {
        *heart_rate = (int)(60.0 * (float)delta / (float)prev_red_value);
    }
    prev_red_value = red_value;

    // 计算当前的血氧饱和度
    int ir_dc = ir_value;
    int red_dc = red_value;
    float ratio = (float)ir_dc / (float)red_dc;
    *spo2 = 104 - 17 * ratio;
}

/**
 * @brief read info 
 * 
 * @param pun_red_led 
 * @param pun_ir_led 
 */
void maxim_max30102_read_fifo(uint32_t *pun_red_led, uint32_t *pun_ir_led)
{
	uint32_t un_temp;
	unsigned char uch_temp;
	char ach_i2c_data[6];
	*pun_red_led = 0;
	*pun_ir_led = 0;

	//read and clear status register
	MAX_Read_Data(REG_INTR_STATUS_1, &uch_temp,1);
	MAX_Read_Data(REG_INTR_STATUS_2, &uch_temp,1);
 
	MAX_Read_Data(REG_FIFO_DATA, (uint8_t *)ach_i2c_data, 6);

	un_temp = (unsigned char)ach_i2c_data[0];
	un_temp <<= 16;
	*pun_red_led += un_temp;
	un_temp = (unsigned char)ach_i2c_data[1];
	un_temp <<= 8;
	*pun_red_led += un_temp;
	un_temp = (unsigned char)ach_i2c_data[2];
	*pun_red_led += un_temp;

	un_temp = (unsigned char)ach_i2c_data[3];
	un_temp <<= 16;
	*pun_ir_led += un_temp;
	un_temp = (unsigned char)ach_i2c_data[4];
	un_temp <<= 8;
	*pun_ir_led += un_temp;
	un_temp = (unsigned char)ach_i2c_data[5];
	*pun_ir_led += un_temp;
	*pun_red_led &= 0x03FFFF; //Mask MSB [23:18]
	*pun_ir_led &= 0x03FFFF;  //Mask MSB [23:18]
}

float max30102_getSpO2(float *ir_input_data,float *red_input_data,uint16_t cache_nums)
{
			float ir_max=*ir_input_data,ir_min=*ir_input_data;
			float red_max=*red_input_data,red_min=*red_input_data;
			float R;
			uint16_t i;
			printf("--------1----------%lf, %lf, %lf, %lf\n", ir_max, ir_min, red_max, red_min);
			for(i=1;i<cache_nums;i++)
			{
				if(ir_max<*(ir_input_data+i))
				{
					ir_max=*(ir_input_data+i);
				}
				if(ir_min>*(ir_input_data+i))
				{
					ir_min=*(ir_input_data+i);
				}
				if(red_max<*(red_input_data+i))
				{
					red_max=*(red_input_data+i);
				}
				if(red_min>*(red_input_data+i))
				{
					red_min=*(red_input_data+i);
				}
			}
			printf("-----------2-------------%lf, %lf, %lf, %lf\n", ir_max, ir_min, red_max, red_min);
			R=((ir_max+ir_min)*(red_max-red_min))/((red_max+red_min)*(ir_max-ir_min));
			printf("R is : %lf\n", R);
			return ((-45.060)*R*R + 30.354*R + 94.845);
}
uint16_t max30102_getHeartRate(float *input_data,uint16_t cache_nums)
{
		float input_data_sum_aver = 0;
		uint16_t i,temp;
		
		
		for(i=0;i<cache_nums;i++)
		{
		input_data_sum_aver += *(input_data+i);
		}
		input_data_sum_aver = input_data_sum_aver/cache_nums;
		for(i=0;i<cache_nums;i++)
		{
				if((*(input_data+i)>input_data_sum_aver)&&(*(input_data+i+1)<input_data_sum_aver))
				{
					temp = i;
					break;
				}
		}
		i++;
		for(;i<cache_nums;i++)
		{
				if((*(input_data+i)>input_data_sum_aver)&&(*(input_data+i+1)<input_data_sum_aver))
				{
					temp = i - temp;
					break;
				}
		}
		if((temp>14)&&(temp<100))
		{
			return 3000/temp;
		}
		else
		{
			return 0;
		}
}
