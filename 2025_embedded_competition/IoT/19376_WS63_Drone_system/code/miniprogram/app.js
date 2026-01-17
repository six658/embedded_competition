App({
  onLaunch: function() {
    // 初始化云开发
    wx.cloud.init({
      env: 'your-env-id',
      traceUser: true
    });
  },
  globalData: {
    token: null,
    deviceData: null
  }
})