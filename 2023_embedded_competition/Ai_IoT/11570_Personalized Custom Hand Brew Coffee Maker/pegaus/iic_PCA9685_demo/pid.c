#include "pid.h"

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