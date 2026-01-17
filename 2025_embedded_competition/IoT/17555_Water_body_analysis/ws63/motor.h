#ifndef _MOTOR_H_
#define _MOTOR_H_

#include <stdint.h>
#include "errcode.h"


#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif

void deliver_motor_start(void);
void left_motor_ahead(void);
void right_motor_ahead(void);
void left_motor_back(void);
void right_motor_back(void);
void self_left(void);
void self_right(void);
void motor_stop(void);
void deliver_motor_stop(void);
void deliverstatus(char *deliver);
void robotstatus(char *leftmotor,char *rightmotor);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif 
#endif