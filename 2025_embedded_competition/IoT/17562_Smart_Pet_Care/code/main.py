import sensor, image, time, lcd, utime
from maix import KPU
import gc
from fpioa_manager import fm
from machine import UART

# ========== 硬件初始化 ==========
# 摄像头初始化
lcd.init()
sensor.reset()
sensor.set_pixformat(sensor.RGB565)
sensor.set_framesize(sensor.QVGA)
sensor.skip_frames(time=1000)
clock = time.clock()

# UART初始化
fm.register(8, fm.fpioa.UART1_TX, force=True)
fm.register(6, fm.fpioa.UART1_RX, force=True)
uart = UART(UART.UART1, 115200, 8, 1, 0, timeout=8000, read_buf_len=4096)
time.sleep_ms(1000)

# ========== 华为云IoT配置 ==========
SERVER = "21a82c2ab1.st1.iotda-device.cn-north-4.myhuaweicloud.com"
DEVICE_ID = "6862033b32771f177b4744c1_k210"
PASSWORD = "2949706f0ed4d88d1cd5fab82b924676f0c31b9b55e929c54b436b52f5c4387c"

# ========== 物体检测设置 ==========
od_img = image.Image(size=(320,256))
obj_name = ("aeroplane","bicycle", "bird","boat","bottle","bus","car","cat","chair","cow",
            "diningtable", "dog","horse", "motorbike","person","pottedplant",
            "sheep","sofa", "train", "tvmonitor")
anchor = (1.3221, 1.73145, 3.19275, 4.00944, 5.05587, 8.09892, 9.47112, 4.84053, 11.2364, 10.0071)

# KPU初始化
kpu = KPU()
kpu.load_kmodel("/sd/KPU/voc20_object_detect/voc20_detect.kmodel")
kpu.init_yolo2(anchor, anchor_num=5, img_w=320, img_h=240, net_w=320, net_h=256,
              layer_w=10, layer_h=8, threshold=0.5, nms_value=0.2, classes=20)

# ========== 状态变量 ==========
cat_detected = False
last_detection_time = None
no_cat_start_time = None
last_upload_time = 0
upload_interval = 5  # 上传间隔(秒)

def safe_decode(buffer):
    """安全解码（过滤非ASCII字符但保留换行符）"""
    return bytes(b for b in buffer if 32 <= b <= 126 or b in b'\r\n').decode()

def robust_uart_read(timeout_ms=3000):
    """可靠串口读取（处理乱码和超时）"""
    buffer = bytearray()
    start = time.ticks_ms()
    while time.ticks_diff(time.ticks_ms(), start) < timeout_ms:
        if uart.any():
            chunk = uart.read(min(256, uart.any()))
            if chunk:
                buffer.extend(chunk)
        time.sleep_ms(50)
    return buffer

def send_at_expect(command, expect, timeout=15000):
    """增强版AT指令处理（兼容华为云特殊响应）"""
    print("[SEND]", command[:200] + "..." if len(command) > 200 else command)
    uart.write(command + "\r\n")

    buffer = bytearray()
    start = time.ticks_ms()

    while time.ticks_diff(time.ticks_ms(), start) < timeout:
        chunk = robust_uart_read(500)
        if chunk:
            buffer.extend(chunk)
            content = safe_decode(buffer)

            if any(success in content for success in [
                "+MQTTCONN:0,4,1",
                "+MQTTCONNECTED",
                "OK",
                "SEND OK"
            ]):
                print("[RECV] SUCCESS")
                return True

            if 'ERROR' in content or 'FAIL' in content:
                print("[RECV] ERROR")
                return False

    print("[DEBUG] Timeout. Last data:", content[-200:] if content else "No data")
    return False

def init_esp8266():
    """ESP8266初始化（含网络诊断）"""
    print("\n======== ESP8266 INIT ========")
    uart.write("AT+RST\r\n")
    time.sleep_ms(3000)

    # 等待网络就绪
    buffer = bytearray()
    for _ in range(30):
        chunk = robust_uart_read(500)
        buffer.extend(chunk)
        content = safe_decode(buffer)
        if "WIFI GOT IP" in content:
            print("[NETWORK] Ready")
            break
        elif "ready" in content:
            print("[MODULE] Boot completed")
    else:
        print("[ERROR] Reset timeout")
        return False

    # 初始化序列
    init_sequence = [
        ('ATE0', 'OK', 3000),
        (
            'AT+MQTTUSERCFG=0,1,"{0}_0_0_2025070709","{0}","{1}",0,1,""'.format(
                DEVICE_ID, PASSWORD
            ),
            'OK',
            20000
        ),
        ('AT+MQTTCONNCFG=0,120,0,"","",0,0', 'OK', 10000),
        (
            'AT+MQTTCONN=0,"{0}",1883,1'.format(SERVER),
            '+MQTTCONN',
            45000
        ),
        (
            'AT+MQTTSUB=0,"$oc/devices/{0}/sys/properties/report",1'.format(DEVICE_ID),
            'OK',
            15000
        )
    ]

    for cmd, expect, timeout in init_sequence:
        print("\n[CMD]", cmd[:60] + "..." if len(cmd) > 60 else cmd)
        if not send_at_expect(cmd, expect, timeout):
            print("[FAIL] Command failed")
            return False
        time.sleep_ms(1000)

    print("======== INIT SUCCESS ========")
    return True

