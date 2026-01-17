// pages/enter/index.js
var app = getApp();
Page({
  /**
   * 页面的初始数据
   */
  data: {
    text : "GOOD",
    batterylife : app.globalData.batterylife,
  },

  /**
   * 生命周期函数--监听页面加载
   */
  onLoad:function(options) {
    this.update();
    this.onShow();
  },

  update() {
    wx.showLoading({
      title: 'waiting~',
    })
    wx.cloud.callFunction({
      name: 'iothub-shadow-query',
      data: {
        ProductId: app.globalData.productId,
        DeviceName: app.globalData.deviceName,
        SecretId: app.globalData.secretId,
        SecretKey: app.globalData.secretKey,
      },
      success: res => {
        wx.showToast({
          icon: 'none',
          title: '刷新成功',
        })
        //JSON转译回来 成为deviceData
        let deviceData = JSON.parse(res.result.Data)
        console.log("result:", deviceData)
        console.log(deviceData.payload.state.reported.batterylife)
        app.globalData.batterylife = deviceData.payload.state.reported.batterylife
      },
      fail: err => {
        wx.showToast({
          icon: 'none',
          title: 'Subscribe失败，获取云端数据失败',
        })
        console.error('[云函数] [iotexplorer] 调用失败：', err)
      }
    })
  },

  goToPage_mine(){
    wx.navigateTo({
      url: '../login/login',
    })
  },

  goToPage_main(){
    wx.navigateTo({
      url: '../main/main',
    })
  },


  // 拨打热线热线
  callPhone:function(){
    wx.makePhoneCall({
      phoneNumber: "110",
      success: function () {
        console.log("拨打电话成功！")
      },
      fail: function () {
        console.log("拨打电话失败！")
      }
    })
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
    this.setData({
      batterylife: app.globalData.batterylife
    })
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
    wx.cloud.callFunction({
      name: 'iothub-shadow-query',
      data: {
        ProductId: app.globalData.productId,
        DeviceName: app.globalData.deviceName,
        SecretId: app.globalData.secretId,
        SecretKey: app.globalData.secretKey,
      },
      success: res => {
        wx.showToast({
          icon: 'none',
          title: '刷新成功',
        })
        //JSON转译回来 成为deviceData
        let deviceData = JSON.parse(res.result.Data)
        console.log("result:", deviceData)
        console.log(deviceData.payload.state.reported.batterylife)
        this.data.batterylife = deviceData.payload.state.reported.batterylife
      },

      fail: err => {
        wx.showToast({
          icon: 'none',
          title: 'Subscribe失败，获取云端数据失败',
        })
        console.error('[云函数] [iotexplorer] 调用失败：', err)
      }
    })
    wx.stopPullDownRefresh()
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