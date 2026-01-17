//app.js
App({
  globalData: {
    // 腾讯云物联网通信平台中获取 产品ID和设备名称
    productId: "TKAD2WCU3C", // 产品ID
    deviceName: "Hi3861_MQTT", // 设备名称
    // 腾讯云控制台-访问管理-访问密钥-API密钥管理中获取 SecretId, SecretKey
    secretId: "AKIDb3GG1XnnX2GEvLVO1rUryhAMJzQbWAYf",
    secretKey: "sRjkUxA6lAIAl58uVszpOhjUyC9pFPIv",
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
        env: "apple-523-7g2ofhc07709ba5d",
        traceUser: true,
      })
    }
  },
  // custome
  
})