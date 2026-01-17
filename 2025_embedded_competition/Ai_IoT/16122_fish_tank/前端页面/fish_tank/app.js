// app.js
App({
  onLaunch:function() {
    wx.cloud.init({
      env:"cloud1-1g84owj8890564fc"
    })
  },
  globalData: {
    userInfo: null,
    //IAM的网址
    iamEndpoint: "iam.cn-north-4.myhuaweicloud.com",   
    // 账号名
    userName: "hw041603458",
    // IAM用户名
    iamUserName: "which",
    // IAM密码
    iamUserPassword: "wyq198221",
    // 所属项目名
    productName: "cn-north-4",
    // IoTDA的网址
    iotDAEndpoint: "287b48a6d1.st1.iotda-app.cn-north-4.myhuaweicloud.com",
    // 产品ID
    project_id: "b3389d5ab98b4482860e7dd1dc34b284",
    // 项目ID
    product_id: "68615e8d32771f177b471bc6",
    // 设备ID
    device_id: "68615e8d32771f177b471bc6_hi3861_led",

    color: 'rgb(0,0,0)'
  }
})
