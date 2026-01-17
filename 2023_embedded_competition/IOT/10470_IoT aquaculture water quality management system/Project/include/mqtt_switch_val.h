#ifndef __MQTT_SWITCH_VAL__
#define __MQTT_SWITCH_VAL__

#include "MQTTClient.h"
#include "onenet.h"
typedef struct 
{
    int star_time_hour_val;
	int star_time_min_val;
	int star_time_sec_val;
}star_time;

typedef struct 
{
	int end_time_hour_val;
	int end_time_min_val;
	int end_time_sec_val;
}end_time;

typedef struct
{
    float temper;
	float PH_val;
	int ORP_val;
    star_time star_time_val;
    end_time end_time_val;
}switch_condition;

extern switch_condition led_switch_con;
extern switch_condition O2_switch_con;
extern switch_condition add_temp_switch_con;
extern switch_condition Pumps_switch_con;
extern switch_condition open_Pumps_switch_con;

void value_judge(char *recv_data);
void messageArrived(char *recv_data);




#endif