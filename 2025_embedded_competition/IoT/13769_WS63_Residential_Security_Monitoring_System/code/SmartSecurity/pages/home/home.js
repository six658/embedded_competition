// 加载库
var util = require('../../utils/util.js')
const app = getApp();

// 标志位
var global_flag = {
  request_token: false,   // 是否获取成功Token信息的标志位
  request_device_online: false, // 查看设备是否在线的标志位
}
// 全局的变量值
var global_data = {
  X_Auth_Token: "",       // 鉴权token信息
  status:{
    auto: false,
    buzzer: false,
    body: false,
  },
  // WiFi的数据
  wifi: {
    name: "", // 名字
    passwd: "", // 密码
  },
};
var timerID = 0;    // NFC配网使用的定时器

Page({
  data: {
    nfc_show: false, // NFC配网的弹窗界面控制
    temperature: '--.-',  // 初始显示为--.-
    humidity: '--.-',     // 初始显示为--.-
    status:{
      auto: false,
      buzzer: false,
      body: false,
      device_online: '掉线',    // 在线或者掉线
	// 新增灯光控制状态
      light: false,
      brightness: 100,
      temperature: 4500
    },  
    home_address: '',  // 新增：家庭地址
    home_time: '',
    fire_alert_shown: false,  // 新增：火灾弹窗标志
    showLocationModal: false,
    modal_address: '',
    modal_time: '',
	last_fire_status: 'OFF', // 新增
	leak_status: '正常',  // 水滴
	smoke_status: '正常',  // 烟雾
	fire_status: '正常', // 新增火灾
  },
  

  // 底部按钮：显示弹窗
	onShowLocationModal() {
	  const now = new Date();
	  const pad = n => n < 10 ? '0' + n : n;
	  const defaultTime = `${now.getFullYear()}-${pad(now.getMonth()+1)}-${pad(now.getDate())} ${pad(now.getHours())}:${pad(now.getMinutes())}`;
	  this.setData({
		showLocationModal: true,
		modal_address: this.data.home_address || '',
		modal_time: defaultTime // 每次都用当前时间
	  });
	},
  // 弹窗：隐藏
  onHideLocationModal() {
    this.setData({ showLocationModal: false });
  },
  // 弹窗：地址输入
  onModalAddressInput(e) {
    this.setData({ modal_address: e.detail.value });
  },
  // 弹窗：时间选择
	onModalTimeChange(e) {
	  this.setData({
		modal_time: e.detail.value
	  });
	},
  // 弹窗：保存并上传
  onSaveLocationModal() {
    if (!this.data.modal_address) {
      wx.showToast({ title: '请输入地址', icon: 'none' });
      return;
    }
    if (!this.data.modal_time) {
      wx.showToast({ title: '请选择时间', icon: 'none' });
      return;
    }
    // 本地保存
    wx.setStorageSync('home_address', this.data.modal_address);
    wx.setStorageSync('home_time', this.data.modal_time);
    this.setData({
      home_address: this.data.modal_address,
      home_time: this.data.modal_time,
      showLocationModal: false
    });
    // 上传到云端
    wx.request({
      url: `https://${app.globalData.iotDAEndpoint}/v5/iot/${app.globalData.project_id}/devices/${app.globalData.device_id}/properties`,
      method: "PUT",
      header: {
        "X-Auth-Token": global_data.X_Auth_Token,
        "Content-Type": "application/json"
      },
      data: {
        services: [{
          service_id: "userLocation",
          properties: {
            address: this.data.modal_address,
            time: this.data.modal_time
          }
        }]
      },
      success: (res) => {
        wx.showToast({ title: '云端保存成功', icon: 'success' });
      },
      fail: (res) => {
        wx.showToast({ title: '云端保存失败', icon: 'error' });
      }
    });
  },
  // 获取温度样式类
  getTempClass: function(temp) {
    if (temp === null) return '';
    return temp > 30 ? 'high-temp' : temp < 10 ? 'low-temp' : '';
  },
  // 翻转变量函数
  toggle(type) {
    this.setData({
      [type]: !this.data[type],
    });
  },
  // 弹窗：NFC弹窗界面
  bind_wifi_nfc_button() {
    console.log("按下“NFC配网组件”按钮");
    this.toggle("nfc_show");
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

  // 开关： 手动控制
  bind_buzzer_control_change(e) {
    console.log("bind_buzzer_control_change = ", e);
    API_send_device_cmd("buzzer", {value: e.detail.value ? 'ON' : 'OFF'})
  },
  // 开关： 设置自动模式
  bind_auto_control_change(e) {
    console.log("bind_auto_control_change = ", e);
    API_send_device_cmd("autoMode", {value: e.detail.value ? 'ON' : 'OFF'})
  },
  // 灯光开关控制
    bind_light_switch_change(e) {
      const lightStatus = e.detail.value;
      this.setData({
        'status.light': lightStatus
      });
      console.log("风扇状态变更为:", lightStatus ? "开启" : "关闭");
      API_send_device_cmd("light", { value: lightStatus ? 'ON' : 'OFF' });
    },
    
    // // 灯光亮度控制
    // bind_light_brightness_change(e) {
    //   const brightness = e.detail.value;
    //   this.setData({
    //     'status.brightness': brightness
    //   });
    //   console.log("灯光亮度变更为:", brightness);
    //   API_send_device_cmd("brightness", { value: brightness });
    // },
    
    // // 灯光色温控制
    // bind_light_temperature_change(e) {
    //   const temperature = e.detail.value;
    //   this.setData({
    //     'status.temperature': temperature
    //   });
    //   console.log("灯光色温变更为:", temperature);
    //   API_send_device_cmd("light_temperature", { value: temperature });
    // },
  /**
   * 界面加载函数
   */
  onLoad: function () {
    var that = this;
	// 读取地址和时间
    const savedAddress = wx.getStorageSync('home_address') || '';
    const savedTime = wx.getStorageSync('home_time') || '';
    this.setData({
      home_address: savedAddress,
      home_time: savedTime
    });
    // 初始化NFC
    that.NFCAdapter = wx.getNFCAdapter();
    // 获取NDEF对象
    that.NFCTab = that.NFCAdapter.getNdef();
    // 获取API的Token鉴权信息
    API_request_Token(app.globalData.iamUserName,app.globalData.iamUserPassword,app.globalData.userName, app.globalData.productName);

    // 定时器 1s 获取设备的镜像数据
    setInterval(() => {
      // 界面提示
      API_request_device_online();    // 获取设备是否在线
      if(global_flag.request_token != true)
        API_request_Token(app.globalData.iamUserName,app.globalData.iamUserPassword,app.globalData.userName, app.globalData.productName);

      if(global_flag.request_device_online){
        that.setData({
          status:{
            auto: global_data.status.auto,
            buzzer: global_data.status.buzzer,
            body: global_data.status.body,
			light: global_data.status.light,
            brightness: global_data.status.brightness,
            temperature: global_data.status.temperature,
            device_online: '在线',    
          },
        })
      }
      else{
        that.setData({
          status:{
            device_online: '掉线'
          }
        }) 
      }
      
      API_request_device_message();
	  API_request_environment_data(); // 新增的环境数据请求
	  API_request_environment_data_with_fire(this);

    }, 300);
  },

  /*************************************** NFC wifi 配网函数 ***************************************/
  // 写入数据
  bind_wifi_start_set_button() {
    console.log("按下“开始配置”按钮");

    var that = this;
    var payload = `{"ssid":"${global_data.wifi.name}","passwd":"${global_data.wifi.passwd}"}`;
    console.log(payload);

    //准备写入的数据
    const records = [
      {
        id: util.str2ab(new Date().getTime().toString()),
        type: util.str2ab('t'), // 无论填入的是大写还是小写，转换完成之后都是小写的字符(十六进制)
        payload: util.str2ab(payload),
        tnf: 2,
      },
    ];

    // 开启定时器
    timerID = setInterval(function () {
      wx.showToast({
        title: "请靠近设备",
        icon: "loading",
      });
      // 搜寻设备
      that.startDiscovery();
      // 连接设备
      that.NFCconnect(records);
    }, 1000);
  },

  // 启动NFC搜寻
  startDiscovery() {
    this.NFCAdapter.startDiscovery({
      success: (res) => { },
      fail: (error) => { },
    });
  },

  // 连接设备
  NFCconnect(records) {
    this.NFCTab.connect({
      success: (res) => {
        wx.showToast({
          title: "已连接设备",
          icon: "success",
        });
        // 执行写入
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

  // 执行写入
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
        // 断开连接
        this.NFCTab.close();
        // 关闭定时器
        clearInterval(timerID);
      },
    });
  },

  // 关闭NFC搜寻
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
              domain: {
                name: userName,
              },
              name: iamUserName,
              password: iamUserPassword,
            },
          },
        },
        scope: {
          project: {
            name: productName,
          },
        },
      },
    },
    success: (res) => {
      // 保存当前的Token
      global_data.X_Auth_Token = res.header["X-Subject-Token"];
      console.log("获取Token: OK!");
      global_flag.request_token = true;
      API_request_device_online()
      // 弹窗提示
      wx.showToast({
        title: "获取Token成功!",
        icon: "success",
      });
    },
    fail: (res) => {
      console.log("获取Token信息，API获取失败! res: ");
      console.log(res);
      global_flag.request_token = false;

      // 弹窗提示
      wx.showToast({
        title: "获取Token失败!",
        icon: "error",
      });
    },
  });
}
// 获取设备状态
function API_request_device_online() {
  if(global_flag.request_token){
    wx.request({
      url: `https://${app.globalData.iotDAEndpoint}/v5/iot/${app.globalData.project_id}/devices/${app.globalData.device_id}`,
      header: {
        "X-Auth-Token": global_data.X_Auth_Token,
      },
      success: (res) => {
        console.log("获取设备是否在线，API获取成功! res: ", res);
        if (res.data.status == "ONLINE") {
          console.log("设备在线状态");
          global_flag.request_device_online = true;
        } else {
          console.log("设备不在线");
          global_flag.request_device_online = false;
        }
      },
      fail: (res) => {
        console.log("获取设备是否在线，API获取失败! res: ");
        console.log(res);
      },
    });
  }
}

