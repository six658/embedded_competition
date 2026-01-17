//app.js
App({
  globalData: {
    // 腾讯云物联网通信平台中获取 产品ID和设备名称
    productId: "3DBJAS6FUG", // 产品ID
    deviceName: "Hi", // 设备名称
    // 腾讯云控制台-访问管理-访问密钥-API密钥管理中获取 SecretId, SecretKey
    secretId: "AKIDLZu30lKkz877wWu7B3f3RgjZAnDPN7g4",
    secretKey: "HMFMI0UlqjT4XowrY5TgJiwxkLl05vYM",
    batterylife : 0, //default value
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


  onLaunch: function () {
    if (!wx.cloud) {
      console.error('请使用 2.2.3 或以上的基础库以使用云能力')
    } else {
      wx.cloud.init({
        // env 参数说明：
        //   env 参数决定接下来小程序发起的云开发调用（wx.cloud.xxx）会默认请求到哪个云环境的资源
        //   此处请填入环境 ID, 环境 ID 可打开云控制台查看
        //   如不填则使用默认环境（第一个创建的环境）
        env: "hi3861-mqtt-test-2fatfh78a869b42",
        traceUser: true,
      })
    }
  }
})
