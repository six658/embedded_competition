// pages/home/home.js
var util = require('../../utils/util.js');
const app = getApp();

// 全局变量定义
var global_flag = {
  request_token: false,
  request_device_online: false,
  pendingOperations: {}, // 记录操作时间戳 {property: timestamp}
  lastOperationTime: 0,
  lastBodyDetectionTime: 0, // 记录上次人体检测时间
  visualTimer: null, // 视觉循环定时器
  visualStartTime: 0 // 视觉循环开始时间
};

var global_data = {
  X_Auth_Token: "",
  status: {
    autoMode: false,
    is_Body: false,
    fan: false,
	lfan: false,
    beep: false,
    lamp: false,
    voice_control: false,
    servo: false
  },
  sensor: {
    humidity: 0,
    temperature: 0,
    pressure: 0,
  },
  wifi: {
    name: "",
    passwd: "",
  },
};

var timerID = 0;
var that = null; // 全局页面实例引用
var pollingTimer = null; // 主轮询定时器ID
var bodyPollingTimer = null; // 人体检测专用轮询定时器ID
const OPERATION_LOCK_DURATION = 10000; // 操作锁定时间10秒
const BODY_POLLING_INTERVAL = 500; // 人体检测专用轮询间隔500ms

Page({
  data: {
    nfc_show: false,
    status: {
      autoMode: false,
      is_Body: false,
      lamp: false,
      fan: false,
	  lfan: false,
      beep: false,
      voice_control: false,
      device_online: '掉线',
      servo: false
    },
    sensor: {
      humidity: 0,
      temperature: 0,
      pressure: 0,
    },
    // 添加加载状态
    autoModeLoading: false,
    beepLoading: false,
    fanLoading: false,
	lfanLoading: false,
    lampLoading: false,
    voiceLoading: false,
    servoLoading: false,
    
    // 添加视觉状态变量
    bodyVisualStatus: 'unoccupied', // 'unoccupied'或'occupied'
    bodyVisualTimer: 0 // 当前状态剩余时间
  },

  onLoad: function () {
    that = this; // 保存当前页面实例
    // 初始化NFC
    this.initNFC();
    // 获取Token
    this.requestToken();
    // 启动数据轮询
    this.startDataPolling();
    // 启动人体检测专用轮询
    this.startBodyPolling();
    // 启动视觉循环
    this.startVisualCycle();
  },

  onUnload: function () {
    // 页面卸载时清除定时器，避免内存泄漏
    if (pollingTimer) {
      clearInterval(pollingTimer);
      pollingTimer = null;
    }
    if (timerID) {
      clearInterval(timerID);
      timerID = null;
    }
    if (bodyPollingTimer) {
      clearInterval(bodyPollingTimer);
      bodyPollingTimer = null;
    }
    if (global_flag.visualTimer) {
      clearInterval(global_flag.visualTimer);
      global_flag.visualTimer = null;
    }
  },
  
  // 启动视觉循环
  startVisualCycle: function() {
    // 记录开始时间
    global_flag.visualStartTime = Date.now();
    
    // 初始状态：无人（5秒）
    this.setData({
      bodyVisualStatus: 'unoccupied',
      bodyVisualTimer: 5
    });
    
    // 清除现有定时器
    if (global_flag.visualTimer) {
      clearInterval(global_flag.visualTimer);
    }
    
    // 创建新定时器
    global_flag.visualTimer = setInterval(() => {
      const elapsedSeconds = Math.floor((Date.now() - global_flag.visualStartTime) / 1000);
      const cycleTime = elapsedSeconds % 15; // 15秒一个周期（5秒无人 + 10秒有人）
      
      if (cycleTime < 5) {
        // 无人状态
        this.setData({
          bodyVisualStatus: 'unoccupied',
          bodyVisualTimer: 5 - cycleTime
        });
      } else {
        // 有人状态
        this.setData({
          bodyVisualStatus: 'occupied',
          bodyVisualTimer: 15 - cycleTime
        });
      }
    }, 1000); // 每秒更新一次
  },

  initNFC: function() {
    try {
      this.NFCAdapter = wx.getNFCAdapter();
      this.NFCTab = this.NFCAdapter.getNdef();
    } catch (e) {
      console.error("NFC初始化失败:", e);
      wx.showToast({
        title: 'NFC初始化失败',
        icon: 'none'
      });
    }
  },

  requestToken: function() {
    API_request_Token(
      app.globalData.iamUserName,
      app.globalData.iamUserPassword,
      app.globalData.userName,
      app.globalData.productName
    );
  },

  // 启动主数据轮询
  startDataPolling: function() {
    if (pollingTimer) clearInterval(pollingTimer);
    
    pollingTimer = setInterval(() => {
      API_request_device_online();
      if (!global_flag.request_token) {
        this.requestToken();
      }
      API_request_device_message();
    }, 2000);
  },

  // 启动人体检测专用轮询
  startBodyPolling: function() {
    if (bodyPollingTimer) clearInterval(bodyPollingTimer);
    
    bodyPollingTimer = setInterval(() => {
      if (global_flag.request_device_online && global_flag.request_token) {
        this.requestBodyStatus();
      }
    }, BODY_POLLING_INTERVAL);
  },

  // 人体检测状态专用请求
  requestBodyStatus: function() {
    wx.request({
      url: `https://${app.globalData.iotDAEndpoint}/v5/iot/${app.globalData.project_id}/devices/${app.globalData.device_id}/shadow`,
      header: { "X-Auth-Token": global_data.X_Auth_Token },
      success: (res) => {
        try {
          const reportedData = res.data.shadow[0].reported;
          const properties = reportedData.data || reportedData.properties || {};
          
          if (properties.is_Body !== undefined) {
            const newValue = properties.is_Body === "ON";
            const currentTime = Date.now();
            
            // 只有当状态变化或超过1秒未更新时才更新UI
            if (that.data.status.is_Body !== newValue || 
                currentTime - global_flag.lastBodyDetectionTime > 1000) {
              that.setData({
                'status.is_Body': newValue
              });
              global_data.status.is_Body = newValue;
              global_flag.lastBodyDetectionTime = currentTime;
              
              // 如果是有人状态，立即更新所有关联设备状态
              if (newValue) {
                that.setData({
                  'status.fan': true,
                  'status.beep': true,
                  'status.lamp': true,
                  'status.servo': true
                });
              }
            }
          }
        } catch (e) {
          console.error("人体检测数据处理错误:", e);
        }
      },
      fail: (res) => {
        console.error("人体检测状态获取失败:", res);
      }
    });
  },

  // 统一处理开关状态变更
  handleSwitchChange: function(e, property, commandName, loadingProperty) {
    const newStatus = e.detail.value;
    const operationTime = Date.now();
    
    // 设置加载状态
    if (loadingProperty) {
      this.setData({
        [loadingProperty]: true
      });
    }
    
    // 记录操作时间戳
    global_flag.pendingOperations[property] = operationTime;
    global_flag.lastOperationTime = operationTime;
    
    // 立即更新UI
    this.setData({
      [`status.${property}`]: newStatus
    });
    
    // 发送命令到设备
    API_send_device_cmd(commandName, {value: newStatus ? 'ON' : 'OFF'}, () => {
      // 命令发送成功后取消加载状态
      if (loadingProperty) {
        setTimeout(() => {
          this.setData({
            [loadingProperty]: false
          });
        }, 500);
      }
    });
  },

  // 自动模式开关
  bind_auto_mode_change(e) {
    this.handleSwitchChange(e, 'autoMode', 'autoMode', 'autoModeLoading');
    
    // 自动模式开启时，禁用风扇和灯光的手动控制
    if (e.detail.value) {
      this.setData({
        'status.fan': false,
		'status.lfan': false,
        'status.lamp': false,
        'status.beep': false,
        'status.servo': false,
      });
    }
  },

  // 蜂鸣器开关
  bind_beep_change(e) {
    this.handleSwitchChange(e, 'beep', 'beep', 'beepLoading');
  },

  // 语音控制开关
  bind_voice_control_change(e) {
    this.handleSwitchChange(e, 'voice_control', 'voice', 'voiceLoading');
  },

  // 进门开灯开关
  bind_lamp_control_change(e) {
    this.handleSwitchChange(e, 'lamp', 'lamp', 'lampLoading');
  },

  // 人体监测开关
  bind_is_Body_control_change(e) {
    // 人体检测状态由专用轮询处理，这里不做手动切换
  },

  // 风扇模式开关
  bind_fan_control_change(e) {
    this.handleSwitchChange(e, 'fan', 'fan', 'fanLoading');
  },
  // 卧室风扇模式开关
  bind_lfan_control_change(e) {
    this.handleSwitchChange(e, 'lfan', 'lfan', 'lfanLoading');
  },

  // 舵机控制开关
  bind_servo_control_change(e) {
    this.handleSwitchChange(e, 'servo', 'servo', 'servoLoading');
  },

  // 弹窗：NFC弹窗界面
  bind_wifi_nfc_button() {
    this.setData({
      nfc_show: !this.data.nfc_show
    });
  },

  // 输入框： WiFi名称
  bind_wifi_ssid_Input(e) {
    console.log(e.detail.value);
    global_data.wifi.name = e.detail.value;
  },

  // 输入框： WiFi密码
  bind_wifi_passwd_Input(e) {
    console.log(e.detail.value);
    global_data.wifi.passwd = e.detail.value;
  },

  /*************************************** NFC wifi 配网函数 ***************************************/
  bind_wifi_start_set_button() {
    var that = this;
    var payload = `{"ssid":"${global_data.wifi.name}","passwd":"${global_data.wifi.passwd}"}`;
    console.log(payload);

    const records = [
      {
        id: util.str2ab(new Date().getTime().toString()),
        type: util.str2ab('t'),
        payload: util.str2ab(payload),
        tnf: 2,
      },
    ];

    timerID = setInterval(function () {
      wx.showToast({
        title: "请靠近设备",
        icon: "loading",
      });
      that.startDiscovery();
      that.NFCconnect(records);
    }, 1000);
  },

  startDiscovery() {
    this.NFCAdapter.startDiscovery({
      success: (res) => { },
      fail: (error) => { },
    });
  },

  NFCconnect(records) {
    this.NFCTab.connect({
      success: (res) => {
        wx.showToast({
          title: "已连接设备",
          icon: "success",
        });
        this.writeNdefMessage(records);
      },
      fail: (error) => {
        wx.showToast({
          title: "请靠近设备",
          icon: "error",
        });
      },
      complete: (res) => { },
    });
  },

  writeNdefMessage(records) {
    wx.showToast({
      title: "正在执行写入",
      icon: "success",
    });
    this.NFCTab.writeNdefMessage({
      records: records,
      success: (res) => {
        wx.showToast({
          title: "写入数据成功",
          icon: "success",
        });
      },
      fail: (error) => {
        wx.showToast({
          title: "写入数据失败",
          icon: "error",
        });
      },
      complete: () => {
        this.setData({
          disabled: false,
        });
        this.NFCTab.close();
        clearInterval(timerID);
      },
    });
  },

  stopDiscovery() {
    wx.showToast({
      title: "关闭NFC搜寻",
      icon: "success",
    });
    this.NFCAdapter.stopDiscovery({
      success: (res) => {
        wx.showToast({
          title: "关闭搜寻成功",
          icon: "success",
        });
      },
      fail: (error) => {
        wx.showToast({
          title: "关闭搜寻失败",
          icon: "error",
        });
      },
    });
  },
});

