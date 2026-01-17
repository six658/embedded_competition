Page({
    data: {
      result: '',
      token: '',
      Temperature: '',
      Humidity: '',
      light: '',
      lastUpdateTime: '',
      isLoading: false,
      showHighTempWarning: false,
      highTempText: '',
      showHumanWarning: false,
      helmet_status: '-',
      reflective_clothes_status: '-',
      everOnline: false
    },
  
    // 获取token
    gettoken() {
      this.setData({ isLoading: true });
      wx.request({
        url: 'https://iam.cn-north-4.myhuaweicloud.com/v3/auth/tokens',
        data: '{"auth": { "identity": {"methods": ["password"],"password": {"user": {"name": "abc","password": "lcw998877","domain": {"name": "hid_79i9uqtdj9_qlz6"}}}},"scope": {"project": {"id": "4a1c21df38884d35bc9f71d376424400"}}}}',
        method: 'POST',
        header: { 'content-type': 'application/json' },
        success: (res) => {
          if (res.statusCode === 201) {
            const token = res.header['X-Subject-Token'];
            if (token) {
              this.setData({ 
                token: token, 
                result: "token认证成功",
                isLoading: false,
                SensorStatus: '正常'
              });
              wx.setStorageSync('token', token);
              this.getshadow();
            } else {
              this.setData({ 
                result: "token获取失败：响应头中未找到X-Subject-Token",
                isLoading: false,
                SensorStatus: '离线'
              });
            }
          } else {
            this.setData({ 
              result: `认证失败：${res.statusCode}`,
              isLoading: false,
              SensorStatus: '离线'
            });
          }
        },
        fail: (err) => {
          this.setData({ 
            result: `认证请求失败：${err.errMsg}`,
            isLoading: false,
            SensorStatus: '离线'
          });
        }
      });
    },
  
    // 获取设备影子
    getshadow() {
      const token = wx.getStorageSync('token');
      if (!token) {
        this.setData({ result: "token不存在，请先获取token" });
        return;
      }
      
      this.setData({ isLoading: true });
      
      wx.request({
        url: 'https://dfd5a47a06.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/4a1c21df38884d35bc9f71d376424400/devices/683311e584adf27cda5c4875_hi3861/shadow',
        method: 'GET',
        header: { 
          'content-type': 'application/json', 
          'X-Auth-Token': token 
        },
        success: (res) => {
          console.log('Shadow response:', res);
          let props = {};
          if (res.statusCode === 200 && res.data.shadow && Array.isArray(res.data.shadow)) {
            // 查找 service_id 为 'EnvironmentMonitor' 的影子数据
            const envShadow = res.data.shadow.find(item => item.service_id === 'EnvironmentMonitor');
            if (envShadow && envShadow.reported && envShadow.reported.properties) {
              props = envShadow.reported.properties;
            }
            console.log('props:', props);
            
            // 格式化时间
            const now = new Date();
            const timeString = `${now.getHours().toString().padStart(2, '0')}:${now.getMinutes().toString().padStart(2, '0')}:${now.getSeconds().toString().padStart(2, '0')}`;
            
            this.setData({
              Temperature: props.Temperature !== undefined ? parseFloat(props.Temperature).toFixed(1) + '℃' : '-',
              Humidity: props.Humidity !== undefined ? parseFloat(props.Humidity).toFixed(1) + '%' : '-',
              GasConcentration: props.GasConcentration !== undefined ? props.GasConcentration : '-',
              HumanDetected: props.HumanDetected !== undefined ? (props.HumanDetected == 1 ? 1 : 0) : 0,
              showHumanWarning: props.HumanDetected == 1,
              HumanDetectCount: props.HumanDetectCount !== undefined ? props.HumanDetectCount : '-',
              SensorStatus: '在线',
              lastUpdateTime: timeString,
              result: '',
              isLoading: false,
              helmet_status: props.helmet_status !== undefined ? props.helmet_status : '-',
              reflective_clothes_status: props.reflective_clothes_status !== undefined ? props.reflective_clothes_status : '-',
              everOnline: true
            });
            
            // 高温预警条逻辑
            let tempValue = props.Temperature;
            if (typeof tempValue === 'string') {
              tempValue = parseFloat(tempValue);
            }
            if (tempValue > 40) {
              this.setData({
                showHighTempWarning: true,
                highTempText: `高温预警：当前温度${tempValue.toFixed(1)}℃，请注意防护！`
              });
              wx.vibrateLong && wx.vibrateLong();
              setTimeout(() => { wx.vibrateLong && wx.vibrateLong(); }, 400);
            } else {
              this.setData({
                showHighTempWarning: false,
                highTempText: ''
              });
            }
            // 人体检测到有人时震动
            if (props.HumanDetected == 1) {
              wx.vibrateLong && wx.vibrateLong();
              setTimeout(() => { wx.vibrateLong && wx.vibrateLong(); }, 400);
            }
            
            // 显示成功提示
            wx.showToast({
              title: '数据更新成功',
              icon: 'success',
              duration: 1500
            });
          } else {
            this.setData({
              Temperature: '-',
              Humidity: '-',
              GasConcentration: '-',
              HumanDetected: '-',
              HumanDetectCount: '-',
              SensorStatus: this.data.everOnline ? '在线' : '离线',
              result: `获取设备影子失败：${res.statusCode} - ${res.data.error?.message || '数据格式错误'}`,
              isLoading: false,
              helmet_status: '-',
              reflective_clothes_status: '-'
            });
            
            wx.showToast({
              title: '数据获取失败',
              icon: 'error',
              duration: 2000
            });
          }
        },
        fail: (err) => {
          console.error('Shadow request failed:', err);
          this.setData({
            Temperature: '-',
            Humidity: '-',
            GasConcentration: '-',
            HumanDetected: '-',
            HumanDetectCount: '-',
            SensorStatus: this.data.everOnline ? '在线' : '离线',
            result: `设备影子请求失败：${err.errMsg}`,
            isLoading: false,
            helmet_status: '-',
            reflective_clothes_status: '-'
          });
          
          wx.showToast({
            title: '网络请求失败',
            icon: 'error',
            duration: 2000
          });
        }
      });
    },
  
    onLoad() {
      this.gettoken();
    },
    
    // 重新认证
    retryAuth() {
      this.setData({ 
        result: "正在重新认证...",
        isLoading: true
      });
      
      wx.showLoading({
        title: '重新认证中...',
        mask: true
      });
      
      this.gettoken();
    },
    
    // 页面显示时刷新数据
    onShow() {
      this.gettoken();
    },
    
    // 下拉刷新
    onPullDownRefresh() {
      this.getshadow();
      wx.stopPullDownRefresh();
    }
  });