function API_request_environment_data() {
  var that = getCurrentPages()[getCurrentPages().length - 1];
  if (global_flag.request_device_online && global_flag.request_token) {
    wx.request({
      url: `https://${app.globalData.iotDAEndpoint}/v5/iot/${app.globalData.project_id}/devices/${app.globalData.device_id}/shadow`,
      header: {
        "X-Auth-Token": global_data.X_Auth_Token,
      },
      success: (res) => {
        console.log("环境数据原始响应:", JSON.stringify(res.data, null, 2));
        
        if (res.data && res.data.shadow && Array.isArray(res.data.shadow)) {
          res.data.shadow.forEach(item => {
            if (item.service_id === "environment" && item.reported && item.reported.properties) {
              const props = item.reported.properties;
              
              // 设置3秒延迟后再更新显示
              setTimeout(() => {
                // 更新全局温湿度数据
                global_data.temperature = props.temperature !== undefined ? 
                  parseFloat(props.temperature) : null;
                global_data.humidity = props.humidity !== undefined ? 
                  parseFloat(props.humidity) : null;
                  // 新增：处理烟雾状态
                  let smoke_status = '正常';
                  if (props.smoke_alarm !== undefined) {
                    smoke_status = (props.smoke_alarm === "ON") ? '异常' : '正常';
                  } else if (props.smoke_adc !== undefined) {
                    smoke_status = (parseInt(props.smoke_adc) > 1000) ? '异常' : '正常'; // 1000为阈值
                  }
                // 更新页面显示
                that.setData({
                  temperature: global_data.temperature !== null ? 
                    global_data.temperature.toFixed(1) : '--.-',
                  humidity: global_data.humidity !== null ? 
                    global_data.humidity.toFixed(1) : '--.-',
					smoke_status: smoke_status
                });
              }, 3000); // 3秒延迟
            }
          });
        }
      },
      fail: (res) => {
        console.log("查询环境数据失败", res);
      }
    });
  }
}


