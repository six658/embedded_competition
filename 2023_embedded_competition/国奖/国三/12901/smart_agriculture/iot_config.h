#ifndef IOT_CONFIG_H
#define IOT_CONFIG_H

// /<CONFIG THE LOG
/* if you need the iot log for the development , please enable it, else please comment it */
#define CONFIG_LINKLOG_ENABLE 1

// /<CONFIG THE WIFI
/* Please modify the ssid and pwd for the own */
#define CONFIG_AP_SSID  "Mate40" // WIFI SSID
#define CONFIG_AP_PWD "12345678z" // WIFI PWD

// /<Configure the iot platform
/* Please modify the device id and pwd for your own */
// 设备ID名称，请参考华为物联网云文档获取该设备的ID。例如:60790e01ba4b2702c053ff03_helloMQTT
#define CONFIG_DEVICE_ID  "64ad515aae80ef457fc0cf22_20230711"//"5efff688ded33202ca4d6127_HiSpark"
#define CONFIG_DEVICE_PWD "942711393"//"hispark2021" // 设备密码，请参考华为物联网云文档设置该设备密码。例如：hispark2021

static void AppDemoIot(void);
#endif