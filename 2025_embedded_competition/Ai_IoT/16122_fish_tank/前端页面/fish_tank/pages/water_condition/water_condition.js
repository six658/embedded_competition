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
  water_tran:{
    control:{
       water_tran_cond:false
    }
  },
  wave_gen:{
    control:{
       wave_gen_cond:false
    }
  },
  sensor:{   
    temp: 0,
    zd:0,
    ph_value:0,
  },
  status:{
    motor:false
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
  },
}
var timerID = 0;    // NFC配网使用的定时器


Page({
  data: {
    nfc_show: false, // NFC配网的弹窗界面控制
    status:{
    motor: false,
    },
    sensor:{
      temp: 0,
      zd:0,
      ph_value:0,
    },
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

  // 弹窗：设置定时器弹窗界面
  bind_set_timer_top(e) {
    console.log("按下“设置定时器”按钮");
    this.toggle("setTimer_show");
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
  /*// 输入框： 上限输入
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
  },*/
  /*// 开关： 手动控制
  bind_fan_control_change(e) {
    console.log("bind_fan_control_change = ", e);
    API_send_device_cmd("fan", {value: e.detail.value ? 'ON' : 'OFF'})
  },
  // 开关： 设置自动模式
  bind_auto_control_change(e) {
    console.log("bind_auto_control_change = ", e);
    API_send_device_cmd("autoMode", {value: e.detail.value ? 'ON' : 'OFF'})
  },*/

  // 弹窗: 转换水体控制界面
  bind_check_water_condition() {
    console.log("按下“水体情况”按钮, 跳转界面");
    // this.toggle('setColor_show');
    wx.navigateTo({
      url: "../water_condition/water_condition",
      success: function(res) {
        // 通过eventChannel向被打开页面传送数据
        res.eventChannel.emit('acceptDataFromOpenedPage', { 
          request_device_online: global_flag.request_device_online,
          request_token: global_flag.request_token,
          X_Auth_Token: global_data.X_Auth_Token
        })
      }
    });
  },
// 弹窗: 转换水体控制界面
bind_check_fish_condition() {
  console.log("按下“鱼类情况”按钮, 跳转界面");
  // this.toggle('setColor_show');
  wx.navigateTo({
    url: "../fish_condition/fish_condition",
    success: function(res) {
      // 通过eventChannel向被打开页面传送数据
      res.eventChannel.emit('acceptDataFromOpenedPage', { 
        request_device_online: global_flag.request_device_online,
        request_token: global_flag.request_token,
        X_Auth_Token: global_data.X_Auth_Token
      })
    }
  });
},
// 弹窗: 转换鱼类情况控制界面

// 弹窗: 转换光照强度界面
bind_check_light_condition() {
  console.log("按下“光照信息”按钮, 跳转界面");
  // this.toggle('setColor_show');
  wx.navigateTo({
    url: "../light_condition/light_condition",
    success: function(res) {
      // 通过eventChannel向被打开页面传送数据
      res.eventChannel.emit('acceptDataFromOpenedPage', { 
        request_device_online: global_flag.request_device_online,
        request_token: global_flag.request_token,
        X_Auth_Token: global_data.X_Auth_Token
      })
    }
  });
},
//非定时开关
bind_set_motor(e){
  console.log("按下“启动造浪机”按钮: ", e.detail.value);
    API_send_device_cmd('Control', {'motorControl': e.detail.value ? 'ON' : 'OFF'})
},

// 开关： 定时器 - 是否打开 开启时间
bind_set_open_timer_change(e) {
  console.log("按下“定时器 - 是否打开 开启时间”按钮: ", e.detail.value);
  global_data.timer.open_timer.status = e.detail.value
},

// 输入框： 定时器 - 开启时间
  bind_set_open_time_Input(e) {
    console.log(e.detail.value);
    global_data.timer.open_timer.value = e.detail.value + ':00'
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
            motor: global_data.status.motor,
            device_online: '在线',    
          },
          sensor:{
            ph_value: global_data.sensor.ph_value,    
            zd: global_data.sensor.zd,
            temp: global_data.sensor.temp,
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
    }, 300);
    

    // 定时器 1s 获取手机的本地时间
    setInterval(() => {
      var currentTime = util.formatTime(new Date())
      console.log(currentTime)
      
      // 定时开
      if(global_data.timer.open_timer.status)
      {
        if(currentTime == global_data.timer.open_timer.value)
        {
          console.log("定时开启 时间到了")
          API_send_device_cmd('Control',{'motorControl':'ON'})
        }
      }
      
    }, 1000);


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
// 获取设备的镜像信息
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
        global_data.sensor.temp = res.data.shadow[0].reported.properties.temperature.toFixed(2);
        global_data.sensor.ph_value = res.data.shadow[0].reported.properties.PH.toFixed(2);
        global_data.sensor.zd = res.data.shadow[0].reported.properties.NTU.toFixed(2);
        global_data.status.motor = res.data.shadow[0].reported.properties.motor;
      },
      fail: (res) => {
        console.log("查询设备影子，API获取失败! res: ");
        console.log(res);
      },
    });
  }
}
// 下发设备命令
function API_send_device_cmd(cmd,data) {
  if (global_flag.request_device_online && global_flag.request_token) {
    wx.request({
      url: `https://${app.globalData.iotDAEndpoint}/v5/iot/${app.globalData.project_id}/devices/${app.globalData.device_id}/commands`,
      header: {
        "X-Auth-Token": global_data.X_Auth_Token,
      },
      method: "POST",
      data: {
        service_id: 'attribute',
        command_name: cmd,
        paras: data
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