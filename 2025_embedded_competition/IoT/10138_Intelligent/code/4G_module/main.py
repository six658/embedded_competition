import voiceCall
import sms
import _thread
import utime
import log
import math
from machine import Pin, I2C, RTC, WDT, UART, ExtInt
import cellLocator
from umqtt import MQTTClient
from TenCentYun import TXyun
import ujson
import checkNet
import osTimer  # 导入osTimer模块
from math import radians, cos, sin, asin, sqrt

uart0 = None  # 声明全局变量

phone_commend_log = log.getLogger("phone_commend")
location_log = log.getLogger("Location")  # 设置定位获取部分日志标签为Location
cloud_log = log.getLogger("极速版Cloud")  # 添加腾讯云日志标签

Call_Phone_Num = "13189941518"  # 紧急联系人电话

sms_data1 = "车辆行驶状态异常，当前车辆定位为："
sms_data2 = "当前车辆上锁定位异常，当前定位为："

work_mode = "lock"  # 工作模式（上锁/解锁）
debug_mode = False  # 调试模式状态

token = "Dx9267jxD9CZ7R6p"  # 基站定位秘钥

# 全局变量存储第一次上锁的位置
lock_base_location = None  # 存储第一次上锁时的定位位置 [经度, 纬度]
lock_base_time = None  # 存储第一次上锁的时间

# ↓腾讯云物联网平台对接参数↓
productID = "UASB2ZNNMU"  # 产品标识
devicename = "TEXT"  # 设备名称
devicePsk = "wJerBYjfWVn3BQ72S+FJrg=="  # 设备密钥（一型一密认证此参数传入None， 参照接入腾讯云应用开发指导）
ProductSecret = None  # 产品密钥（一机一密认证此参数传入None，参照接入腾讯云应用开发指导）
UserName = "UASB2ZNNMUTEXT;12010126;YORMN;1751382594"
Password = "5d3c927220d1d26430b17d25318ee2e697431c4084b505d15a4a45223b4856f6;hmacsha256"
report_topic = "$thing/up/property/UASB2ZNNMU/TEXT"  # 输入自定义的Topic
issued_topic = "$thing/down/property/UASB2ZNNMU/TEXT"

# ------------------------------------------------------------------------- #
tenxun = TXyun(productID, devicename, devicePsk, ProductSecret)  # 创建连接对象

# 添加腾讯云连接状态变量
cloud_connected = False

# 创建定位定时极速版
loc_timer = osTimer()  # 使用osTimer创建定位定时器
loc_interval = 300000  # 定位间隔时间(毫秒)，5分钟（极速版Cloud）


def haversine(lon1, lat1, lon2, lat2):
    """
    计算两个经纬度坐标之间的距离（单位：米）
    使用 Haversine 公式
    """
    # 将十进制度数转化为弧度
    lon1, lat1, lon2, lat2 = map(radians, [lon1, lat1, lon2, lat2])

    # Haversine 公式
    dlon = lon2 - lon1
    dlat = lat2 - lat1
    a = sin(dlat / 2)  **  2 + cos(lat1) * cos(lat2) * sin(dlon / 2) ** 2
    c = 2 * asin(sqrt(a))

    # 地球半径（米）
    r = 6371000
    return c * r


def connect_tencent_cloud():
    """连接腾讯云物联网平台"""
    global cloud_connected
    try:
        # 设置MQTT
        tenxun.setMqtt()
        # 设置消息回调
        tenxun.setCallback(cloud_callback)
        # 订阅下发主题
        tenxun.subscribe(issued_topic, 1)
        # 启动连接
        tenxun.start()
        cloud_connected = True
        cloud_log.info("成功连接腾讯云平台")
        return True
    except Exception as e:
        cloud_log.error("连接腾讯云失败: {}".format(e))
        cloud_connected = False
        return False


def cloud_callback(topic, msg):
    """处理云端下发的消息"""
    try:
        msg_data = msg.decode()
        cloud_log.info("收到云端消息: Topic={}, Msg={}".format(topic.decode(), msg_data))

        # 解析JSON数据
        data = ujson.loads(msg_data)

        # 处理控制命令
        if data.get("极速版") == "control":
            params = data.get("params", {})
            # 处理模式切换命令
            if "mode" in params:
                mode = params["mode"]
                if mode == "lock":
                    set_work_mode("lock")
                elif mode == "unlock":
                    set_work_mode("unlock")
                cloud_log.info("已设置工作模式: {}".format(mode))
    except Exception as e:
        cloud_log.error("处理云端消息异常: {}".format(e))


