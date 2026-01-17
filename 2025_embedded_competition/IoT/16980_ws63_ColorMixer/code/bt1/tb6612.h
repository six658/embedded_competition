#ifndef __MOTOR_CONTROL_H__
#define __MOTOR_CONTROL_H__

/*
 * ==============================================================================
 * ===                     MOTOR CONTROL MODULE - PUBLIC API                    ===
 * ==============================================================================
 */

/*
 * ==============================================================================
 * ===                          Public Definitions                            ===
 * ==============================================================================
 */
// --- 任務配置 (Task Configuration) ---
#define MOTOR_TASK_PRIO          37
#define MOTOR_TASK_STACK_SIZE    0x1000

/*
 * ==============================================================================
 * ===                        Public Function Prototypes                        ===
 * ==============================================================================
 */

/**
 * @brief 初始化所有馬達所需的 GPIO 引腳。
 */
void MotorDriverInit(void);

/**
 * @brief 根據選擇來啟動對應的馬達。
 */
int Choose(int choice, int volumn);
int transformer(int value);
#endif /* __MOTOR_CONTROL_H__ */ 