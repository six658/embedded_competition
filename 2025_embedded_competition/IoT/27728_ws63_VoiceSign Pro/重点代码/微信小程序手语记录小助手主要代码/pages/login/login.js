Page({
    data: {
      username: '',
      password: ''
    },
  
    onUsernameInput(e) {
      this.setData({ username: e.detail.value })
    },
  
    onPasswordInput(e) {
      this.setData({ password: e.detail.value })
    },
  
    onLogin() {
      const { username, password } = this.data
      if (!username) {
        wx.showToast({ title: '请输入用户名', icon: 'none' })
        return
      }
      if (!password) {
        wx.showToast({ title: '请输入密码', icon: 'none' })
        return
      }
  
      wx.showLoading({ title: '登录中...' })
      
      wx.cloud.callFunction({
        name: 'userLogin', //云函数名称
        data: { //传递参数
          type: 'login',  //调用的云函数内部类型
          username,  //用户名
          password   //密码
        },
        success: res => {
          wx.hideLoading()
          if (res.result.code === 200) {
            const userInfo = {
              username,
              randomInfo: res.result.data.randomInfo
            };
            
            // 保存用户信息
            wx.setStorageSync('userInfo', userInfo);
            
            // 获取App实例并启动新会话
            const app = getApp();
            app.setUserInfo(userInfo);
            app.startNewSession(username);
            
            // 跳转到首页
            wx.redirectTo({ url: '/pages/index/index' });
            
          } else {
            wx.showToast({ title: res.result.message, icon: 'none' })
          }
        },
        fail: () => {
          wx.hideLoading()
          wx.showToast({ title: '登录失败', icon: 'none' })
        }
      })
    },
  
    goToRegister() {
      wx.navigateTo({ url: '/pages/register/register' })
    }
  })