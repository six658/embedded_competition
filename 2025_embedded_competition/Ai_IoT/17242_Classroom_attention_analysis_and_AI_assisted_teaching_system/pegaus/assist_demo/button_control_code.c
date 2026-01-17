/*
 * 按键控制蜂鸣器功能 - 完整实现代码
 * 
 * 此文件包含了添加按键控制功能所需的所有代码片段
 * 请按照BUTTON_CONTROL_GUIDE.md中的说明进行集成
 */

// ============================================================================
// 1. 头文件修改 (assist_demo.h) - 添加以下内容
// ============================================================================

// 按键控制相关定义
#define KEY_INTERRUPT_PROTECT_TIME  40    // 按键防抖时间（毫秒）
#define BUTTON_GPIO              8        // 按键GPIO引脚（使用GPIO8）
#define TICK_COUNT_MAX           100      // 避免计数器溢出的最大值

// 按键控制状态
typedef enum {
    BUTTON_CTRL_OFF = 0,    // 按键控制关闭（使用自动模式）
    BUTTON_CTRL_ON          // 按键控制开启（手动模式）
} ButtonControlMode;

// 函数声明（添加到assist_demo.h的函数声明部分）
void ButtonInit(void);  // 新增：按键初始化
void ButtonInterrupt(const char *param);  // 新增：按键中断处理函数

// ============================================================================
// 2. 实现文件修改 (assist_demo.c) - 添加以下内容
// ============================================================================

// 全局变量添加（放在其他全局变量后面）
/* 按键控制相关变量 */
static volatile unsigned int g_buttonTick = 0;          // 按键时间戳
static volatile unsigned int g_buttonPressCount = 0;    // 按键按下计数
static volatile ButtonControlMode g_buttonControlMode = BUTTON_CTRL_OFF;  // 按键控制模式

// 按键中断处理函数
void ButtonInterrupt(const char *param)
{
    (void)param;  // 避免未使用参数警告
    unsigned int currentTick = hi_get_tick();
    unsigned int tickInterval = currentTick - g_buttonTick;
    
    printf("Button interrupt triggered\r\n");
    
    // 按键防抖处理
    if (tickInterval < KEY_INTERRUPT_PROTECT_TIME) {
        printf("Button interrupt ignored (debounce)\r\n");
        return;
    }
    
    g_buttonTick = currentTick;
    g_buttonPressCount++;
    
    // 每按一次按键，在三种模式间切换：
    // 1. 自动模式（根据分数控制）
    // 2. 手动关闭
    // 3. 手动间歇模式
    switch (g_buttonPressCount % 3) {
        case 0:
            // 自动模式：根据分数控制蜂鸣器
            g_buttonControlMode = BUTTON_CTRL_OFF;
            ProcessScoreData(g_currentScore);  // 重新按分数处理
            OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_0, "Mode: Auto      ", OLED_DISPLAY_STRING_TYPE_1);
            printf("Button: Auto mode\r\n");
            break;
        case 1:
            // 手动关闭模式
            g_buttonControlMode = BUTTON_CTRL_ON;
            SetBeepStatus(BEEP_OFF);
            OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_0, "Mode: Manual OFF", OLED_DISPLAY_STRING_TYPE_1);
            printf("Button: Manual OFF mode\r\n");
            break;
        case 2:
            // 手动间歇模式
            g_buttonControlMode = BUTTON_CTRL_ON;
            SetBeepStatus(BEEP_INTERMITTENT);
            OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_0, "Mode: Manual INT", OLED_DISPLAY_STRING_TYPE_1);
            printf("Button: Manual INTERMITTENT mode\r\n");
            break;
    }
    
    // 防止计数器溢出
    if (g_buttonPressCount >= TICK_COUNT_MAX) {
        g_buttonPressCount = 0;
    }
}

// 按键初始化函数
void ButtonInit(void)
{
    unsigned int ret;
    
    // 初始化按键GPIO
    IoTGpioInit(BUTTON_GPIO);
    IoSetFunc(BUTTON_GPIO, IO_FUNC_GPIO_OUT);  // 设置为普通GPIO功能
    IoTGpioSetDir(BUTTON_GPIO, IOT_GPIO_DIR_IN);  // 设置为输入模式
    IoSetPull(BUTTON_GPIO, IOT_IO_PULL_UP);  // 设置上拉电阻
    
    // 注册按键中断，下降沿触发
    ret = IoTGpioRegisterIsrFunc(BUTTON_GPIO, IOT_INT_TYPE_EDGE,
                                IOT_GPIO_EDGE_FALL_LEVEL_LOW, ButtonInterrupt, NULL);
    if (ret == IOT_SUCCESS) {
        printf("Button GPIO%d interrupt registered successfully\r\n", BUTTON_GPIO);
        g_buttonTick = hi_get_tick();  // 初始化时间戳
    } else {
        printf("Failed to register button interrupt, error: %d\r\n", ret);
    }
}

// ============================================================================
// 3. 修改现有函数
// ============================================================================

