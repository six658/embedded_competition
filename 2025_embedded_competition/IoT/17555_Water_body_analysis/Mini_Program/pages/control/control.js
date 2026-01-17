// pages/control/control.js
Page({

  /**
   * 页面的初始数据
   */
  data: {
    result:null
  },

  gettoken: function () {
    console.log("开始获取。。。");//打印完整消息
    var that = this;  //这个很重要，在下面的回调函数中由于异步问题不能有效修改变量，需要用that获取
    wx.request({
        url: 'https://iam.cn-north-4.myhuaweicloud.com/v3/auth/tokens',
        data: '{"auth":{"identity":{"methods":["password"],"password":{"user":{"name":"tyt060330","password":"272761qa","domain":{"name":"hid_gxhtbd67nsx30mn"}}}},"scope":{"project":{"name":"cn-north-4"}}}}',
        method: 'POST', // OPTIONS, GET, HEAD, POST, PUT, DELETE, TRACE, CONNECT
        header: { 'content-type': 'application/json' }, // 请求的 header 
        success: function (res) {// success
            // success
            var token = '';
            token = JSON.stringify(res.header['X-Subject-Token']);//解析消息头token
            token = token.replaceAll("\"", "");
            wx.setStorageSync('token', token);//把token写到缓存中,以便可以随时随地调用
        },
        fail: function () {
            // fail
            console.log("获取token失败");//打印完整消息
        },
        complete: function () {
            // complete
            console.log("获取token完成");//打印完整消息
        }
    });
},
    /**
     * 设备命令下发
     */
    setCommand1:function(){
      console.log("开始下发命令。。。");//打印完整消息
      var that=this;  //这个很重要，在下面的回调函数中由于异步问题不能有效修改变量，需要用that获取
      var token=wx.getStorageSync('token');//读缓存中保存的token
      wx.request({
          url: 'https://5844bea542.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/18d05ae81b4a4b35981edb48b78460f1/devices/68025d379314d11851135d88_dev1/commands',
          data:'{"service_id":"hi3863","command_name":"Control","paras":{"leftmotor":"1","rightmotor":"1"}}',
          method: 'POST', // OPTIONS, GET, HEAD, POST, PUT, DELETE, TRACE, CONNECT
          header: {'content-type': 'application/json','X-Auth-Token':token }, //请求的header 
          success: function(res){// success
              // success
              console.log("下发命令成功");//打印完整消息
              console.log(res);//打印完整消息
              
          },
          fail:function(){
              // fail
              console.log("命令下发失败");//打印完整消息
              console.log("请先获取token");//打印完整消息
          },
          complete: function() {
              // complete
              console.log("命令下发完成");//打印完整消息
              that.setData({result:'设备命令下发完成'});
          } 
      });
  },
    setCommand2:function(){
    console.log("开始下发命令。。。");//打印完整消息
    var that=this;  //这个很重要，在下面的回调函数中由于异步问题不能有效修改变量，需要用that获取
    var token=wx.getStorageSync('token');//读缓存中保存的token
    wx.request({
        url: 'https://5844bea542.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/18d05ae81b4a4b35981edb48b78460f1/devices/68025d379314d11851135d88_dev1/commands',
        data:'{"service_id":"hi3863","command_name":"Control","paras":{"leftmotor":"2","rightmotor":"2"}}',
        method: 'POST', // OPTIONS, GET, HEAD, POST, PUT, DELETE, TRACE, CONNECT
        header: {'content-type': 'application/json','X-Auth-Token':token }, //请求的header 
        success: function(res){// success
            // success
            console.log("下发命令成功");//打印完整消息
            console.log(res);//打印完整消息
            
        },
        fail:function(){
            // fail
            console.log("命令下发失败");//打印完整消息
            console.log("请先获取token");//打印完整消息
        },
        complete: function() {
            // complete
            console.log("命令下发完成");//打印完整消息
            that.setData({result:'设备命令下发完成'});
        } 
    });
},
    setCommand3:function(){
  console.log("开始下发命令。。。");//打印完整消息
  var that=this;  //这个很重要，在下面的回调函数中由于异步问题不能有效修改变量，需要用that获取
  var token=wx.getStorageSync('token');//读缓存中保存的token
  wx.request({
      url: 'https://5844bea542.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/18d05ae81b4a4b35981edb48b78460f1/devices/68025d379314d11851135d88_dev1/commands',
      data:'{"service_id":"hi3863","command_name":"Control","paras":{"leftmotor":"2","rightmotor":"1"}}',
      method: 'POST', // OPTIONS, GET, HEAD, POST, PUT, DELETE, TRACE, CONNECT
      header: {'content-type': 'application/json','X-Auth-Token':token }, //请求的header 
      success: function(res){// success
          // success
          console.log("下发命令成功");//打印完整消息
          console.log(res);//打印完整消息
          
      },
      fail:function(){
          // fail
          console.log("命令下发失败");//打印完整消息
          console.log("请先获取token");//打印完整消息
      },
      complete: function() {
          // complete
          console.log("命令下发完成");//打印完整消息
          that.setData({result:'设备命令下发完成'});
      } 
  });
},
    setCommand4:function(){
  console.log("开始下发命令。。。");//打印完整消息
  var that=this;  //这个很重要，在下面的回调函数中由于异步问题不能有效修改变量，需要用that获取
  var token=wx.getStorageSync('token');//读缓存中保存的token
  wx.request({
      url: 'https://5844bea542.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/18d05ae81b4a4b35981edb48b78460f1/devices/68025d379314d11851135d88_dev1/commands',
      data:'{"service_id":"hi3863","command_name":"Control","paras":{"leftmotor":"1","rightmotor":"2"}}',
      method: 'POST', // OPTIONS, GET, HEAD, POST, PUT, DELETE, TRACE, CONNECT
      header: {'content-type': 'application/json','X-Auth-Token':token }, //请求的header 
      success: function(res){// success
          // success
          console.log("下发命令成功");//打印完整消息
          console.log(res);//打印完整消息
          
      },
      fail:function(){
          // fail
          console.log("命令下发失败");//打印完整消息
          console.log("请先获取token");//打印完整消息
      },
      complete: function() {
          // complete
          console.log("命令下发完成");//打印完整消息
          that.setData({result:'设备命令下发完成'});
      } 
  });
},
    setCommand5:function(){
  console.log("开始下发命令。。。");//打印完整消息
  var that=this;  //这个很重要，在下面的回调函数中由于异步问题不能有效修改变量，需要用that获取
  var token=wx.getStorageSync('token');//读缓存中保存的token
  wx.request({
      url: 'https://5844bea542.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/18d05ae81b4a4b35981edb48b78460f1/devices/68025d379314d11851135d88_dev1/commands',
      data:'{"service_id":"hi3863","command_name":"Control","paras":{"leftmotor":"0","rightmotor":"0"}}',
      method: 'POST', // OPTIONS, GET, HEAD, POST, PUT, DELETE, TRACE, CONNECT
      header: {'content-type': 'application/json','X-Auth-Token':token }, //请求的header 
      success: function(res){// success
          // success
          console.log("下发命令成功");//打印完整消息
          console.log(res);//打印完整消息
          
      },
      fail:function(){
          // fail
          console.log("命令下发失败");//打印完整消息
          console.log("请先获取token");//打印完整消息
      },
      complete: function() {
          // complete
          console.log("命令下发完成");//打印完整消息
          that.setData({result:'设备命令下发完成'});
      } 
  });
},
    setCommand6:function(){
  console.log("开始下发命令。。。");//打印完整消息
  var that=this;  //这个很重要，在下面的回调函数中由于异步问题不能有效修改变量，需要用that获取
  var token=wx.getStorageSync('token');//读缓存中保存的token
  wx.request({
      url: 'https://5844bea542.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/18d05ae81b4a4b35981edb48b78460f1/devices/68025d379314d11851135d88_dev1/commands',
      data:'{"service_id":"hi3863","command_name":"Control","paras":{"deliver":"1"}}',
      method: 'POST', // OPTIONS, GET, HEAD, POST, PUT, DELETE, TRACE, CONNECT
      header: {'content-type': 'application/json','X-Auth-Token':token }, //请求的header 
      success: function(res){// success
          // success
          console.log("下发命令成功");//打印完整消息
          console.log(res);//打印完整消息
          
      },
      fail:function(){
          // fail
          console.log("命令下发失败");//打印完整消息
          console.log("请先获取token");//打印完整消息
      },
      complete: function() {
          // complete
          console.log("命令下发完成");//打印完整消息
          that.setData({result:'设备命令下发完成'});
      } 
  });
},
    setCommand7:function(){
  console.log("开始下发命令。。。");//打印完整消息
  var that=this;  //这个很重要，在下面的回调函数中由于异步问题不能有效修改变量，需要用that获取
  var token=wx.getStorageSync('token');//读缓存中保存的token
  wx.request({
      url: 'https://5844bea542.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/18d05ae81b4a4b35981edb48b78460f1/devices/68025d379314d11851135d88_dev1/commands',
      data:'{"service_id":"hi3863","command_name":"Control","paras":{"deliver":"2"}}',
      method: 'POST', // OPTIONS, GET, HEAD, POST, PUT, DELETE, TRACE, CONNECT
      header: {'content-type': 'application/json','X-Auth-Token':token }, //请求的header 
      success: function(res){// success
          // success
          console.log("下发命令成功");//打印完整消息
          console.log(res);//打印完整消息
          
      },
      fail:function(){
          // fail
          console.log("命令下发失败");//打印完整消息
          console.log("请先获取token");//打印完整消息
      },
      complete: function() {
          // complete
          console.log("命令下发完成");//打印完整消息
          that.setData({result:'设备命令下发完成'});
      } 
  });
},
  touchBtn_setCommand:function()
  {
    console.log("设备命令按钮按下");
    this.setData({result:"正在下发。。。"})
    this.setCommand1();
  },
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