def report_status_to_tencent(longitude, latitude):
    """向腾讯云上报设备状态（包含位置和工作模式）"""
    if not cloud_connected:
        cloud_log.warning("未连接腾讯云，尝试重新连接...")
        if not connect_tencent_cloud():
            return False

    try:
        # 构造上报消息
        report_msg = {
            "method": "report",
            "clientToken": "status_report",
            "params": {
                "GPS_Info": {
                    "longitude": longitude,
                    "latitude": latitude
                },
                "Mode": work_mode
            }
        }
        msg_json = ujson.dumps(report_msg)

        # 发布消息
        tenxun.publish(report_topic, msg_json)
        cloud_log.info("设备状态上报成功: 经度={}, 纬度={}, 模式={}".format(
            longitude, latitude, work_mode))
        return True
    except Exception as e:
        cloud_log.error("状态上报失败: {}".format(e))
        return False


def disconnect_tencent_cloud():
    """断开腾讯云连接"""
    global cloud_connected
    try:
        tenxun.disconnect()
        cloud_connected = False
        cloud_log.info("已断开腾讯云连接")
    except Exception as e:
        cloud_log.error("断开连接失败: {}".format(e))


def set_work_mode(new_mode):
    """设置工作模式并上报状态"""
    global work_mode, lock_base_location, lock_base_time

    if work_mode != new_mode:
        phone_commend_log.info("===== 工作模式切换 =====")
        phone_commend_log.info("当前模式: {} → 新模式: {}".format(work_mode, new_mode))
        work_mode = new_mode

        # 根据工作模式启动或停止定位定时器
        if work_mode == "lock":
            phone_commend_log.info("进入上锁模式，启动定时定位")

            # 重置基准位置
            lock_base_location = None
            lock_base_time = None

            # 启动定时定位
            ret = loc_timer.start(loc_interval, 1, timed_location)
            if ret == 0:
                phone_commend_log.info("定时定位启动成功，间隔: {}毫秒".format(loc_interval))
            else:
                phone_commend_log.error("定时定位启动失败，错误码: {}".format(ret))

            # 立即执行首次定位
            try:
                phone_commend_log.info("执行首次定位...")
                loc_data = GPS_cellLocator()
                phone_commend_log.info("首次定位成功: 经度={}, 纬度={}".format(loc_data[0], loc_data[1]))

                # 存储第一次上锁的位置和时间
                lock_base_location = (loc_data[0], loc_data[1])
                lock_base_time = utime.time()
                phone_commend_log.info("存储基准位置: {}, 时间: {}".format(lock_base_location, lock_base_time))

                report_status_to_tencent(loc_data[0], loc_data[1])
            except Exception as e:
                phone_commend_log.error("首次定位失败: {}".format(e))
        else:
            # 解锁模式停止定位
            phone_commend_log.info("进入解锁模式，停止定时定位")
            ret = loc_timer.stop()
            if ret == 0:
                phone_commend_log.info("定时定位已停止")
            else:
                phone_commend_log.error("停止定时定位失败，错误码: {}".format(ret))

        # 主动上报状态
        phone_commend_log.info("上报当前工作模式: {}".format(work_mode))
        report_status_to_tencent(0, 0)  # 使用0,0表示位置未知
        phone_commend_log.info("===== 模式切换完成 =====")


def timed_location(arg):
    """定时定位回调函数（osTimer会传入一个参数）"""
    if work_mode == "lock":
        try:
            phone_commend_log.info("[上锁模式] 执行定时定位任务...")
            loc_data = GPS_cellLocator()
            current_location = (loc_data[0], loc_data[1])
            phone_commend_log.info("[定位成功] 经度={}, 纬度={}".format(loc_data[0], loc_data[1]))

            # 检查基准位置是否存在
            if lock_base_location:
                # 计算当前位置与基准位置的距离
                distance = haversine(lock_base_location[0], lock_base_location[1],
                                     loc_data[0], loc_data[1])
                phone_commend_log.info("[距离检测] 当前位置距离基准位置: {:.2f}米".format(distance))

                # 如果距离超过1000米，触发报警
                if distance > 1000 or debug_mode:  # 调试模式下也触发报警
                    phone_commend_log.warning("[报警] 车辆移动超过1000米!")
                    # 发送报警短信
                    location_str = "经度:{0},纬度:{1}".format(loc_data[0], loc_data[1])
                    sms_content = "当前车辆上锁状态异常:"
                    # 单条短信发送（避免拆分）
                    sms.sendPduMsg(Call_Phone_Num, sms_content, 'UCS2')
                    sms.sendPduMsg(Call_Phone_Num, location_str, 'UCS2')
                    # 可选：拨打紧急电话
                    # voiceCall.callStart(Call_Phone_Num)
            else:
                # 如果基准位置不存在，设置为当前定位
                phone_commend_log.info("[基准位置] 设置当前定位为基准位置")
                lock_base_location = current_location
                lock_base_time = utime.time()

            # 上报位置信息
            report_status_to_tencent(loc_data[0], loc_data[1])
        except Exception as e:
            phone_commend_log.error("[定位失败] 错误: {}".format(e))


