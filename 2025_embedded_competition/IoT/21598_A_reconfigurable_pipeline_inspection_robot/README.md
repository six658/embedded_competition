# 作品简介
本项目利用星闪无线通信技术，实现了一个用于天然气管道内部巡检的机器人控制系统。系统由两部分组成：星闪遥控手柄（Server端），作为控制终端，发送机器人控制指令；管道巡检机器人（Client端），接收指令并执行相应的PWM控制，驱动电机完成管道内部巡检任务。
```
├─client
│  ├─ini
│  └─src
└─server
    ├─ini
    └─src
```
# 代码介绍
1、星闪遥控手柄（Server端）
    文件：sle_server.c

    功能：

        初始化星闪通信模块

        广播自身作为可连接设备

        建立与机器人的星闪连接

        周期性发送控制指令（前进、后退、左转）
    关键代码
        /* 控制指令定义 */
        #define CMD_FORWARD   "FWD"
        #define CMD_BACKWARD  "BACK"
        #define CMD_LEFT      "LEFT"

        /* 控制任务函数 */
        static int example_led_control_task(const char *arg)
        {
            while (1)
            {
                // 发送前进指令
                example_sle_server_send_notify_by_handle((uint8_t*)CMD_FORWARD, strlen(CMD_FORWARD));
                osal_msleep(3000);
                
                // 发送后退指令
                example_sle_server_send_notify_by_handle((uint8_t*)CMD_BACKWARD, strlen(CMD_BACKWARD));
                osal_msleep(3000);
                
                // 发送左转指令
                example_sle_server_send_notify_by_handle((uint8_t*)CMD_LEFT, strlen(CMD_LEFT));
                osal_msleep(3000);
            }
            return 0;
        }

        /* 通过星闪发送指令 */
        static errcode_t example_sle_server_send_notify_by_handle(const uint8_t *data, uint8_t len)
        {
            // 创建并发送星闪通知
            ssaps_ntf_ind_t param = {0};
            param.handle = g_property_handle;
            // ...（完整实现见代码）
            return ssaps_notify_indicate(g_server_id, g_conn_id, &param);
        }
2、 管道巡检机器人（Client端）
    文件：sle_client.c

    功能：

        初始化星闪通信模块

        扫描并连接遥控手柄

        接收并解析控制指令

        执行对应的PWM控制

        驱动电机完成指定动作
    关键代码
        /* 前进控制实现 */
            static void pwm_taskQJ(void)
            {
                // 配置GPIO方向
                uapi_gpio_set_val(GPIO1, GPIO_LEVEL_HIGH);
                uapi_gpio_set_val(GPIO2, GPIO_LEVEL_LOW);
                uapi_gpio_set_val(GPIO3, GPIO_LEVEL_HIGH);
                uapi_gpio_set_val(GPIO4, GPIO_LEVEL_LOW);
                
                // 配置并启动PWM
                uapi_pwm_init();
                uapi_pwm_open(PWM_CHANNEL, &cfg_no_repeat);
                uapi_pwm_open(PWM_CHANNEL1, &cfg_no_repeat);
                uapi_pwm_start_group(PWM_GROUP_ID);
                uapi_pwm_start_group(PWM_GROUP_ID1);
                
                // 执行1秒
                uapi_tcxo_delay_ms(1000);
                
                // 停止PWM
                uapi_pwm_close(PWM_GROUP_ID);
                uapi_pwm_close(PWM_GROUP_ID1);
                uapi_pwm_deinit();
            }
# 使用说明
    硬件准备：

        两个支持星闪的开发板

        电机驱动模块

        直流电机

        电源系统

程序烧录：

    将sle_server.c及相关文件烧录到遥控手柄开发板

    将sle_client.c及相关文件烧录到机器人开发板

运行流程：

    启动巡检机器人（Client端），等待连接

    启动遥控手柄（Server端），自动连接机器人

    手柄周期性发送控制指令（前进→后退→左转）

    机器人接收指令并执行相应动作

指令扩展：

    在Server端添加新指令（如右转、停止）

    在Client端的execute_pwm_command()中添加对应处理

    实现新的PWM控制函数（如pwm_right()）