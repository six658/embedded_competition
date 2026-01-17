// pages/huawei_iot.js
Page({
  data: {
  },

  
  bindInputCommand: function (e) {
    const index = e.currentTarget.dataset.index;
    const commands = this.data.commands;
    commands[index] = e.detail.value;
    this.setData({ commands });
  },

  setCommand:function(commandData){
    console.log("开始下发命令。。。");//打印完整消息
    var that=this;  //这个很重要，在下面的回调函数中由于异步问题不能有效修改变量，需要用that获取
    var token=wx.getStorageSync('token');//读缓存中保存的token
    wx.request({
        url: 'https://0b9dd05036.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/4a43c01ea86a4b1d95163e63c5e9a1d4/devices/683d9ad2d582f200182d4c69_ws63_dorne/commands',
        data:commandData,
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




  climb: function () {
    console.log("上升");
    let commandData = {
    "service_id": "wxxs_control",
    "command_name": "remote_wx",
    "paras": { "remote_wx": 'climb' }
    };
    this.setCommand(commandData);
  },
  left_shift: function () {
    console.log("左侧横移");
    let commandData = {
      "service_id": "wxxs_control",
    "command_name": "remote_wx",
    "paras": { "remote_wx": 'left_shift' }
      };
      this.setCommand(commandData);
  },
  emergency_halt: function () {
    console.log("紧急制动");
    let commandData = {
      "service_id": "wxxs_control",
    "command_name": "remote_wx",
    "paras": { "remote_wx": 'emergency_halt' }
      };
      this.setCommand(commandData);
  },
  right_shift: function () {
    console.log("右侧横移");
    let commandData = {
      "service_id": "wxxs_control",
    "command_name": "remote_wx",
    "paras": { "remote_wx": 'right_shift' }
      };
      this.setCommand(commandData);
  },
  descent: function () {
    console.log("下降");
    let commandData = {
      "service_id": "wxxs_control",
    "command_name": "remote_wx",
    "paras": { "remote_wx": 'descent' }
      };
      this.setCommand(commandData);
  },
  rotate: function () {
    console.log("前倾");
    let commandData = {
      "service_id": "wxxs_control",
    "command_name": "remote_wx",
    "paras": { "remote_wx": 'float' }
      };
      this.setCommand(commandData);
  },
  spiral: function () {
    console.log("后倾");
    let commandData = {
      "service_id": "wxxs_control",
    "command_name": "remote_wx",
    "paras": { "remote_wx": 'back' }
      };
      this.setCommand(commandData);
  },
  hover: function () {
    console.log("悬停");
    let commandData = {
      "service_id": "wxxs_control",
      "command_name": "remote_wx",
      "paras": { "remote_wx": 'hover' }
      };
      this.setCommand(commandData);
  },
  start_control: function () {
    console.log("连接设备");
    this.gettoken();
  },

  gettoken: function () {
    console.log("开始获取。。。");
    var that = this;
    wx.request({
      url: 'https://iam.cn-north-4.myhuaweicloud.com/v3/auth/tokens',
      data: '{"auth": { "identity": {"methods": ["password"],"password": {"user": {"name": "FMWei","password": "1234578f","domain": {"name": "hid_hlw9ofik6anq331"}}}},"scope": {"project": {"name": "cn-north-4"}}}}',
      method: 'POST',
      header: {'content-type': 'application/json'},
      success: function (res) {
        console.log("获取token成功");
        console.log(res);
        var token = res.header['X-Subject-Token'];
        if (token) {
          console.log("获取token=\n" + token);
          wx.setStorageSync('token', token);
          that.setData({ result: 'Token获取成功' });
        } else {
          that.setData({ result: 'Token获取失败' });
        }
      },
      fail: function () {
        console.log("获取token失败");
        that.setData({ result: 'Token获取失败' });
      },
      complete: function () {
        console.log("获取token完成");
      }
    });
  },

  /**
    * 生命周期函数--监听页面加载
    */
  onLoad: function () {
  },

  /**
    * 生命周期函数--监听页面初次渲染完成
    */
  onReady: function () {

  },

  /**
    * 生命周期函数--监听页面显示
    */
  onShow: function () {

  },

  /**
    * 生命周期函数--监听页面隐藏
    */
  onHide: function () {

  },

  /**
    * 生命周期函数--监听页面卸载
    */
  onUnload: function () {

  },

  /**
    * 页面相关事件处理函数--监听用户下拉动作
    */
  onPullDownRefresh: function () {

  },

  /**
    * 页面上拉触底事件的处理函数
    */
  onReachBottom: function () {

  },

  /**
    * 用户点击右上角分享
    */
  onShareAppMessage: function () {

  }
});