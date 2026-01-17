#ifndef BSP_SG90_H
#define BSP_SG90_H


void set_angle(int SG_GPIO , unsigned int duty);
void set_angle_by_degree(int SG_GPIO , unsigned int degree);

void Door_ON(void);
void Door_OFF(void);
void Window_ON(void);
void Window_OFF(void);




#endif
