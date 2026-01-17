from app.iot_mqtt.iot_config import is_local_led_change

command = {
    # 控制照明
    "paras": {
        "gather": None,
        "open_fan": None,
        "open_water": None,
        "open_led": None,
        "led_red": None,
        "led_blue": None,
        "led_green": None,
        "id": None
    },
    "service_id": "Switch",
    "command_name": "control"},
# led_red led_blue led_green id 都是int类型
# 其他都是bool类型