/* function API_request_environment_data_with_fire(that) {
  if (global_flag.request_device_online && global_flag.request_token) {
    wx.request({
      url: `https://${app.globalData.iotDAEndpoint}/v5/iot/${app.globalData.project_id}/devices/${app.globalData.device_id}/shadow`,
      header: {
        "X-Auth-Token": global_data.X_Auth_Token,
      },
      success: (res) => {
        if (res.data && res.data.shadow && Array.isArray(res.data.shadow)) {
          res.data.shadow.forEach(item => {
            if (item.service_id === "environment" && item.reported && item.reported.properties) {
              const props = item.reported.properties;
              // 火灾弹窗与联动
              if (props.fireStatus === "ON" && that.data.last_fire_status === "OFF") {
                // 只在从OFF变为ON时弹窗
                let address = wx.getStorageSync('home_address') || '';
                let time = wx.getStorageSync('home_time') || '';
                that.setData({
                  fire_alert_shown: true,
                  last_fire_status: "ON"
                });
                wx.showModal({
                  title: '火灾报警',
                  content: `检测到火灾！\n家庭地址：${address}\n上报时间：${time}`,
                  showCancel: false,
                  success: () => {
                    that.setData({ fire_alert_shown: false });
                  }
                });
              } else if (props.fireStatus === "OFF" && that.data.last_fire_status === "ON") {
                // 火灾解除，允许下次再弹
                that.setData({ last_fire_status: "OFF" });
              }
            }
          });
        }
      }
    });
  }
} */
function API_request_environment_data_with_fire(that) {
  if (global_flag.request_device_online && global_flag.request_token) {
    wx.request({
      url: `https://${app.globalData.iotDAEndpoint}/v5/iot/${app.globalData.project_id}/devices/${app.globalData.device_id}/shadow`,
      header: {
        "X-Auth-Token": global_data.X_Auth_Token,
      },
      success: (res) => {
        if (res.data && res.data.shadow && Array.isArray(res.data.shadow)) {
          res.data.shadow.forEach(item => {
            if (item.service_id === "environment" && item.reported && item.reported.properties) {
              const props = item.reported.properties;
              // 1. 火灾状态显示
              let fire_status = '正常';
              if (props.fireStatus !== undefined) {
                fire_status = (props.fireStatus === "ON") ? '异常' : '正常';
              } else if (props.flame_adc !== undefined) {
                fire_status = (parseInt(props.flame_adc) > 2000) ? '异常' : '正常'; // 2000为阈值
              }
              that.setData({
                fire_status: fire_status
              });

              // 2. 火灾弹窗与联动
              if (props.fireStatus === "ON" && that.data.last_fire_status === "OFF") {
                let address = wx.getStorageSync('home_address') || '';
                let time = wx.getStorageSync('home_time') || '';
                that.setData({
                  fire_alert_shown: true,
                  last_fire_status: "ON"
                });
                wx.showModal({
                  title: '火灾报警',
                  content: `检测到火灾！\n家庭地址：${address}\n上报时间：${time}`,
                  showCancel: false,
                  success: () => {
                    that.setData({ fire_alert_shown: false });
                    // 这里可以加上报位置/报警的逻辑
                  }
                });
              } else if (props.fireStatus === "OFF" && that.data.last_fire_status === "ON") {
                that.setData({ last_fire_status: "OFF" });
              }
            }
          });
        }
      }
    });
  }
}