def uart0_init():
    global uart0
    uart0 = UART(UART.UART2, 115200, 8, 0, 1, 0)
    uart0.set_callback(callback)
    phone_commend_log.info("串口0初始化完成")


def callback(para):
    try:
        if uart0.any() > 0:
            data = uart0.read(uart0.any())  # 动态读取所有数据
            phone_commend_log.info("data:{}".format(data))
            data_analy(data)
    except Exception as e:
        phone_commend_log.info("UART中断异常: {}".format(e))


def uartWrite(msg):
    uart0.write(msg)


def data_analy(received_data):
    phone_commend_log.info("data_analy")
    if received_data == b'\x20':
        try:
            loc_data = GPS_cellLocator()
            # 兼容旧版Python的字符串格式化
            location_str = "经度:{0},纬度:{1}".format(loc_data[0], loc_data[1])
            sms.sendPduMsg(Call_Phone_Num, sms_data1, 'UCS2')
            sms.sendPduMsg(Call_Phone_Num, location_str, 'UCS2')
            voiceCall.callStart(Call_Phone_Num)
            phone_commend_log.info("已触发紧急模式1：短信+电话报警")
        except Exception as e:
            phone_commend_log.error("报警发送失败: {}".format(e))
    elif received_data == b'\x21':
        try:
            loc_data = GPS_cellLocator()
            # 兼容旧版Python的字符串格式化
            location_str = "经度:{0},纬度:{1}".format(loc_data[0], loc_data[1])
            sms.sendPduMsg(Call_Phone_Num, sms_data2, 'UCS2')
            sms.sendPduMsg(Call_Phone_Num, location_str, 'UCS2')
        except Exception as e:
            phone_commend_log.error("位置异常警报发送失败: {}".format(e))

    elif received_data == b'\x01':  # 接收到解锁指令
        set_work_mode("unlock")  # 修改为调用set_work_mode

    elif received_data == b'\x02':  # 接收到上锁指令
        set_work_mode("lock")  # 修改为调用set_work_mode

    elif received_data == b'\x10':  # 调试指令，触发短信报警测试
        try:
            phone_commend_log.info("收到调试指令，触发短信报警测试")

            # 初始化位置变量
            base_lng = 0.0
            base_lat = 0.0

            # 如果已有基准位置，直接使用
            if lock_base_location:
                base_lng, base_lat = lock_base_location
                phone_commend_log.info("使用当前基准位置: 经度={}, 纬度={}".format(base_lng, base_lat))
            else:
                try:
                    # 获取当前定位作为基准位置
                    loc_data = GPS_cellLocator()
                    base_lng, base_lat = loc_data[0], loc_data[1]
                    phone_commend_log.info("使用当前定位作为基准位置: 经度={}, 纬度={}".format(base_lng, base_lat))
                except Exception as e:
                    phone_commend_log.error("获取当前定位失败: {}".format(e))
                    # 使用默认值
                    base_lng, base_lat = 0.0, 0.0

            # 创建模拟位置（在基准位置基础上增加0.01度，大约1000米）
            test_lng = base_lng + 0.05
            test_lat = base_lat
            phone_commend_log.info("创建模拟位置: 经度={}, 纬度={}".format(test_lng, test_lat))

            # 计算模拟距离
            distance = haversine(base_lng, base_lat, test_lng, test_lat)
            phone_commend_log.info("模拟距离: {:.2f}米".format(distance))

            # 上报模拟位置到云平台
            report_status_to_tencent(test_lng, test_lat)

            # 发送测试报警短信
            sms_content = "警告：车辆移动超过5000米!当前位置:"
            location_str = "经度:{0},纬度:{1}".format(test_lng, test_lat)
            sms.sendPduMsg(Call_Phone_Num, sms_content, 'UCS2')
            sms.sendPduMsg(Call_Phone_Num, location_str, 'UCS2')
            phone_commend_log.info("已发送测试报警短信")

        except Exception as e:
            phone_commend_log.error("测试报警失败: {}".format(e))

    # 添加对0x40指令的处理
    elif received_data == b'\x40':  # 接收到定位信息请求指令
        try:
            phone_commend_log.info("收到定位请求指令(0x40)")

            # 获取当前定位信息
            loc_data = GPS_cellLocator()
            phone_commend_log.info("定位成功: 经度={}, 纬度={}".format(loc_data[0], loc_data[1]))

            # 格式化定位信息为字符串（保留6位小数精度）
            location_str = "Longitude:{:.6f},Latitude:{:.6f}\r\n".format(loc_data[0], loc_data[1])

            # 通过串口2发送给外部单片机
            uartWrite(location_str.encode('utf-8'))
            phone_commend_log.info("已发送定位信息到单片机: {}".format(location_str.strip()))

        except Exception as e:
            phone_commend_log.error("定位信息发送失败: {}".format(e))


