
#ifndef __E53_SF1_H__
#define __E53_SF1_H__

/***************************************************************
* 名		称: GasStatus_ENUM
* 说    明：枚举状态结构体
***************************************************************/
typedef enum
{
	__OFF = 0,
	__ON
} E53_SF1_Status_ENUM;

void Init_E53_SF1(void);
void MQ2_PPM_Calibration(void);
float Get_MQ2_PPM(void);
void Beep_StatusSet(E53_SF1_Status_ENUM status);


#endif /* __E53_SF1_H__ */