// 获取设备的镜像信息
function API_request_device_message() {
  var that = getCurrentPages()[getCurrentPages().length - 1];
  if (global_flag.request_device_online && global_flag.request_token) {
    wx.request({
      url: `https://${app.globalData.iotDAEndpoint}/v5/iot/${app.globalData.project_id}/devices/${app.globalData.device_id}/shadow`,
      header: {
        "X-Auth-Token": global_data.X_Auth_Token,
      },
      success: (res) => {
        console.log("设备状态原始响应:", JSON.stringify(res.data, null, 2));
        
        if (res.data && res.data.shadow && Array.isArray(res.data.shadow)) {
          res.data.shadow.forEach(item => {
			if (item.service_id === "control" && item.reported && item.reported.properties) {
			  const props = item.reported.properties;

			  // 1. 处理漏水状态
			  let leak_status = '正常';
			  if (props.is_Steam !== undefined) {
				leak_status = (props.is_Steam === "ON") ? '漏水' : '正常';
			  } else if (props.steam_adc !== undefined) {
				leak_status = (parseInt(props.steam_adc) > 500) ? '漏水' : '正常'; // 500为阈值
			  }

			  // 2. 更新全局状态数据
			  global_data.status = {
				body: props.is_Body === "ON",
				buzzer: props.buzzer === "ON",
				auto: props.autoMode === "ON",
				light: global_data.status.light,  // 保留原有灯光状态
				brightness: global_data.status.brightness,
				temperature: global_data.status.temperature,
				device_online: '在线'
			  };

			  // 3. 更新页面数据
			  that.setData({
				status: {
				  ...that.data.status,
				  body: global_data.status.body,
				  buzzer: global_data.status.buzzer,
				  auto: global_data.status.auto,
				  device_online: '在线'
				},
				leak_status: leak_status // 新增：漏水状态
			  });
			    console.log('props.is_Body:', props.is_Body);
			    console.log('global_data.status.body:', global_data.status.body);
			}
          });
        }
      },
      fail: (res) => {
        console.log("查询设备状态失败", res);
      }
    });
  }
}
// 下发设备命令
function API_send_device_cmd(cmd, data) {
  if (global_flag.request_device_online && global_flag.request_token) {
    wx.request({
      url: `https://${app.globalData.iotDAEndpoint}/v5/iot/${app.globalData.project_id}/devices/${app.globalData.device_id}/commands`,
      header: {
        "X-Auth-Token": global_data.X_Auth_Token,
      },
      method: "POST",
      data: {
        service_id: 'control',
        command_name: cmd,
        paras: data,
      },
      success: (res) => {
        console.log("下发命令成功", res);

        // 弹窗提示
        wx.showToast({
          title: "下发命令成功",
          icon: "error",
        });
      },
      fail: (res) => {
        console.log("下发命令失败", res);

        // 弹窗提示
        wx.showToast({
          title: "下发命令失败",
          icon: "error",
        });
      },
    });
  } else {
    // 弹窗提示
    wx.showToast({
      title: "设备不在线",
      icon: "error",
    });
  }
}
