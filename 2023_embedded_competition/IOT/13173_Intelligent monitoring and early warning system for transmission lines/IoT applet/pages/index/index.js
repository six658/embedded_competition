Page({
  data: {
    Voltage_zy_wifi:0,
    Current_zy_wifi:0,
    Wind_velocity_zy_wifi:0,
    Temp_zy_wifi:0,
    Humi_zy_wifi:0,
    Alarm_zy_wifi:0,
    Temp_01_zy_wifi:0,
    Temp_02_zy_wifi:0,
    Line_status_zy_wifi:0,
    Power_zy_wifi:0,
  
    Voltage_zy_nb_iot:0,
    Current_zy_nb_iot:0,
    Out_Voltage_zy_nb_iot:0,
    Temp_zy_nb_iot:0,
    Humi_zy_nb_iot:0,
    Alarm_zy_nb_iot:0,
    Temp_01_zy_nb_iot:0,
    Temp_02_zy_nb_iot:0,
    Line_status_zy_nb_iot:0,
    Power_zy_nb_iot:0,
  },
  //获取zy-wifi的影子信息
  getshadow_zy_wifi:function(){
      var that = this;
      var token = wx.getStorageSync('token');//读取缓存中的token
      wx.request({
        url: "",
        data:'',
        method: 'GET', // OPTIONS, GET, HEAD, POST, PUT, DELETE, TRACE, CONNECT
        header: {'content-type':'application/json','X-Auth-Token':token}, // 设置请求的 header 
        success: function(res){
        // success
        console.log("获取成功",res);//打印完整消息
        var shadow_zy01=JSON.stringify(res.data.shadow[0].reported.properties);
        console.log('zy_wifi设备影子数据为：'+ shadow_zy01);
        that.setData({
        Current_zy_wifi:JSON.stringify(res.data.shadow[0].reported.properties.Current),
        Alarm_zy_wifi:JSON.stringify(res.data.shadow[0].reported.properties.Alarm),
        Temp_01_zy_wifi:JSON.stringify(res.data.shadow[0].reported.properties.Temp_01),
        Temp_02_zy_wifi:JSON.stringify(res.data.shadow[0].reported.properties.Temp_02),
        Line_status_zy_wifi:JSON.stringify(res.data.shadow[0].reported.properties.Line_status),
        Voltage_zy_wifi:JSON.stringify(res.data.shadow[0].reported.properties.Voltage),
        Wind_velocity_zy_wifi:JSON.stringify(res.data.shadow[0].reported.properties.Wind_velocity),
        Power_zy_wifi:JSON.stringify(res.data.shadow[0].reported.properties.Power),
        Temp_zy_wifi:JSON.stringify(res.data.shadow[0].reported.properties.Temp),
        Humi_zy_wifi:JSON.stringify(res.data.shadow[0].reported.properties.Humi),
        })
        },
         fail:function(){
           console.log("获取失败");
         // fail
        },
         complete: function() {
        // complete
        } 
  });
  },
  //获取zy-nb-iot的影子信息
  getshadow_zy_nb_iot:function(){
    var that = this;
    var token = wx.getStorageSync('token');//读取缓存中的token
    wx.request({
      url: "",
      data:'',
      method: 'GET', // OPTIONS, GET, HEAD, POST, PUT, DELETE, TRACE, CONNECT
      header: {'content-type':'application/json','X-Auth-Token':token}, // 设置请求的 header 
      success: function(res){
      // success
      //console.log("获取成功",res);//打印完整消息
      var shadow_zy02=JSON.stringify(res.data.shadow[0].reported.properties);
      console.log('zy_nb_iot设备影子数据为：'+ shadow_zy02);
      that.setData({
        Current_zy_nb_iot:JSON.stringify(res.data.shadow[0].reported.properties.Current),
        Alarm_zy_nb_iot:JSON.stringify(res.data.shadow[0].reported.properties.Alarm),
        Temp_01_zy_nb_iot:JSON.stringify(res.data.shadow[0].reported.properties.Temp_01),
        Temp_02_zy_nb_iot:JSON.stringify(res.data.shadow[0].reported.properties.Temp_02),
        Line_status_zy_nb_iot:JSON.stringify(res.data.shadow[0].reported.properties.Line_status),
        Voltage_zy_nb_iot:JSON.stringify(res.data.shadow[0].reported.properties.Voltage),
        Out_Voltage_zy_nb_iot:JSON.stringify(res.data.shadow[0].reported.properties.Out_Voltage),
        Power_zy_nb_iot:JSON.stringify(res.data.shadow[0].reported.properties.Power),
        Temp_zy_nb_iot:JSON.stringify(res.data.shadow[0].reported.properties.Temp),
        Humi_zy_nb_iot:JSON.stringify(res.data.shadow[0].reported.properties.Humi),
        })
      },
       fail:function(){
         console.log("获取失败");
       // fail
      },
       complete: function() {
      // complete
      } 
});
},
//按下按键调用的函数
  login_token:function(){
        console.log("登录并获取token中...");
        this.get_token()
        this.setData({result:"输电线路检测系统连接成功："});
        this.getshadow_zy_wifi();//获取设备影子
        this.getshadow_zy_nb_iot();//获取设备影子
  },
  //打开线路
  sendCommand1:function(){
    var that = this;
    var token = wx.getStorageSync('token');//读取缓存中的token
    wx.request({
      url: "",
      data:'',
      method: 'POST', // OPTIONS, GET, HEAD, POST, PUT, DELETE, TRACE, CONNECT
      header: {'content-type':'application/json','X-Auth-Token':token,}, // 设置请求的 header 
      success: function(res){
      // success
      console.log("获取成功",res);//打印完整消息
      },
       fail:function(){
       // fail
      },
       complete: function() {
      // complete
      } 
  });
  },
//关闭线路
sendCommand2:function(){
  var that = this;
  var token = wx.getStorageSync('token');//读取缓存中的token
  wx.request({
    url: "",
    data:'',
    method: 'POST', // OPTIONS, GET, HEAD, POST, PUT, DELETE, TRACE, CONNECT
    header: {'content-type':'application/json','X-Auth-Token':token,}, // 设置请求的 header 
    success: function(res){
    // success
    console.log("获取成功",res);//打印完整消息
     },
    fail:function(){
    // fail
     },
    complete: function() {
    // complete
     } 
    });
    },
  get_token:function()
  {
    var that = this;
    wx.request({
      url: "https://iam.cn-north-4.myhuaweicloud.com/v3/auth/tokens",
      data:'',
      method: 'POST', // OPTIONS, GET, HEAD, POST, PUT, DELETE, TRACE, CONNECT
      header: {'content-type':'application/json'}, // 设置请求的 header 
      success: function(res){
      var token = '';
      console.log("获取成功",res);//打印完整消息
      token=JSON.stringify(res.header['X-Subject-Token']);//从res中提取token
      token=token.replaceAll("\"","");
      console.log("获取token =\n"+token);
      wx.setStorageSync('token', token);//把token写入缓存中可随时调用
      },
       fail:function(){
         console.log("获取失败");
      },
       complete: function() {
      } 
});
  },
  onLoad() {
    var that = this
    that.get_token()
    this.timer = setInterval(this.login_token, 2000);
  },
    // 在onUnload函数中清除定时器
    onUnload: function() {
      clearInterval(this.timer);
    }
})
