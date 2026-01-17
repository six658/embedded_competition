Page({
  data: {
    username: '',
    password: ''
  },

  onUsernameInput(e) {
    this.setData({ username: e.detail.value });
  },

  onPasswordInput(e) {
    this.setData({ password: e.detail.value });
  },

  handleLogin() {
    wx.showToast({ title: '登录成功', icon: 'success' });

    setTimeout(() => {
      wx.switchTab({
        url: '/pages/Huawei_IOT',
        success() {
          console.log('switchTab跳转成功');
        },
        fail(err) {
          console.warn('switchTab跳转失败，尝试redirectTo', err);
          wx.redirectTo({
            url: '/pages/Huawei_IOT'
          });
        }
      });
    }, 500);
  }
});
