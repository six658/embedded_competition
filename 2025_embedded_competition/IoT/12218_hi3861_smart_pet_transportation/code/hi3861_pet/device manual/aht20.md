## 利用I2C总线获取AHT20温湿度传感器数据

## 1. 介绍

AHT20是一款高性能的数字式温湿度传感器，由知名厂商制造。其精准的温湿度测量能力和便捷的接口使其广泛应用于各种领域。

## 2. 技术规格

- **温度测量范围**：-40°C 到 125°C
- **湿度测量范围**：0% 到 100% 相对湿度
- **温度精度**：±0.3°C
- **湿度精度**：±2% 相对湿度
- **工作电压**：1.8V 到 3.6V
- **通信接口**：I2C
- **尺寸**：2.5mm x 2.5mm x 0.9mm![aht20](aht20.assets/aht20.jpg)

## 3. 接口和通信原理

AHT20传感器通过I2C接口与主控制器通信。以下是基本的通信步骤：

1. 发送启动测量命令

2. 等待传感器完成测量

3. 读取温度和湿度数据

   ![aht20](aht20.assets/aht20.png)

### 初始化传感器

在开始使用AHT20传感器之前，需要进行初始化设置，包括配置I2C地址等。

### 读取温湿度数据

通过发送读取命令，可以获取传感器测量的温度和湿度数值。

### 电源管理

AHT20支持低功耗模式，可以通过控制特定寄存器来实现低功耗操作。

## 5. 案例代码

以下是一个简单的示例代码，演示如何初始化AHT20传感器并读取温湿度数据：

```c
// 读取温湿度数据
int GetTempHumiLevel(float *temp, float *humi)
{
	// 初始化AHT20数字温湿度传感器
	InitTempHumiSensor();
    // 接收接口的返回值
    uint32_t retval = 0;

    // 启动测量
    retval = AHT20_StartMeasure();
    if (retval != IOT_SUCCESS)
    {
        printf("trigger measure failed!\r\n");
        return -1;
    }

    // 接收测量结果
    retval = AHT20_GetMeasureResult(temp, humi);
    if (retval != IOT_SUCCESS)
    {
        printf("get data failed!\r\n");
        return -1;
    }

    // 输出测量结果
    printf("temperature: %.2f, humidity: %.2f\r\n", *temp, *humi);

    // 返回成功
    return 0;
}
```