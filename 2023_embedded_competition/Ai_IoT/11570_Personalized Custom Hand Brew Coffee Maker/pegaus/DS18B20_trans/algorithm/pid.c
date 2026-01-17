/**********************************************************************************************************
 * @文件     pid.c
 * @说明     pid算法
 * @版本  	 V1.0
 * @作者     黄志雄
 * @日期     2020.1
**********************************************************************************************************/
#include "main.h"

/**********************************************************************************************************
*函 数 名: PID_Calc
*功能说明: PID反馈算法
*形    参: PID_Struct *P  PID参数结构体
  *        ActualValue    PID计算反馈量（当前真实检测值）
*返 回 值: PID反馈计算输出值
**********************************************************************************************************/
float PID_Calc(Pid_Typedef *P, float ActualValue)
{
		P->PreError = P->SetPoint - ActualValue;
		P->dError = P->PreError - P->LastError;
	
		P->SetPointLast = P->SetPoint;
	
		P->SumError += P->PreError;
		P->LastError = P->PreError;
		
		if(P->SumError >= P->IMax)
			P->SumError = P->IMax;
		else if(P->SumError <= -P->IMax)
			P->SumError = -P->IMax;
		
		P->POut = P->P * P->PreError;
		P->IOut = P->I * P->SumError;
		P->DOut = P->D * P->dError;
		
		return LIMIT_MAX_MIN(P->POut+P->IOut+P->DOut,P->OutMax,-P->OutMax); 
}

void pid_Init(Pid_Typedef *P,float Pid_P,float Pid_I,float Pid_D,float Pid_OutMax,float Pid_IMax)
{
	P->LastError = 0;
	P->IMax = Pid_IMax;
	P->P = Pid_P;
	P->I = Pid_I;
	P->D = Pid_D;
	P->OutMax = Pid_OutMax;
}
