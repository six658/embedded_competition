// pages/huawei_iot.js
Page({
  data: {
    result: '等待获取Token',
    commands: ['', '', ''],
    modes: [
      { gx_0: '0', gy_0: '0', gz_0: '0', height_0: '0', distance_0: '0' },
      { gx_0: '0', gy_0: '0', gz_0: '0', height_0: '0', distance_0: '0' },
      { gx_0: '0', gy_0: '0', gz_0: '0', height_0: '0', distance_0: '0' }
    ]
  },

  bindInputCommand: function (e) {
    const index = e.currentTarget.dataset.index;
    const commands = this.data.commands;
    commands[index] = e.detail.value;
    this.setData({ commands });
  },

  sendCommand: function (e) {
    const index = e.currentTarget.dataset.index;
    const command = this.data.commands[index];
    console.log("下发命令：" + command);
    // 在这里添加下发命令的逻辑
  },

  touchBtn_gettoken: function () {
    console.log("获取Token按钮按下");
    this.gettoken();
  },

  touchBtn_getshadow: function () {
    console.log("获取设备影子按钮按下");
    this.getshadow();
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

  getshadow: function () {
    console.log("开始获取影子");
    var that = this;
    var token = wx.getStorageSync('token');
    if (token) {
      console.log("我的token:" + token);
      wx.request({
        url: 'https://0b9dd05036.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/4a43c01ea86a4b1d95163e63c5e9a1d4/devices/683d9ad2d582f200182d4c69_ws63_dorne/shadow',
        data: '',
        method: 'GET',
        header: {'content-type': 'application/json', 'X-Auth-Token': token},
        success: function (res) {
          console.log("获取影子成功");
          console.log(res);
          if (res.data && res.data.shadow && res.data.shadow[0] && res.data.shadow[0].reported && res.data.shadow[0].reported.properties) {
            var shadow = res.data.shadow[0].reported.properties;
            var modes = that.data.modes;
            modes.forEach((mode, index) => {
              mode.gx_0 = shadow.gx || '0';
              mode.gy_0 = shadow.gy || '0';
              mode.gz_0 = shadow.gz || '0';
              mode.height_0 = shadow.height || '0';
              mode.distance_0 = shadow.distance || '0';
            });
            that.setData({ modes });
          } else {
            that.setData({ result: '获取影子失败' });
          }
        },
        fail: function () {
          console.log("获取影子失败");
          that.setData({ result: '获取影子失败' });
        },
        complete: function () {
          console.log("获取影子完成");
        }
      });
    } else {
      that.setData({ result: 'Token未获取' });
    }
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