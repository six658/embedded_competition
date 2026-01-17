#ifndef PID_H
#define PID_H
#define LIMIT_MAX_MIN(x, max, min)	(((x) <= (min)) ? (min):(((x) >= (max)) ? (max) : (x)))
typedef struct PID{
		float SetPoint;			//设定目标值
	    float SetPointLast;

		float P;						//比例常数
		float I;						//积分常数
		float D;						//微分常数
		
		float LastError;		//前次误差
		float PreError;			//当前误差
		float SumError;			//积分误差
		float dError;
	
		float IMax;					//积分限制
		
		float POut;					//比例输出
		float IOut;					//积分输出
		float DOut;					//微分输出
		float OutMax;       //限幅
}Pid_Typedef;

float PID_Calc(Pid_Typedef *P, float ActualValue);
void pid_Init(Pid_Typedef *P,float Pid_P,float Pid_I,float Pid_D,float Pid_OutMax,float Pid_IMax);

#endif