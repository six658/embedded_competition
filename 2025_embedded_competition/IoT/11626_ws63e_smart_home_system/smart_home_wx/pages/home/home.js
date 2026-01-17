// 加载库
var util = require('../../utils/util.js')
const app = getApp();

// 标志位
var global_flag = {
  request_token: false,   // 是否获取成功Token信息的标志位
  request_device_online: false, // 查看设备是否在线的标志位
}
var input_humi_up = 50;
var input_humi_down = 10;

// 全局的变量值
var global_data = {
  X_Auth_Token: "",       // 鉴权token信息
  status:{
    lamp: false,
    Beep: false,
    fan: false,
    light_value: 0    // 光照传感器的数值
  },
  led: {
    // LED灯的状态
    status: false,
    text: "已关闭",
    control: {
      // LED灯的控制信息
      led_light: 0, // LED灯的光照强度
    },
  },
  sensor:{
    humi: 0,    
    temp: 0,
    CO2:0,
    light_value: 0    // 光照传感器的数值
  },
  threshold:{
    humi_up: 50,
    humi_down: 10,
    temp_up:35,
    temp_down:10,
  },
  // WiFi的数据
  wifi: {
    name: "", // 名字
    passwd: "", // 密码
  },
  timer: {
    // 定时开启定时器
    open_timer: {   
      status: false,  
      value: ''
    },
    // 定时关闭定时器
    close_timer : { 
      status: false,  
      value: ''
    },
    // 倒计时
    count_timer : {
      mode: '',   // 倒计时的模式 开或关
      status: false,  // 是否开启定时器
      value: ''
    }
  },
};
var timerID = 0;    // NFC配网使用的定时器