def sensor_data_upload(service_id, properties):
    """
    上传传感器数据到华为云平台
    :param service_id: 服务ID（如"Image"）
    :param properties: 属性字典（如{"control":"true"}）
    :return: bool 是否成功
    """
    try:
        # 构建属性字符串
        prop_items = []
        for k, v in properties.items():
            if isinstance(v, str):
                prop_items.append('\\"{0}\\":\\"{1}\\"'.format(k, v))
            else:
                prop_items.append('\\"{0}\\":{1}'.format(k, v))
        props_str = ",".join(prop_items)

        # 构建完整AT指令
        at_cmd = 'AT+MQTTPUB=0,"$oc/devices/{0}/sys/properties/report","{{\\"services\\":[{{\\"service_id\\":\\"{1}\\"\\,\\"properties\\":{{{2}}}}}]}}",0,0'.format(
            DEVICE_ID,
            service_id,
            props_str
        )

        # 发送数据（带重试机制）
        for attempt in range(3):
            if send_at_expect(at_cmd, "SEND OK", 10000):
                print("[UPLOAD] {0} data success".format(service_id))
                return True
            print("[RETRY] Attempt {0}".format(attempt+1))
            if not init_esp8266():
                return False
        return False
    except Exception as e:
        print("[UPLOAD ERROR]", str(e))
        return False

def format_time(timestamp):
    """将时间戳格式化为可读时间"""
    time_tuple = utime.localtime(timestamp)
    return "{:02d}:{:02d}:{:02d}".format(time_tuple[3], time_tuple[4], time_tuple[5])

# 初始化网络连接
if not init_esp8266():
    print("!!! NETWORK INIT FAILED !!!")
    while True:
        pass  # 卡住程序

# ========== 主循环 ==========
while True:
    clock.tick()
    img = sensor.snapshot()
    od_img.draw_image(img, 0, 0)
    od_img.pix_to_ai()
    kpu.run_with_output(od_img)
    dect = kpu.regionlayer_yolo2()

    current_utc_time = utime.time()
    current_cat_detected = any(obj[4] == 7 for obj in dect)  # 7是猫的类别索引

    # 状态逻辑
    if current_cat_detected:
        if not cat_detected:
            # 猫刚出现
            print("\nCat detected! Uploading status...")
            sensor_data_upload("Image", {"control": "true"})
            last_detection_time = current_utc_time
            no_cat_start_time = None
        else:
            # 猫持续存在
            last_detection_time = current_utc_time
        cat_detected = True

        # 绘制检测框和标签
        for obj in dect:
            if obj[4] == 7:
                img.draw_rectangle(obj[0], obj[1], obj[2], obj[3], color=(0, 255, 0), thickness=2)
                img.draw_string(obj[0], obj[1], "Cat", color=(0, 255, 0), scale=1.5)
    else:
        if cat_detected and last_detection_time and (current_utc_time - last_detection_time >= 10):
            # 猫离开超过10秒
            print("\nCat left for 10s! Uploading status...")
            sensor_data_upload("Image", {"control": "false"})
            cat_detected = False
            no_cat_start_time = None
        elif not no_cat_start_time and not cat_detected:
            no_cat_start_time = current_utc_time

    # 显示状态信息
    status = "Cat present" if cat_detected else "No cat"
    img.draw_string(5, 5, "Status: {}".format(status), color=(255, 255, 255), scale=1.0)

    if last_detection_time:
        duration = current_utc_time - last_detection_time if cat_detected else 0
        img.draw_string(5, 20, "Present for: {:.1f}s".format(duration), color=(255, 255, 255), scale=1.0)

    # 显示当前UTC时间
    img.draw_string(5, 35, "Time: {}".format(format_time(current_utc_time)), color=(255, 255, 255), scale=1.0)

    # 显示帧率
    fps = clock.fps()
    img.draw_string(0, img.height()-20, "{:2.1f}fps".format(fps), color=(0, 60, 128), scale=1.0)

    lcd.display(img)
    gc.collect()

# 清理
kpu.deinit()