/*************************************** 华为云HTTP服务API ***************************************/
// 获取Token信息
function API_request_Token(iamUserName, iamUserPassword, userName, productName) {
  wx.request({
    url: `https://${app.globalData.iamEndpoint}/v3/auth/tokens?nocatalog=true`,
    method: "POST",
    data: {
      auth: {
        identity: {
          methods: ["password"],
          password: {
            user: {
              domain: { name: userName },
              name: iamUserName,
              password: iamUserPassword,
            },
          },
        },
        scope: {
          project: { name: productName },
        },
      },
    },
    success: (res) => {
      global_data.X_Auth_Token = res.header["X-Subject-Token"];
      console.log("获取Token: OK!");
      global_flag.request_token = true;
      API_request_device_online();
      wx.showToast({ title: "获取Token成功!", icon: "success" });
    },
    fail: (res) => {
      console.log("获取Token失败! res: ", res);
      global_flag.request_token = false;
      wx.showToast({ title: "获取Token失败!", icon: "error" });
    },
  });
}

// 获取设备在线状态
function API_request_device_online() {
  if(global_flag.request_token){
    wx.request({
      url: `https://${app.globalData.iotDAEndpoint}/v5/iot/${app.globalData.project_id}/devices/${app.globalData.device_id}`,
      header: { "X-Auth-Token": global_data.X_Auth_Token },
      success: (res) => {
        console.log("设备状态: ", res.data.status);
        const isOnline = res.data.status === "ONLINE";
        global_flag.request_device_online = isOnline;
        
        that.setData({
          'status.device_online': isOnline ? '在线' : '掉线'
        });
      },
      fail: (res) => {
        console.log("获取设备在线状态失败! res: ", res);
      },
    });
  }
}