Page({
  data: {
   
    nfc_show: false, // NFC配网的弹窗界面控制
    setTimer_show: false, // 设置定时器的弹窗界面控制
    setCountTimer_show: false, // 设置倒计时的弹窗界面控制
    Beep_control_status:false,
    fan_control_status:false,
    led_control_status: false, // LED灯当前的状态值
    led_control_text: "已关闭", // 开关，LED控制开关状态
    led_control_light_value: 0, // 滑块，LED灯的亮度控制

    light_sensor_value: 0, // 光照传感器的数据
    count_timer_button_status: false,   // 倒计时控件中的按钮状态
    items: [
      // 倒计时 单选器
      { value: "ON", name: "开", checked: "true" },
      { value: "OFF", name: "关" },
    ],

    status:{
      auto: true,
      fan: false,
      lamp: false,
      device_online: '掉线',    // 在线或者掉线
    },
    sensor:{
      humi: 50,    
      temp: 20,
      light_value: 0,
    },
    threshold:{
      humi_up: 50,
      humi_down: 20,
      temp_up:35,
      temp_down:10,
    }
  },
  // 翻转变量函数
  toggle(type) {
    this.setData({
      [type]: !this.data[type],
    });
  },
// 倒计时 单选器的携带值
  radioChange(e) {
    console.log("radio发生change事件，携带value值为：", e.detail.value);
    
    global_data.timer.count_timer.mode = e.detail.value   // 倒计时单选器的模式

    const items = this.data.items;
    for (let i = 0, len = items.length; i < len; ++i) {
      items[i].checked = items[i].value === e.detail.value;
    }
    this.setData({
      items,
    });
  },

  // 弹窗：NFC弹窗界面
  bind_wifi_nfc_button() {
    console.log("按下“NFC配网组件”按钮");
    this.toggle("nfc_show");
  },
  // 弹窗：NFC弹窗界面
  bind_wifi_nfc_button() {
    console.log("按下“NFC配网组件”按钮");
    this.toggle("nfc_show");
  },
    // 弹窗：设置定时器弹窗界面
    bind_set_timer_top(e) {
      console.log("按下“设置定时器”按钮");
      this.toggle("setTimer_show");
    },
    // 弹窗：设置倒计时的弹窗界面
    bind_set_count_timer_top(e) {
      console.log("按下“设置倒计时”按钮");
      this.toggle("setCountTimer_show");
    },
      // 弹窗: 调整颜色控制弹窗界面
  bind_set_color_top() {
    console.log("按下“颜色控制”按钮, 跳转界面");
    // this.toggle('setColor_show');
    wx.navigateTo({
      url: "../switch_color/switch_color",
      success: function(res) {
        console.log("成功跳转界面121");
        // 通过eventChannel向被打开页面传送数据
        res.eventChannel.emit('acceptDataFromOpenedPage', { 
          request_device_online: global_flag.request_device_online,
          request_token: global_flag.request_token,
          X_Auth_Token: global_data.X_Auth_Token
        })
      },
      fail: (res) => {
        console.log("没进入页面 ");
        console.log(res);
      },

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
  // 输入框： 定时器 - 开启时间
  bind_set_open_time_Input(e) {
    console.log("开启时间是多少？？？？: ",e.detail.value);
    global_data.timer.open_timer.value = e.detail.value + ':00'
  },
  // 输入框： 定时器 - 关闭时间
  bind_set_close_time_Input(e) {
    console.log(e.detail.value);
    global_data.timer.close_timer.value = e.detail.value + ':00'
  },
  // 输入框： 倒计时 - 时间
  bind_set_count_time_Input(e) {
    console.log(e.detail.value);
    global_data.timer.count_timer.value = e.detail.value
  },
  // 输入框： 上限输入
  bind_slider_set_humi_up(e){
    console.log("bind_slider_set_humi_up = ", e);
    input_humi_up = e.detail.value
  },
  // 输入框： 下限输入
  bind_slider_set_humi_down(e){
    console.log("bind_slider_set_humi_down = ", e);
    input_humi_down = e.detail.value
  },
  // 将上下限数据保存在本地
  bind_write_device_flash(e){
    console.log("bind_write_device_flash = ", e);
    API_send_device_cmd("humidity", {up: input_humi_up, down: input_humi_down})
  },
  // 开关： 手动控制风扇
  bind_fan_control_change(e) {
    console.log("bind_fan_control_change = ", e);
    API_send_device_cmd("fan", {value: e.detail.value ? 'ON' : 'OFF'})
  },
  // 开关： 设置自动模式
  bind_auto_control_change(e) {
    console.log("bind_auto_control_change = ", e);
    API_send_device_cmd("Beep", {value: e.detail.value ? 'ON' : 'OFF'})
    this.setData({
      Beep_control_text: e.detail.value ? "已开启" : "已关闭",
      Beep_control_status: e.detail.value,
    });
  },
  // 开关： 手动控制LED灯
// 开关：手动控制LED灯（修正版）
bind_led_control_change(e) {
  console.log("按下“手动控制LED灯”按钮: ", e.detail.value);
  API_send_device_cmd('LED', {value: e.detail.value ? 'ON' : 'OFF'})
  this.setData({
    led_control_text: e.detail.value ? "已开启" : "已关闭",
    led_control_status: e.detail.value,
  });
},
  // 开关： 定时器 - 是否打开 开启时间
  bind_set_open_timer_change(e) {
    console.log("按下“定时器 - 是否打开 开启时间”按钮: ", e.detail.value);
    global_data.timer.open_timer.status = e.detail.value
  },
  // 开关： 定时器 - 是否打开 关闭时间
  bind_set_close_timer_change(e) {
    console.log("按下“定时器 - 是否打开 关闭时间”按钮: ", e.detail.value);
    global_data.timer.close_timer.status = e.detail.value
  },
  // 开关： 倒计时 - 是否打开
  bind_set_count_timer_change(e) {
    console.log("按下“倒计时 - 是否打开”按钮: ", e.detail.value);
    global_data.timer.count_timer.status = e.detail.value
  },
    // 滑块： 调整LED灯的亮度值
    bind_led_control_light_change(e) {
      console.log("滑动触发的值：", e.detail.value);
      this.setData({ led_control_light_value: e.detail.value });
      API_send_device_cmd('led_light', {value: e.detail.value});
    },
  /**
   * 界面加载函数
   */
  onLoad: function () {
    var that = this;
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
            Beep: global_data.status.Beep,
            fan: global_data.status.fan,
            lamp: global_data.status.lamp,
            device_online: '在线',    
          },
          sensor:{
            humi: global_data.sensor.humi,    
            temp: global_data.sensor.temp,
            CO2:global_data.sensor.CO2,
            light_value: global_data.sensor.light_value   //光照传感器数值
          },
          threshold:{
            humi_up: global_data.threshold.humi_up,
            humi_down: global_data.threshold.humi_down,
          }
        })
      }
      else{
        that.setData({
          status:{
            device_online: '不在线'
          }
        }) 
      }
      
      API_request_device_message();
    }, 300);
    // 定时器 1s 获取手机的本地时间
    setInterval(() => {
      var currentTime = util.formatTime(new Date())
      console.log("现在的时间11：", currentTime)
      
      that.setData({
        light_sensor_value: global_data.sensor.light_value
      })
      
      // 定时开
      if(global_data.timer.open_timer.status)
      {
        if(currentTime == global_data.timer.open_timer.value)
        {
          console.log("定时开启 时间到了")
          API_send_device_cmd('LED', {value: 'ON'})
          that.setData({
            led_control_text: "已开启",
            led_control_status: true,
          });
        }
      }

      // 定时关
      if(global_data.timer.close_timer.status)
      {
        if(currentTime == global_data.timer.close_timer.value)
        {
          console.log("定时关闭 时间到了")
          API_send_device_cmd('RGB',{value: 'OFF'})
          that.setData({
            led_control_text: "已关闭",
            led_control_status: false,
          });
        }
      }

      // 倒计时
      if(global_data.timer.count_timer.status)
      {
        var currentSec = util.formatSec(new Date())

        if(currentSec == global_data.timer.count_timer.value)
        {
          console.log("倒计时 时间到了")
          
          API_send_device_cmd('LED', {value: global_data.timer.count_timer.mode})
          that.setData({
            led_control_text: global_data.timer.count_timer.mode == 'ON' ? '已打开': '已关闭',
            led_control_status: global_data.timer.count_timer.mode == 'ON' ? true: false,
            count_timer_button_status: false,   // 关闭按钮
          });
        }
      }
    }, 300);
      setInterval(() => {
      this.setData({
        sensor: {
          temp: global_data.sensor.temp, // 获取传感器温度
          humi: global_data.sensor.humi, // 获取传感器湿度
          CO2:global_data.sensor.CO2,
        },
      });
      this.checkThresholds();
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


  // 定时检查传感器数据是否超标
  checkThresholds() {
    const { status, sensor, threshold } = this.data;
    // 检查“自动模式”是否打开
    if (!status.auto) {
      console.log("自动模式未开启，不进行警报检测");
      return; // 自动模式未打开，直接退出
    }
  
    // 获取当前时间戳
    const now = Date.now();
  
    // 检查温度
    if (sensor.temp > threshold.temp_up) {
      this.showWarningWithRateLimit("温度过高", now);
    } else if (sensor.temp < threshold.temp_down) {
      this.showWarningWithRateLimit("温度过低", now);
    }
  
    // 检查湿度
    if (sensor.humi > threshold.humi_up) {
      this.showWarningWithRateLimit("湿度过高", now);
    } else if (sensor.humi < threshold.humi_down) {
      this.showWarningWithRateLimit("湿度过低", now);
    }
  },
  
  // 初始化时间戳
  lastWarningTime: 0,
  
  // 限制弹窗频率的显示警告函数
  showWarningWithRateLimit(message, now) {
    const timeSinceLastWarning = now - this.lastWarningTime;
    if (timeSinceLastWarning < 5000) {
      console.log("10秒内已有警告，不重复弹窗");
      return; // 距离上次弹窗少于10秒，直接退出
    }
  
    this.lastWarningTime = now; // 更新最后弹窗时间
  
    // 显示警告弹窗
    wx.showModal({
      title: "警告",
      content: message,
      showCancel: false,
      confirmText: "我知道了",
      success: (res) => {
        if (res.confirm) {
          console.log("用户已确认警告");
        }
      },
    });
  },
  
});



