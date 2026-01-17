Page({
  data: {
    result: '等待获取token',
    temp: '--',
    humi: '--',
    led_state: '--',
    step_count: '--',
    weight_kg: '--',
    water_level_cm: '--',
    wendu: '--',
    light_value: '--',       // 环境亮度
    ir_value: '--',          // 红外感应原始值
    ir_status: '--',         // 红外状态（有人/安全）
    update_time: '--:--:--',
    timer: null
  },

  onLoad() {
    // 初始化守护模式状态，默认关闭
    const guardianModeRaw = wx.getStorageSync('guardianMode');
    if (guardianModeRaw !== true && guardianModeRaw !== false) {
      wx.setStorageSync('guardianMode', false);
      console.log("守护模式默认设置为关闭");
    }
    this.gettoken();
    this.startAutoUpdate();
  },

  onUnload() {
    clearInterval(this.data.timer);
  },

  startAutoUpdate() {
    const that = this;
    this.setData({
      timer: setInterval(() => {
        that.getshadow();
      }, 10000)
    });
  },

  touchBtn_gettoken() {
    console.log("获取token按钮按下");
    this.setData({ result: '获取token按钮按下' });
    this.gettoken();
  },

  touchBtn_goOther() {
    wx.navigateTo({
      url: '/pages/other',
      fail(err) {
        console.error("跳转失败：", err);
      }
    });
  },

  touchBtn_getshadow() {
    console.log("获取设备影子按钮按下");
    this.setData({ result: '获取设备影子按钮按下' });
    this.getshadow();
  },

  touchBtn_setCommand() {
    wx.navigateTo({
      url: '/pages/CommandPage'
    });
  },

  gettoken() {
    console.log("开始获取token");
    const that = this;
    wx.request({
      url: 'https://iam.cn-north-4.myhuaweicloud.com/v3/auth/tokens',
      data: {
        "auth": {
          "identity": {
            "methods": ["password"],
            "password": {
              "user": {
                "name": "DYJZ",
                "password": "DYJZ666",
                "domain": {
                  "name": "GT-2401_83981397"
                }
              }
            }
          },
          "scope": {
            "project": {
              "name": "cn-north-4"
            }
          }
        }
      },
      method: 'POST',
      header: { 'content-type': 'application/json' },
      success(res) {
        const token = res.header['X-Subject-Token'];
        console.log("获取token成功：" + token);
        wx.setStorageSync('token', token);
        that.setData({ result: 'Token 获取成功' });
      },
      fail() {
        console.log("获取token失败");
        that.setData({ result: '获取token失败' });
      }
    });
  },

  getshadow() {
    console.log("开始获取影子");
    const that = this;
    const authToken = wx.getStorageSync('token');
    if (!authToken) {
      console.log("token 不存在，请先获取");
      that.setData({ result: '请先获取 token' });
      return;
    }

    wx.request({
      url: 'https://ba2ba719dd.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/8b5804922f9742f990084aeae2da166f/devices/68172fd384adf27cda554cfa_147852369/shadow',
      method: 'GET',
      header: {
        'content-type': 'application/json',
        'X-Auth-Token': authToken
      },
      success(res) {
        const shadowList = res.data.shadow || [];
        let temperature = '--';
        let humidity = '--';
        let LED = '--';
        let step_count = '--';
        let weight_kg = '--';
        let water_level_cm = '--';
        let wendu = '--';
        let light_value = '--';
        let ir_value = '--';
        let ir_status = '--';

        shadowList.forEach(item => {
          const serviceId = item.service_id;
          const props = item.reported?.properties || {};

          if (serviceId === 'Sensor') {
            temperature = props.temperature !== undefined ? props.temperature : '--';
            light_value = props.light_value !== undefined ? props.light_value : '--';
            ir_value = props.ir_value !== undefined ? props.ir_value : '--';
          }
          if (serviceId === 'Switch') {
            humidity = props.humidity !== undefined ? props.humidity : '--';
            LED = props.LED_state !== undefined ? (props.LED_state ? '开' : '关') : '--';
          }
          if (serviceId === 'StepService') {
            step_count = props.step_count !== undefined ? props.step_count : '--';
          }
          if (serviceId === 'WeightService') {
            weight_kg = props.weight_kg !== undefined ? props.weight_kg : '--';
          }
          if (serviceId === 'WaterLevelService') {
            water_level_cm = props.water_level_cm !== undefined ? props.water_level_cm : '--';
          }
          if (serviceId === 'WenduService') {
            wendu = props.wendu !== undefined ? props.wendu : '--';
          }
          if (serviceId === 'ir') {
            ir_value = props.ir_value !== undefined ? props.ir_value : '--';
          }
          if (serviceId === 'light') {
            light_value = props.light_value !== undefined ? props.light_value : '--';
          }
        });

        // 红外状态判断
        if (ir_value === '--') {
          ir_status = '--';
        } else {
          ir_status = (parseInt(ir_value) > 2000) ? '有人闯入' : '家中安全';
        }

        const now = new Date();
        const pad = n => n < 10 ? '0' + n : n;
        const timeStr = `${pad(now.getHours())}点${pad(now.getMinutes())}分${pad(now.getSeconds())}秒`;

        that.setData({
          temp: temperature,
          humi: humidity,
          led_state: LED,
          step_count,
          weight_kg,
          water_level_cm,
          wendu,
          light_value,
          ir_value,
          ir_status,
          update_time: timeStr,
          result: `实时数据更新时间：${timeStr}`
        });

        // 守护模式判断
        const guardianMode = wx.getStorageSync('guardianMode') === true;
        const deviceId = "68172fd384adf27cda554cfa_147852369";

        if (guardianMode) {
          // 触发蜂鸣器
          if (ir_value !== '--' && parseInt(ir_value) > 100) {
            wx.request({
              url: `https://ba2ba719dd.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/8b5804922f9742f990084aeae2da166f/devices/${deviceId}/commands`,
              method: 'POST',
              data: JSON.stringify({
                service_id: 'Sensor',
                command_name: 'buzzer',
                paras: { buzzer: 'buzzeron' }
              }),
              header: {
                'content-type': 'application/json',
                'X-Auth-Token': authToken
              },
              success() {
                console.log("守护模式：蜂鸣器已触发");
              }
            });
          }

          // 光强太低自动开灯
          if (light_value !== '--' && parseInt(light_value) > 400) {
            wx.request({
              url: `https://ba2ba719dd.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/8b5804922f9742f990084aeae2da166f/devices/${deviceId}/commands`,
              method: 'POST',
              data: JSON.stringify({
                service_id: 'Sensor',
                command_name: 'led',
                paras: { led: 'ledon' }
              }),
              header: {
                'content-type': 'application/json',
                'X-Auth-Token': authToken
              },
              success() {
                console.log("守护模式：灯光已打开");
              }
            });
          }
        }

        // 保存历史记录，限制20条
        let history = wx.getStorageSync('history') || [];
        history.unshift({
          type: 'shadow',
          time: now.toLocaleString(),
          temp: temperature,
          humi: humidity,
          led_state: LED,
          step_count,
          weight_kg,
          water_level_cm,
          wendu,
          light_value,
          ir_status
        });
        if (history.length > 20) history.pop();
        wx.setStorageSync('history', history);
      },
      fail() {
        console.log("获取影子失败，请检查 token");
        that.setData({ result: '获取影子失败，请先获取 token' });
      }
    });
  }
});