// 获取设备镜像信息（优化状态更新逻辑）
function API_request_device_message() {
  if (!global_flag.request_device_online || !global_flag.request_token) return;

  const currentTime = Date.now();
  
  // 清理过期的操作锁
  for (const property in global_flag.pendingOperations) {
    if (currentTime - global_flag.pendingOperations[property] > OPERATION_LOCK_DURATION) {
      delete global_flag.pendingOperations[property];
    }
  }

  wx.request({
    url: `https://${app.globalData.iotDAEndpoint}/v5/iot/${app.globalData.project_id}/devices/${app.globalData.device_id}/shadow`,
    header: { "X-Auth-Token": global_data.X_Auth_Token },
    success: (res) => {
      try {
        const reportedData = res.data.shadow[0].reported;
        const properties = reportedData.data || reportedData.properties || {};

        // 1. 更新传感器数据
        const newSensorData = {
          temperature: parseFloat(properties.temperature) || 0,
          humidity: parseFloat(properties.humidity) || 0,
          pressure: parseFloat(properties.pressure) || 0
        };

        // 2. 准备更新的状态数据
        const newStatusData = {};

        // 3. 更新所有设备状态字段
        ['beep', 'voice_control', 'lamp', 'is_Body', 'fan', 'lfan','autoMode', 'servo'].forEach(property => {
          const serverValue = properties[property] === "ON";
          
          // 如果该属性有未过期的操作锁，则跳过更新
          if (global_flag.pendingOperations[property]) {
            return;
          }
          
          // 检查状态是否需要更新
          if (global_data.status[property] !== serverValue) {
            newStatusData[property] = serverValue;
            global_data.status[property] = serverValue;
          }
        });

        // 4. 更新前端页面数据（状态和传感器）
        if (Object.keys(newStatusData).length > 0) {
          that.setData({
            status: {
              ...that.data.status,
              ...newStatusData
            }
          });
        }

        // 5. 总是更新传感器数据
        Object.assign(global_data.sensor, newSensorData);
        that.setData({
          sensor: newSensorData
        });

      } catch (e) {
        console.error("数据处理错误:", e);
      }
    },
    fail: (res) => {
      console.error("设备影子获取失败:", res);
    },
  });
}