def GPS_cellLocator():
    try:
        location = cellLocator.getLocation("www.queclocator.com", 80, token, 8, 1)
        if isinstance(location, int):  # 检查是否是错误代码
            location_log.error("获取基站定位失败，错误代码: {}".format(location))
            return [0.0, 0.0, utime.time()]

        cell_lng = location[0]  # 从位置信息中提取经纬度及时间并按顺序放入列表
        cell_lat = location[1]
        location_log.info("基站定位经度:{}，纬度:{}".format(cell_lng, cell_lat))
        report_status_to_tencent(cell_lng, cell_lat)  # 将获取的定位信息上报给云平台
        return [cell_lng, cell_lat, utime.time()]
    except Exception as e:
        location_log.error("定位过程中发生异常: {}".format(e))
        return [0.0, 0.0, utime.time()]


if __name__ == "__main__":
    # 初始化网络
    check_net = checkNet.CheckNetwork("TencentCloud", "1.0.0")
    check_net.wait_network_connected(30)

    uart0_init()
    phone_commend_log.info("系统启动，监控串口中...")

    # 初始化工作模式
    phone_commend_log.info("初始化工作模式: {}".format(work_mode))
    if work_mode == "lock":
        # 如果是上锁模式，启动定时定位
        ret = loc_timer.start(loc_interval, 1, timed_location)
        if ret == 0:
            phone_commend_log.info("启动定时定位成功，间隔: {}毫秒".format(loc_interval))
            # 立即执行首次定位
            try:
                phone_commend_log.info("执行首次定位...")
                loc_data = GPS_cellLocator()
                phone_commend_log.info("首次定位成功: 经度={}, 纬度={}".format(loc_data[0], loc_data[1]))

                # 存储第一次上锁的位置和时间
                lock_base_location = (loc_data[0], loc_data[1])
                lock_base_time = utime.time()
                phone_commend_log.info("存储基准位置: {}, 时间: {}".format(lock_base_location, lock_base_time))

                report_status_to_tencent(loc_data[0], loc_data[1])
            except Exception as e:
                phone_commend_log.error("首次定位失败: {}".format(e))
        else:
            phone_commend_log.error("启动定时定位失败，错误码: {}".format(ret))
    else:
        # 解锁模式不需要定位
        phone_commend_log.info("当前为解锁模式，不启动定时定位")

    # 主循环
    last_status_report = utime.time()
    while True:
        current_time = utime.time()

        # 定期状态上报（每5分钟一次）
        if current_time - last_status_report > 300:  # 300秒=5分钟
            try:
                # 在解锁模式下，这里不会获取定位，只上报状态（位置未知）
                report_status_to_tencent(0, 0)
                last_status_report = current_time
                phone_commend_log.info("定期状态上报完成")
            except Exception as e:
                cloud_log.error("定期状态上报失败: {}".format(e))

        # 检查云连接状态
        if not cloud_connected:
            cloud_log.warning("云连接丢失，尝试重连...")
            connect_tencent_cloud()

        utime.sleep(10)  # 主线程休眠10秒