// 修改ProcessScoreData函数，在原有基础上添加按键控制逻辑
void ProcessScoreData(int score)
{
    ScoreLevel level = GetScoreLevel(score);
    BeepStatus beepStatus;
    
    g_currentScore = score;
    g_currentLevel = level;
    
    /* 根据分数等级设置LED颜色（保持原有逻辑不变）*/
    switch (level) {
        case SCORE_LEVEL_EXCELLENT:
            SetLedColor(LED_GREEN);
            OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_6, "Grade: Excellent",
                       OLED_DISPLAY_STRING_TYPE_1);
            break;
        case SCORE_LEVEL_GOOD:
            SetLedColor(LED_YELLOW);
            OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_6, "Grade: Good     ",
                       OLED_DISPLAY_STRING_TYPE_1);
            break;
        case SCORE_LEVEL_POOR:
            SetLedColor(LED_RED);
            OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_6, "Grade: Poor     ",
                       OLED_DISPLAY_STRING_TYPE_1);
            break;
        case SCORE_LEVEL_FAIL:
            SetLedColor(LED_RED);
            OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_6, "Grade: Fail     ",
                       OLED_DISPLAY_STRING_TYPE_1);
            break;
    }
    
    /* 只有在自动模式下才根据分数控制蜂鸣器 */
    if (g_buttonControlMode == BUTTON_CTRL_OFF) {
        // 根据新需求：分数高于阈值关闭蜂鸣器，低于阈值使用间歇模式
        if (score >= SCORE_BEEP_THRESHOLD) {
            beepStatus = BEEP_OFF;  // 分数高于预定值时关闭蜂鸣器
        } else {
            beepStatus = BEEP_INTERMITTENT;  // 分数低于预定值时使用间歇模式
        }
        SetBeepStatus(beepStatus);
    } else {
        // 手动模式下，保持当前蜂鸣器状态不变
        beepStatus = g_beepTargetStatus;
    }
    
    /* 显示分数 */
    char scoreStr[32];
    sprintf(scoreStr, "Score: %d      ", score);
    OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_5, scoreStr, OLED_DISPLAY_STRING_TYPE_1);
    
    /* 显示蜂鸣器状态 */
    if (beepStatus == BEEP_INTERMITTENT) {
        OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "Beep: INTERMITTENT",
                   OLED_DISPLAY_STRING_TYPE_1);
    } else if (beepStatus == BEEP_ON) {
        OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "Beep: ON        ",
                   OLED_DISPLAY_STRING_TYPE_1);
    } else {
        OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "Beep: OFF       ",
                   OLED_DISPLAY_STRING_TYPE_1);
    }
    
    IOT_LOG_DEBUG("Score: %d, Level: %d, Beep: %s\r\n", score, level, 
                  (beepStatus == BEEP_INTERMITTENT) ? "INTERMITTENT" : 
                  ((beepStatus == BEEP_ON) ? "ON" : "OFF"));
}

// 修改AssistDemoInit函数，添加按键初始化
void AssistDemoInit(void)
{
    /* 初始化OLED显示 */
    IoTI2cInit(IOT_I2C_IDX_0, HI_I2C_IDX_BAUDRATE);
    IoTGpioInit(HI_GPIO_13);
    IoSetFunc(HI_GPIO_13, HI_I2C_SDA_SCL);
    IoTGpioInit(HI_GPIO_14);
    IoSetFunc(HI_GPIO_14, HI_I2C_SDA_SCL);
    
    OledInit();
    OledFillScreen(OLED_CLEAN_SCREEN);
    OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_0, "Mode: Auto      ", OLED_DISPLAY_STRING_TYPE_1);  // 修改：显示模式
    OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_1, "System Ready    ", OLED_DISPLAY_STRING_TYPE_1);
    
    /* 初始化LED和蜂鸣器 */
    SetLedColor(LED_OFF);
    SetBeepStatus(BEEP_OFF);
    
    /* 初始化按键 - 新增 */
    ButtonInit();
    
    IOT_LOG_DEBUG("Assist Demo Initialized\r\n");
}

// ============================================================================
// 4. 集成说明
// ============================================================================

/*
集成步骤：

1. 将上述头文件定义添加到 assist_demo.h 中
2. 将全局变量添加到 assist_demo.c 的全局变量部分
3. 将 ButtonInterrupt 和 ButtonInit 函数添加到 assist_demo.c 中
4. 替换 ProcessScoreData 函数为上述修改版本
5. 替换 AssistDemoInit 函数为上述修改版本
6. 编译并测试

硬件连接：
- 将按键一端连接到GPIO8
- 按键另一端连接到GND
- GPIO8将自动配置为上拉输入模式

使用方法：
- 按键按下：在三种模式间循环切换
- 模式显示：OLED第一行显示当前模式
- 自动模式：根据分数自动控制蜂鸣器
- 手动模式：忽略分数，强制设置蜂鸣器状态

注意事项：
- 确保GPIO8未被其他功能占用
- 按键按下时应产生下降沿信号
- 防抖时间设置为40毫秒，可根据实际情况调整
*/ 