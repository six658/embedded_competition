Page({
  data: {
    Device_ID: "6825864a9314d118511c0698_20250515",
    Device_name: "慧瞳植保设备1",
    temperature: "",   // 显示字段依旧小写
    Humidity: "",
    Gas: "",
    disease1: ""
  },

  gotoHiPage() {
    wx.navigateTo({
      url: '/pages/xiaotian/xiaotian'
    });
  },

  onLoad() {
    this.update(); // 页面加载自动刷新一次
  },

  // 刷新按钮
  update() {
    const that = this;
    that.getToken(() => {
      that.getShadow();
    });
  },

  // 获取 token
  getToken(callback) {
    wx.request({
      url: 'https://iam.cn-north-4.myhuaweicloud.com/v3/auth/tokens',
      method: 'POST',
      data: JSON.stringify({
        auth: {
          identity: {
            methods: ['password'],
            password: {
              user: {
                name: 'Huang_IAM',
                password: 'hjp77268254',
                domain: { name: 'RichieHuang2022' }
              }
            }
          },
          scope: { project: { id: '54393699fae14fa898525edcd958e5f4' } }
        }
      }),
      header: {
        'Content-Type': 'application/json'
      },
      success(res) {
        const token = res.header['X-Subject-Token'];
        if (token) {
          wx.setStorageSync("token", token);
          console.log("✅ Token 获取成功：", token);
          if (callback) callback();
        } else {
          wx.showToast({ title: 'Token为空', icon: 'none' });
        }
      },
      fail() {
        wx.showToast({ title: 'Token获取失败', icon: 'none' });
      }
    });
  },

  // 获取设备影子
  getShadow() {
    const that = this;
    const token = wx.getStorageSync("token");

    if (!token) {
      wx.showToast({ title: '请先获取token', icon: 'none' });
      return;
    }

    wx.request({
      url: 'https://65213f0654.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/54393699fae14fa898525edcd958e5f4/devices/6825864a9314d118511c0698_20250515/shadow',
      method: 'GET',
      header: {
        'X-Auth-Token': token,
        'Instance-Id': '9a600aab-dd0b-4ee3-b34e-016ab6e8944f'
      },
      success(res) {
        try {
          const shadowList = res.data.shadow;
          const agriculture = shadowList.find(item => item.service_id === 'Agriculture');
          const props = agriculture?.reported?.properties;

          if (!props) throw new Error("影子数据结构错误");

          console.log("✅ props 原始数据：", props);

          const updateObj = {};
          if ('Temperature' in props) updateObj.temperature = props.Temperature;
          if ('Humidity' in props) updateObj.Humidity = props.Humidity;
          if ('Gas' in props) updateObj.Gas = props.Gas;
          if ('Disease1' in props) updateObj.disease1 = props.Disease1;

          that.setData(updateObj);
          console.log("✅ 设置界面字段：", updateObj);
        } catch (err) {
          console.error("❌ 数据解析失败", err);
          wx.showToast({ title: '影子数据异常', icon: 'none' });
        }
      },
      fail(err) {
        console.error("❌ 请求失败", err);
        wx.showToast({ title: '影子请求失败', icon: 'none' });
      }
    });
  },

  // 跳转函数（保留）
  bindViewTap1() {
    const targetUrl = encodeURIComponent('http://123.249.105.214:5001/');
    wx.navigateTo({
      url: `/pages/webview/webview?url=${targetUrl}`
    });
  }
});
