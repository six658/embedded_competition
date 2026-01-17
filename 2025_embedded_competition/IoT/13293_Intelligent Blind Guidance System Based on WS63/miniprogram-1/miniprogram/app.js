// app.js
App({
    globalData: {
      qqMapKey: 'MQTBZ-J7PEZ-6J4XR-733ZF-XBOXQ-ILB2Y',
      deviceId: 'blind_device_001'
    },
    
    onLaunch() {
      // 修复 __route__ 错误
      if (typeof __route__ === 'undefined') {
        const pages = getCurrentPages();
        if (pages.length) {
          __route__ = pages[pages.length - 1].route;
        }
      }
      
      // 初始化云开发 - 使用您的实际环境ID替换下面字符串
      wx.cloud.init({
        env: 'blind-assist-1g7ixw08801d0912', // 这里替换为您的真实环境ID
        traceUser: true
      });
      
      // 检查云开发是否初始化成功
      console.log('云开发初始化状态:', wx.cloud);
    }
  });