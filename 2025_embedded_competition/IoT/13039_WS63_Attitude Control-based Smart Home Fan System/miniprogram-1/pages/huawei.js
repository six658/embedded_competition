// pages/huawei.js
var statue=0;
Page({
    //页面的初始数据
     data: {
      result: '等待连接指令下发',
      speed: '0',
      roll: '0',
      yaw: '0',
      pitch: '0',
      fanImage: '/pages/image/fan_off.png'
    },
     //*************华为云服务******************//
     //获取token
     gettoken:function(){
       console.log("开始获取。。。");//打印完整消息
       var that=this;  //这个很重要，在下面的回调函数中由于异步问题不能有效修改变量，需要用that获取
       wx.request({
           url: 'https://iam.cn-north-4.myhuaweicloud.com/v3/auth/tokens',
           data:'{"auth": { "identity": {"methods": ["password"],"password": {"user": {"name": "dupengzhan","password": "dpz173371","domain": {"name": "hid_t9e263ck-kcy9kw"}}}},"scope": {"project": {"name": "cn-north-4"}}}}',
           method: 'POST', // OPTIONS, GET, HEAD, POST, PUT, DELETE, TRACE, CONNECT
           header: {'content-type': 'application/json' }, // 请求的 header 
           success: function(res){// success
               // success
               console.log("获取token成功");//打印完整消息
               console.log(res);//打印完整消息
               var token='';
               token=JSON.stringify(res.header['X-Subject-Token']);//解析消息头的token
               token=token.replaceAll("\"", "");
               console.log("获取token=\n"+token);//打印token
               wx.setStorageSync('token',token);//把token写到缓存中,以便可以随时随地调用
           },
           fail:function(){
               // fail
               console.log("获取token失败");//打印完整消息
               that.setData({result:'获取token失败'});//界面显示信息
           },
           complete: function() {
               // complete
               console.log("获取token完成");//终端打印完整消息
               //that.setData({result:'设备连接成功'});//界面显示信息
           } 
       });
   },
   //获取设备状态
   getconnect:function(){
    var that=this;  //这个很重要，在下面的回调函数中由于异步问题不能有效修改变量，需要用that获取
    var token=wx.getStorageSync('token');//读缓存中保存的token
      wx.request({
        url: 'https://ae6b0548f9.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/34784741455c40919d962306ab1013d5/devices/6852ab2732771f177b435d67_2659220572',
        header: {
          "X-Auth-Token":token,
        },  
        success: (res) => {
          console.log("获取设备是否在线，API获取成功! res: ", res);
          if (res.data.status == "ONLINE") {
            console.log("设备在线状态");
            //global_flag.request_device_online = true;
            that.setData({
              result:'设备在线',
              fanImage: '/pages/image/fan_on.png'
            });//界面显示信息
            statue=1;
          } else {
            console.log("设备不在线");
            //global_flag.request_device_online = false;
            that.setData({
              result:'设备不在线',
              fanImage: '/pages/image/fan_off.png'
            });//界面显示信息
            statue=0;
          }
        },
        fail: (res) => {
          console.log("获取设备是否在线，API获取失败! res: ");
          console.log(res);
          statue=0;
        },
      });
  },

     //获取设备影子
     getshadow:function(){
      var that=this;  //这个很重要，在下面的回调函数中由于异步问题不能有效修改变量，需要用that获取
       if(statue==1){
       console.log("开始获取影子");//打印完整消息
       var token=wx.getStorageSync('token');//读缓存中保存的token
       //把这个灭了
       //console.log("我的toekn:"+token);//打印完整消息
       wx.request({
           url: 'https://ae6b0548f9.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/34784741455c40919d962306ab1013d5/devices/6852ab2732771f177b435d67_2659220572/shadow',
           data:'',
           method: 'GET', // OPTIONS, GET, HEAD, POST, PUT, DELETE, TRACE, CONNECT
           header: {'content-type': 'application/json','X-Auth-Token':token }, //请求的header 
           success: function(res){// success
             // success
             //把这个灭了
               console.log(res);//打印完整消息
               var shadow=JSON.stringify(res.data.shadow[0].reported.properties);
               console.log('设备影子数据：'+shadow);
               //以下根据自己的设备属性进行解析
               //我的设备影子：{"Temp":30,"temp":89,"Dev_data":77.20592,"humi":80,"light":3000,"GPS_N":3904.2279,"GPS_E":11706.2279,"warning":1,"MPU6050":1,"foot":12,"led":1,"temps":"89"}
               var Roll=JSON.stringify(res.data.shadow[0].reported.properties.roll);
               var Speed=JSON.stringify(res.data.shadow[0].reported.properties.speed);
               var Yaw=JSON.stringify(res.data.shadow[0].reported.properties.yaw);
               var Pitch=JSON.stringify(res.data.shadow[0].reported.properties.pitch);
               console.log('角度='+Roll+'°');
               console.log('速度='+Speed+'v/s');
               
               // 将数据绑定到页面变量
               that.setData({
                // result: '速度'+Speed+'v/s,摇头角度'+Roll+'°,水平旋转'+Yaw+'°,俯仰角度'+Pitch+'°',
                 speed: Speed,
                 roll: Roll,
                 yaw: Yaw,
                 pitch: Pitch
               });
           },
           fail:function(){
               // fail
               console.log("获取影子失败");//打印完整消息
           },
           complete: function() {
               // complete
               console.log("获取影子完成");//打印完整消息
           } 
       });
      }
      else{
        // 设备不在线时，将所有参数设置为0
        console.log("设备不在线，参数设置为0");
        that.setData({
          speed: '0',
          roll: '0',
          yaw: '0',
          pitch: '0'
        });
      }
   },
   /**
    * 启动实时获取影子数据的定时器，每100毫秒调用一次getshadow方法
    */
   startRealTimeFetch2:function() {
    //每隔一段时间1秒获取影子数据的函数
    setInterval(()=>{
    this.getconnect();
    },100);
    },
   startRealTimeFetch1:function() {
     //每隔一段时间1秒获取影子数据的函数
     setInterval(()=>{
     this.getshadow();
     },100);
     },
   touchBtn_getconnect:function()
   {
       console.log("连接设备按钮按下");
       //this.setData({result:'获取token按钮按下'});
       this.startRealTimeFetch2();//获取设备在线情况
   },
   /**
    * 获取设备影子按钮按下：
    */
   touchBtn_getshadow:function()
   {
       console.log("获取设备影子按钮按下");
       //this.setData({result:'获取设备影子按钮按下'});
       this.startRealTimeFetch1();
   },
    /**
    * 设备命令下发按钮按下：
    */
   /*touchBtn_setCommand:function()
   {
       console.log("设备命令下发按钮按下");
   },  
 */
   /**
    * 生命周期函数--监听页面加载
    */
   onLoad(options) {
    this.gettoken();
   },
 
   /**
    * 生命周期函数--监听页面初次渲染完成
    */
   onReady() {
 
   },
 
   /**
    * 生命周期函数--监听页面显示
    */
   onShow() {
 
   },
 
   /**
    * 生命周期函数--监听页面隐藏
    */
   onHide() {
 
   },
 
   /**
    * 生命周期函数--监听页面卸载
    */
   onUnload() {
 
   },
 
   /**
    * 页面相关事件处理函数--监听用户下拉动作
    */
   onPullDownRefresh() {
 
   },
 
   /**
    * 页面上拉触底事件的处理函数
    */
   onReachBottom() {
 
   },
 
   /**
    * 用户点击右上角分享
    */
   onShareAppMessage() {
 
   }
 })