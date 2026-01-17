// index.js
// 获取应用实例
const app = getApp()
Page({
  data: {
    stateReported: {},
    auto_refresh : 0,
    motto: 'Hello World',
    test_text:'Pegasus',
    deviceTerminal:'控制设备',
    deviceOTA:'云端互联',
    deviceAI_Terminal:'AI智能终端',
    userInfo: {},
    hasUserInfo: false,
    canIUse: wx.canIUse('button.open-type.getUserInfo'),
    canIUseGetUserProfile: false,
    canIUseOpenData: wx.canIUse('open-data.type.userAvatarUrl') && wx.canIUse('open-data.type.userNickName'),// 如需尝试获取用户信息可改为false
  },
  // 事件处理函数
  bindViewTap() {
    wx.navigateTo({
      url: '../logs/logs'
    })
  },

  bindViewTap_1:function() {
    wx.navigateTo({
      url: '/pages/msgSendRead/msgSendRead',
      success:function(res){
        console.log(res.data)
      },
      fail:function(){},
      complete:function(){}
    })
  },

  bindViewTap_2:function() {
    wx.navigateTo({
      url: '/pages/TencentCloud/TencentCloud',
      success:function(res){
        console.log(res.data)
      },
      fail:function(){},
      complete:function(){}
    })
  },

  update() {
    wx.showLoading()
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
          title: 'Subscribe完成，获取云端数据成功',
        })
        //JSON转译回来 成为deviceData
        let deviceData = JSON.parse(res.result.Data)
        this.setData({
          stateReported: deviceData.payload.state.reported
        })
        console.log("result:", deviceData)
        console.log(deviceData.payload.state.reported.warning_state)
        app.globalData.batterylife = deviceData.payload.state.reported.warning_state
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

  startInter : function(){
    var that = this;
    console.log(that.data.auto_refresh);
    that.data.inter= setInterval(
        function () {
            // TODO 你需要无限循环执行的任务
      console.log('自动刷新开启')
      wx.cloud.callFunction({
        name: 'iothub-shadow-query',
        data: {
          ProductId: app.globalData.productId,
          DeviceName: app.globalData.deviceName,
          SecretId: app.globalData.secretId,
          SecretKey: app.globalData.secretKey,
        },
        success: res => {
          //JSON转译回来 成为deviceData
          let deviceData = JSON.parse(res.result.Data)
          console.log("result:", deviceData)
          app.globalData.batterylife = deviceData.payload.state.reported.batterylife
          //test!!!
        },
        fail: err => {
          wx.showToast({
            icon: 'none',
            title: 'Subscribe失败，获取云端数据失败',
          })
          console.error('[云函数] [iotexplorer] 调用失败：', err)
        }
      })
        }, 10000);
      //that.onLoad()
  },

  switchChange_autorefresh(){
    this.data.auto_refresh = !this.data.auto_refresh;
    if(this.data.auto_refresh){
      console.log('start auto refresh')
      this.startInter();
    }else{
    clearInterval(this.data.inter);
    console.log('clear auto refresh')
  }
  },

  switchChange_highviberate(e) {
    //this.update();
    let value = 0
    console.log(e)
    if (e.detail.value == true) {
      value = 1
    }
    let item = e.currentTarget.dataset.item
    let obj = {
      [`${item}`]: value
    }
    //JSON转化obj（即[`${item}`]: value） 并赋值为payload变量 -> {"light":1}
    let payload = JSON.stringify(obj)
    JSON.parse
    console.log("start to log payload")
    console.log(payload)
    wx.showLoading()
    wx.cloud.callFunction({
      name: 'iothub-publish',
      data: {
        SecretId: app.globalData.secretId,
        SecretKey: app.globalData.secretKey,
        ProductId: app.globalData.productId,
        DeviceName: app.globalData.deviceName,
        Topic: app.globalData.productId + "/" + app.globalData.deviceName + "/data",
        Payload: payload,
      },
      success: res => {
        wx.showToast({
          icon: 'none',
          title: 'publish完成',
        })
        console.log("res:", res)
      },
      fail: err => {
        wx.showToast({
          icon: 'none',
          title: 'publish失败，请连接设备',
        })
        console.error('[云函数] [iotexplorer] 调用失败：', err)
      }
    })  
  },
  
  onLoad() {
    if (wx.getUserProfile) {
      this.setData({
        canIUseGetUserProfile: true
      })
    }
  },
  getUserProfile(e) {
    // 推荐使用wx.getUserProfile获取用户信息，开发者每次通过该接口获取用户个人信息均需用户确认，开发者妥善保管用户快速填写的头像昵称，避免重复弹窗
    wx.getUserProfile({
      desc: '展示用户信息', // 声明获取用户个人信息后的用途，后续会展示在弹窗中，请谨慎填写
      success: (res) => {
        console.log(res)
        this.setData({
          userInfo: res.userInfo,
          hasUserInfo: true
        })
      }
    })
  },
  getUserInfo(e) {
    // 不推荐使用getUserInfo获取用户信息，预计自2021年4月13日起，getUserInfo将不再弹出弹窗，并直接返回匿名的用户个人信息
    console.log(e)
    this.setData({
      userInfo: e.detail.userInfo,
      hasUserInfo: true
    })
  },
   /**
   * 生命周期函数--监听页面显示
   */
  onShow: function () {

  },
  /**
   * 生命周期函数--监听页面卸载
   */
  onUnload: function () {
    wx.navigateBack({
      delta: 1,
    })
  },
})
