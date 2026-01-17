#ifndef __ADS1115_H
#define __ADS1115_H

#define PGA_6144 0<<9	  //+-6.144V
#define PGA_4096 1<<9	  //+-4.096V
#define PGA_2048 2<<9	  //+-2.048V
#define PGA_1024 3<<9	  //+-1.024V
#define PGA_0512 4<<9	  //+-0.512V
#define PGA_0256 5<<9	  //+-0.256V

#define MUX_A0A1 0<<12	  //AINp=AIN0 and AINn=AIN1
#define MUX_A0A3 1<<12	  //AINp=AIN0 and AINn=AIN3
#define MUX_A1A3 2<<12	  //AINp=AIN1 and AINn=AIN3
#define MUX_A2A3 3<<12	  //AINp=AIN2 and AINn=AIN3
#define MUX_A0	 4<<12	  //AINp=AIN0 and AINn=GND
#define MUX_A1	 5<<12	  //AINp=AIN1 and AINn=GND
#define MUX_A2	 6<<12	  //AINp=AIN2 and AINn=GND
#define MUX_A3	 7<<12	  //AINp=AIN3 and AINn=GND

//DR[2:0]:Data rate
#define SPS8	0<<5	  //8 SPS
#define SPS16	1<<5	  //16 SPS
#define SPS32	2<<5	  //32 SPS
#define SPS64	3<<5	  //64 SPS
#define SPS128	4<<5	  //128 SPS
#define SPS250	5<<5	  //250 SPS
#define SPS475	6<<5	  //475 SPS
#define SPS860	7<<5	  //860 SPS

#define BASE	0x0003	  // 0x0003 Disable comparator and 

/* ADS1115寄存器地址 */
#define ConversionRegister		0x00
#define ConfigRegister			0x01
#define LoThreshRegister		0x02
#define HiThreshRegister		0x03

//sht30 addr
#define IA_I2C0                                    0
#define BH1750_ADDR                                0x23
#define SHT30_ADDR                                 0x44
#define ADS1115_ADDR                               0x48
#define reg_config_addr                            0x01
#endif