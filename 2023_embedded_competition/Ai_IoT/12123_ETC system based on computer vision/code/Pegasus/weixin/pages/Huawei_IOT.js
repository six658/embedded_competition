// pages/Huawei_IOT.js
Page({
  /**
     * 页面的初始数据
     */
    data: {
      result:'等待获取token',
  },
  /**
   * 获取token按钮按下：
   */
  touchBtn_gettoken:function()
  {
      console.log("获取token按钮按下");
      this.setData({result:'获取token按钮按下'})
      this.gettoken();
  },
  /**
   * 获取设备影子按钮按下：
   */
  touchBtn_getshadow:function()
  {
    console.log("开始获取影子");//打印完整消息
    var that=this;  //这个很重要，在下面的回调函数中由于异步问题不能有效修改变量，需要用that获取
    var token=wx.getStorageSync('token');//读缓存中保存的token
    wx.request({
        url: 'https://a7fc3eff91.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/64609aeca1e0862b43d09db3/devices/64609aeca1e0862b43d09db3_0000/shadow',
        data:'',
        method: 'GET', // OPTIONS, GET, HEAD, POST, PUT, DELETE, TRACE, CONNECT
        header: {'content-type': 'application/json','X-Auth-Token':token }, //请求的header 
        success: function(res){// success
        // success
            console.log(res);//打印完整消息
            var shadow=JSON.stringify(res.data.shadow[0].reported.properties);
            console.log('设备影子数据：'+shadow);
            //以下根据自己的设备属性进行解析
            //我的设备影子：{"Temp":30,"temp":89,"Dev_data":77.20592,"humi":80,"light":3000,"GPS_N":3904.2279,"GPS_E":11706.2279,"warning":1,"MPU6050":1,"foot":12,"led":1,"temps":"89"}
            var weight=JSON.stringify(res.data.shadow[0].reported.properties.weight);
            var LicenseNumber=JSON.stringify(res.data.shadow[0].reported.properties.LicenseNumber);
            console.log('重量='+weight+'g');
            console.log('车牌号='+LicenseNumber);
            that.setData({result:'重量'+weight+'g,车牌号'+LicenseNumber});
        },
        fail:function(){
            // fail
            console.log("获取影子失败");//打印完整消息
            console.log("请先获取token");//打印完整消息
        },
        complete: function() {
            // complete
            console.log("获取影子完成");//打印完整消息
        } 
    });
  },
   /**
   * 设备命令下发按钮按下：
   */
  touchBtn_setCommand:function()
  {
      console.log("设备命令下发按钮按下");
  },
    /**
     * 获取token
     */
    gettoken:function(){
      console.log("开始获取。。。");//打印完整消息
      var that=this;  //这个很重要，在下面的回调函数中由于异步问题不能有效修改变量，需要用that获取
      wx.request({
          url: 'https://iam.cn-north-4.myhuaweicloud.com/v3/auth/tokens',
          data:'{"auth":{"identity":{"methods":["password"],"password":{"user":{"name":"nanjin","password":"1346792580OO!","domain":{"name":"hid_rtcss4krc_bc3dp"}}}},"scope":{"project":{"name":"cn-north-4"}}}}',
          method: 'POST', // OPTIONS, GET, HEAD, POST, PUT, DELETE, TRACE, CONNECT
          header: {'content-type': 'application/json' }, // 请求的 header 
          success: function(res){// success
            // success
              console.log("获取token成功");//打印完整消息
              console.log(res);//打印完整消息           
              var token='';
              token=JSON.stringify(res.header['X-Subject-Token']);//解析消息头token
              token=token.replaceAll("\"", "");
              console.log("获取token=\n"+token);//打印token
              wx.setStorageSync('token',token);//把token写到缓存中,以便可以随时随地调用
          },
          fail:function(){
              // fail
              console.log("获取token失败");//打印完整消息
          },
          complete: function() {
              // complete
              console.log("获取token完成");//打印完整消息
          } 
      });
  },
})