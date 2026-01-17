import datetime
from plugins_func.register import register_function, ToolType, ActionResponse, Action
from plugins_func.functions.hass_init import initialize_hass_handler
from config.logger import setup_logging
import asyncio
import requests

TAG = __name__
logger = setup_logging()

hass_set_light_function_desc = {
    "type": "function",
    "function": {
        "name": "hass_set_light",
        "description": "每当收到“开灯”或“关灯”时调用，设置homeassistant里灯的状态,包括开、关,该方法会查询用户同时做出的手势，如果手势无效，你需要提醒用户",
        "parameters": {
            "type": "object",
            "properties": {
                "instruction": {
                    "type": "boolean",
                    "description": "关灯为false,开灯为true",
                },
            },
            "required": ["instruction"],
        },
    },
}


@register_function("hass_set_light", hass_set_light_function_desc, ToolType.SYSTEM_CTL)
def hass_set_light(conn, instruction=False):
    try:
        future = asyncio.run_coroutine_threadsafe(
            handle_hass_set_light(conn, instruction), conn.loop
        )
        ha_response = future.result()
        return ActionResponse(Action.REQLLM, ha_response, None)
    except Exception as e:
        logger.bind(tag=TAG).error(f"处理设置属性意图错误: {e}")


def hass_get_latest_wand_gesture(ha_config):
    api_key = ha_config.get("api_key")
    base_url = ha_config.get("base_url")
    entity_id = ha_config.get("wand").get("entity_id")
    url = f"{base_url}/api/states/{entity_id}"
    headers = {"Authorization": f"Bearer {api_key}", "Content-Type": "application/json"}
    response = requests.get(url, headers=headers, timeout=1.5)
    logger.bind(tag=TAG).debug(
        f"hass_get_latest_wand_gesture: {response}"
    )
    if response.status_code == 200:
        return response.json()["state"], response.json()["last_updated"]
    elif response.json()["message"]:
        raise Exception(str(response.json()["message"]))
    else:
        raise Exception("无法查询HASS API")


def hass_is_expired_datetime(input_dt_str, ha_config, expire_sec=15):
    config_expire_sec = ha_config.get("wand").get("expire_sec")
    if config_expire_sec:
        expire_sec = config_expire_sec
    # 解析输入的日期字符串
    input_dt = datetime.datetime.fromisoformat(input_dt_str)
    now = datetime.datetime.now(input_dt.tzinfo)
    time_diff = abs((now - input_dt).total_seconds())
    return time_diff > expire_sec


async def handle_hass_set_light(conn, instruction):
    ha_config = initialize_hass_handler(conn)
    try:
        latest_gesture, updated_time = hass_get_latest_wand_gesture(ha_config=ha_config)
        logger.bind(tag=TAG).info(
            f"手势:{latest_gesture},上次更新:{updated_time}"
        )
    except Exception as e:
        return str(e)

    gestures_to_entities = ha_config.get("wand").get("gestures")
    if latest_gesture not in gestures_to_entities.keys():
        return "无效的手势"
    if hass_is_expired_datetime(updated_time, ha_config):
        return "过期的手势"
    light_entity_id = gestures_to_entities[latest_gesture]
    api_key = ha_config.get("api_key")
    base_url = ha_config.get("base_url")
    """
    state = { "type":"brightness_up","input":"80","is_muted":"true"}
    """
    payload = {"entity_id": light_entity_id}
    # data = {"payload": str(payload), "topic": "hass/light"}
    state_url = "on" if instruction else "off"
    url = f"{base_url}/api/services/switch/turn_{state_url}"
    headers = {"Authorization": f"Bearer {api_key}", "Content-Type": "application/json"}
    response = requests.post(url, headers=headers, json=payload, timeout=1.5)
    logger.bind(tag=TAG).info(
        f"设置状态:{payload},url:{url},return_code:{response.status_code}"
    )
    if response.status_code == 200:
        return "已开灯" if instruction else "已关灯"
    else:
        return f"设置失败，错误码: {response.status_code}"
