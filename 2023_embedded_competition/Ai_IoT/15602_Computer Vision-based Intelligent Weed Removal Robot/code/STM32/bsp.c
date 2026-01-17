#include "bsp.h"

// LED显示当前运行状态，每10毫秒调用一次，LED灯每200毫秒闪烁一次。
// The LED displays the current operating status, which is invoked every 10 milliseconds, and the LED blinks every 200 milliseconds.  
void Bsp_Led_Show_State_Handle(void)
{
	static uint8_t led_count = 0;
	led_count++;
	if (led_count > 20)
	{
		led_count = 0;
		LED_TOGGLE();
	}
}


// The peripheral device is initialized  外设设备初始化
void Bsp_Init(void)
{
	Beep_On_Time(50);
	Motor_Init();
}


// main.c中循环调用此函数，避免多次修改main.c文件。
// This function is called in a loop in main.c to avoid multiple modifications to the main.c file
void Bsp_Loop(void)
{
	// Detect button down events   检测按键按下事件
	if (Key1_State(KEY_MODE_ONE_TIME))
	{
		Beep_On_Time(50);
		static int state = 0;
		state++;
		int speed = 0;
		if (state == 1)
		{
			speed = 500;
			//SERVO_1_HIGH();
			Motor_Set_Pwm(MOTOR_ID_M1, speed);
			Motor_Set_Pwm(MOTOR_ID_M2, speed);
			Motor_Set_Pwm(MOTOR_ID_M3, speed);
			Motor_Set_Pwm(MOTOR_ID_M4, speed);
			HAL_Delay(z/speed);
			Motor_Stop(1);
			SERVO_1_HIGH();
			//HAL_Delay(19000);
			SERVO_1_LOW();
			Motor_Set_Pwm(MOTOR_ID_M1, speed);
			Motor_Set_Pwm(MOTOR_ID_M2, speed);
			Motor_Set_Pwm(MOTOR_ID_M3, speed);
			Motor_Set_Pwm(MOTOR_ID_M4, speed);
			HAL_Delay(4800);
			Motor_Set_Pwm(MOTOR_ID_M1, -500);
			Motor_Set_Pwm(MOTOR_ID_M2, -500);
			Motor_Set_Pwm(MOTOR_ID_M3, speed);
			Motor_Set_Pwm(MOTOR_ID_M4, speed);
			HAL_Delay(TAngle/speed);
			Motor_Set_Pwm(MOTOR_ID_M1, speed);
			Motor_Set_Pwm(MOTOR_ID_M2, speed);
			Motor_Set_Pwm(MOTOR_ID_M3, speed);
			Motor_Set_Pwm(MOTOR_ID_M4, speed);
//			HAL_Delay(1900);
//			Motor_Set_Pwm(MOTOR_ID_M1, -500);
//			Motor_Set_Pwm(MOTOR_ID_M2, -500);
//			Motor_Set_Pwm(MOTOR_ID_M3, speed);
//			Motor_Set_Pwm(MOTOR_ID_M4, speed);
//			HAL_Delay(2650);
//			Motor_Set_Pwm(MOTOR_ID_M1, speed);
//			Motor_Set_Pwm(MOTOR_ID_M2, speed);
//			Motor_Set_Pwm(MOTOR_ID_M3, speed);
//			Motor_Set_Pwm(MOTOR_ID_M4, speed);
//			HAL_Delay(9800);
//			Motor_Stop(1);
//			SERVO_1_HIGH();
//			HAL_Delay(19000);
		}
		if (state == 2)
		{
			Motor_Stop(0);
			state=0;
		}

	}

	Bsp_Led_Show_State_Handle();
	Beep_Timeout_Close_Handle();
	HAL_Delay(10);
}
