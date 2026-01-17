#ifndef __SERVO_H__
#define __SERVO_H__

/**
 * @brief 初始化舵机硬件，并启动后台自动控制循环。
 *        主程序调用此函数后，舵机将根据系统状态自动开关窗。
 * @return int 0 表示成功, 其他值表示失败。
 */
int S92RInit(void);

void Servo_SetAngleByDegree(int degree);
void CloseWindow(void);
void OpenWindow(void);

#endif