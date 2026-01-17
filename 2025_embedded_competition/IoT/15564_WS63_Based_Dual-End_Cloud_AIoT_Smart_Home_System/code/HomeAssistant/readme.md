# 双端云AIOT Home assistant部分


本项目实现通过本地虚拟机搭建Home assitant服务器。可使用MQTT控制开关灯、转风扇及查看温湿度、光照度等基本功能，对操作页面进行美化，以及智能化设计，实现了手机、平板、电脑等可联网设备的多端控制，进行家居控制和护理。



### 实现步骤

1. 在本地虚拟机上`这里使用Hyper-V`搭建home assistant服务器
![1.png](pic/1.png)

```
[搭建方法](https://zhuanlan.zhihu.com/p/611203682)
```
2. 下载相关加载项`核心是mqtt`以及相关主题美化
![2.png](pic/2.png)
3. 阅读mqtt组件的文档，配置相应实体，即开关、传感器、风扇等控制器
```
具体配置在configuration.yaml文件内
```
![3.png](pic/3.png)

4.美化操作页面，搭建户型图，实现智能化交互
![4.png](pic/4.png)
![5.png](pic/5.png)
```
具体配置代码在home.yaml文件内
```


### 使用方法

Home Assistant 配置文件使用指南
本配置文件实现了与 MQTT 设备的集成，主要包含以下核心功能模块：

1. 基础服务配置
default_config：加载 Home Assistant 默认集成组件

frontend：从 themes 目录加载前端主题

automation/script/scene：分别通过外部 YAML 文件管理自动化、脚本和场景

http：启用代理支持（信任代理 192.168.85.135）

2. MQTT 设备集成
🎛️ 开关设备 (3个)
主题结构：switch1, switch2, switch3

控制特性：

ON 指令 → 发送 {"state":"ON"}

OFF 指令 → 发送 {"state":"OFF"}

状态实时同步（非乐观模式）

使用示例：

yaml
service: mqtt.publish
data:
  topic: "switch1"
  payload: "{\"state\":\"ON\"}"
💡 灯光设备 (1个)
主题：pub_topic

能力：

亮度调节 (brightness: true)

RGB 色彩控制 (supported_color_modes: ["rgb"])

特效支持 (effect: true)

控制协议：JSON 格式双向通信

📊 传感器组 (3合1)
共用主题：sensor1

数据解析：

json
{
  "temperature": 25.3,  // 温度(°C)
  "humidity": 45,       // 湿度(%)
  "brightness": 70      // 光照(%)
}
温度值保留1位小数

🌪️ 风扇设备 (3个)
基础型号：Fan1(主题:fan), Fan2(主题:fan2), motor(主题:motor)

高级功能：

yaml
percentage_command_topic: "fan"   # 百分比调速 (1-100%)
direction_control:                # 风向控制
  - forward（正向）
  - reverse（反向）
oscillation_control:              # 摆头功能
preset_modes:                     # 预设模式
  - auto/smart/whoosh/eco/breeze
调速范围：1%-100%（无级变速）

3. 重要注意事项
开关逻辑反转：
payload_on 实际发送 OFF 指令，设计时需确认物理设备接线逻辑

风扇协议规范：
调速指令需发送 JSON 格式：{"percentage": 50}
方向控制需转换值：forward → fwd, reverse → rev

主题命名规范：
设备实际固件需严格匹配配置中的主题名称（如 switch1/sensor1）

代理配置：
若部署在反向代理后，需确保 192.168.85.135 为真实代理 IP

4. 设备接入建议

![6.png](pic/6.png)


验证步骤：

使用 MQTT 客户端监听 switch1 主题

在 HA 界面操作开关

确认收到 {"state":"ON"} 或 {"state":"OFF"}

此配置适用于支持标准 MQTT 协议的 IoT 设备，开发者需根据实际硬件调整主题名称和协议细节。
