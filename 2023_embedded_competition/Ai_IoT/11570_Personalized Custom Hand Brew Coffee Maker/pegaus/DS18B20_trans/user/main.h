#ifndef __MAIN_H
#define __MAIN_H

#define ABS(x) ((x)>0? (x):(-(x))) 
#define LIMIT_MAX_MIN(x, max, min)	(((x) <= (min)) ? (min):(((x) >= (max)) ? (max) : (x)))  //ÏÞ·ùºêº¯Êý

#include "stm32f10x.h"
#include "delay.h"
#include "pid.h"

#include <rthw.h>
#include "rtthread.h"

#endif

