App({
  onLaunch() {
    console.log("应用已启动");
  },

  globalData: {
    userInfo: null,

    // IAM 配置
    iamEndpoint: "iam.cn-north-4.myhuaweicloud.com",
    userName: "hid_pl50rxvmnm15xo3", //用户名
    iamUserName: "junjie chen",//IAM用户名
    iamUserPassword: "PiW.20051021",//IAM密码

    // 区域和项目
    region: "cn-north-4",
    project_id: "b429f9a1915a42b0bb2c1ed6769eb007".trim(), // 项目 ID
    product_id: "67ee436f2902516e866dc35a".trim(),         // 产品 ID
    device_id: "67ee436f2902516e866dc35a_1234".trim(),   // 设备 ID
 
    // IoT 平台
    iotDAEndpoint: "2224c435e4.st1.iotda-app.cn-north-4.myhuaweicloud.com",

    // 其他全局变量
    color: "rgb(0,0,0)"
  }
});
