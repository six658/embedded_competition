const tcp = getApp().globalData.socket;
Page({
    data: {
      username: '',
      password: ''
    },
    
    bindUsername: function(e) {
      this.setData({
        username: e.detail.value
      });
    },
    
    bindPassword: function(e) {
      this.setData({
        password: e.detail.value
      });
    },
    
    login: function() {
      var str = this.data.username + ':' + this.data.password;
      if (str === 'app:12345') {
        wx.navigateTo({
          url: '/pages/index/index'
        });
      } else {
        wx.showToast({
          title: '用户名或密码错误',
          icon: 'none'
        });
      }
    }
  });
  