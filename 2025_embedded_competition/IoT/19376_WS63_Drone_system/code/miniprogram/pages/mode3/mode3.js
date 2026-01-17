Page({
  data: {
    accelerationX: '0.00',
    accelerationY: '0.00',
    accelerationZ: '0.00',
    height: '0.00',
    distance: '0.00',
    heightPercent: 50,
    distanceAngle: 0,
    refreshTimer: null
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
    //console.log("开始获取影子");
    var that = this;
    var token = wx.getStorageSync('token');
    if (token) {
   //   console.log("我的token:" + token);
      wx.request({
        url: 'https://0b9dd05036.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/4a43c01ea86a4b1d95163e63c5e9a1d4/devices/683d9ad2d582f200182d4c69_ws63_dorne/shadow',
        data: '',
        method: 'GET',
        header: {'content-type': 'application/json', 'X-Auth-Token': token},
        success: function (res) {
       //   console.log("获取影子成功");
         // console.log(res);
          if (res.data && res.data.shadow && res.data.shadow[2] && res.data.shadow[2].reported && res.data.shadow[2].reported.properties) {

            const properties = res.data.shadow[2].reported.properties;
            that.setData({
              accelerationX: properties.gx || '0.00',
              accelerationY: properties.gy || '0.00',
              accelerationZ : properties.gz || '0.00',
              height : properties.height || '0',
              distance : properties.distance || '0',
              // 其他字段同理
            });
          } else {
          //  that.setData({ result: '获取影子失败' });
          }
        },
        fail: function () {
         // console.log("获取影子失败");
       //   that.setData({ result: '获取影子失败' });
        },
        complete: function () {
        //  console.log("获取影子完成");
        }
      });
    } else {
      that.setData({ result: 'Token未获取' });
    }
  },


  onLoad: function() {
    // 页面加载时开始自动刷新
    this.startAutoRefresh();
  },
  
  onUnload: function() {
    // 页面卸载时清除定时器
    this.stopAutoRefresh();
  },
  
  updateData: function() {
    this.getshadow();
    // 添加数据更新动画
    this.animateData();
  },
  
  startAutoRefresh: function() {
    // 每0.5秒刷新一次数据
    this.refreshTimer = setInterval(() => {
      this.updateData();
    }, 50);
    
    // 立即执行一次数据更新
    this.gettoken();
  },
  
  stopAutoRefresh: function() {
    if (this.refreshTimer) {
      clearInterval(this.refreshTimer);
      this.refreshTimer = null;
    }
  },
  
  
  
  animateData: function() {
    // 为数据项添加闪烁动画
    const types = ['x-axis', 'y-axis', 'z-axis', 'altitude', 'distance'];
    types.forEach(type => {
      this.setData({
        [`${type}Animate`]: 'data-flash 0.3s'
      });
      
      setTimeout(() => {
        this.setData({
          [`${type}Animate`]: ''
        });
      }, 300);
    });
  }
})