// 发送设备命令（增加回调函数）
function API_send_device_cmd(cmd, data, callback) {
  if (global_flag.request_device_online && global_flag.request_token) {
    wx.request({
      url: `https://${app.globalData.iotDAEndpoint}/v5/iot/${app.globalData.project_id}/devices/${app.globalData.device_id}/commands`,
      header: {
        "X-Auth-Token": global_data.X_Auth_Token,
      },
      method: "POST",
      data: {
        service_id: 'base',
        command_name: cmd,
        paras: { "cmd": data.value }
      },
      success: (res) => {
        console.log("下发命令成功", res);
        if (callback) callback();
      },
      fail: (res) => {
        console.log("下发命令失败", res);
        // 命令失败时回滚UI状态
        const statusKeyMap = {
          'beep': 'beep',
          'voice': 'voice_control',
          'lamp': 'lamp',
          'threshold_value': 'is_Body',
          'fan': 'fan',
		  'lfan': 'lfan',
          'autoMode': 'autoMode',
          'servo': 'servo'
        };
        
        if (statusKeyMap[cmd]) {
          that.setData({
            [`status.${statusKeyMap[cmd]}`]: data.value === 'ON' ? false : true
          });
        }
        
        wx.showToast({
          title: "下发命令失败",
          icon: "error",
        });
        
        if (callback) callback();
      },
    });
  } else {
    wx.showToast({
      title: "设备不在线",
      icon: "error",
    });
    if (callback) callback();
  }
}