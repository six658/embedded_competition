#ifndef __IO_PROJECT__
#define __IO_PROJECT__

void IOTask(void);
void motor_switch(void);
void test_01(void);
void Motor_open_time(int id,int time);
typedef struct
{
	int CA_mode;   
	int MG_mode;   
	int KH_mode;  
    int CA_time;   
	int MG_time;   
	int KH_time; 
    int all_mode;
}TIME_RUN;

extern int switch1;
extern int switch2;
extern int switch3;
extern int switch4;
extern int switch5;
extern int switch6;

extern TIME_RUN TIME;
#endif