/*************************************** 华为云HTTP服务API ***************************************/
获取Token信息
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
获取设备的镜像信息
function API_request_device_message() {
  var that = this
  if (global_flag.request_device_online && global_flag.request_token) {
    wx.request({
      url: `https://${app.globalData.iotDAEndpoint}/v5/iot/${app.globalData.project_id}/devices/${app.globalData.device_id}/shadow`,
      header: {
        "X-Auth-Token": global_data.X_Auth_Token,
      },
      success: (res) => {
        console.log(res.data.shadow[0].reported.properties);
        global_data.sensor.light_value = res.data.shadow[0].reported.properties.light;
        global_data.sensor.temp = res.data.shadow[0].reported.properties.temperature;
        global_data.sensor.CO2 = res.data.shadow[0].reported.properties.CO2;
        global_data.sensor.humi = res.data.shadow[0].reported.properties.humidity;
        global_data.threshold.humi_down = res.data.shadow[0].reported.properties.humi_down;
        global_data.threshold.humi_up = res.data.shadow[0].reported.properties.humi_up;
        global_data.status.fan = (res.data.shadow[0].reported.properties.fan == "ON") ? true : false;
        global_data.status.Beep = (res.data.shadow[0].reported.properties.Beep == "ON") ? true : false;
      
 

      },
      fail: (res) => {
        console.log("查询设备影子，API获取失败! res: ");
        console.log(res);
      },
    });
  }
}

function API_send_device_cmd(cmd, data) {
  if (global_flag.request_device_online && global_flag.request_token) {
    wx.request({
      url: `https://${app.globalData.iotDAEndpoint}/v5/iot/${app.globalData.project_id}/devices/${app.globalData.device_id}/commands`,
      header: {
        "X-Auth-Token": global_data.X_Auth_Token,
      },
      method: "POST",
      data: {
        service_id: 'contorl',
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




