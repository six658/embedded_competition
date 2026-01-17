Page({
    data: {
      username: '',
      password: '',
      confirmPassword: ''
    },
  
    onUsernameInput(e) {
      this.setData({ username: e.detail.value })
    },
  
    onPasswordInput(e) {
      this.setData({ password: e.detail.value })
    },
    
    onConfirmPasswordInput(e) {
      this.setData({ confirmPassword: e.detail.value })
    },
  
    onRegister() {
      const { username, password, confirmPassword } = this.data
      
      if (!username) {
        wx.showToast({ title: '请输入用户名', icon: 'none' })
        return
      }
      if (!password) {
        wx.showToast({ title: '请输入密码', icon: 'none' })
        return
      }
      if (password !== confirmPassword) {
        wx.showToast({ title: '两次密码不一致', icon: 'none' })
        return
      }
  
      wx.showLoading({ title: '注册中...' })
      
      wx.cloud.callFunction({
        name: 'userLogin',
        data: {
          type: 'register',
          username,
          password
        },
        success: res => {
          wx.hideLoading()
          if (res.result.code === 200) {
            wx.showToast({ title: '注册成功' })
            setTimeout(() => {
              wx.navigateBack()
            }, 1500)
          } else {
            wx.showToast({ title: res.result.message, icon: 'none' })
          }
        },
        fail: () => {
          wx.hideLoading()
          wx.showToast({ title: '注册失败', icon: 'none' })
        }
      })
    },
    
    goToLogin() {
      wx.navigateBack()
    }
  })