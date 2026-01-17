// app.js
App({
  onLaunch() {
    // 初始化操作
    const logs = wx.getStorageSync('logs') || [];
    logs.unshift(Date.now());
    wx.setStorageSync('logs', logs);
    
    wx.login({
      success: res => console.log('登录成功', res),
      fail: err => console.error('登录失败', err)
    });
    
    this.initHuaweiCloudConfig();
  },
  
  // 初始化华为云配置
  initHuaweiCloudConfig() {
    const cachedToken = wx.getStorageSync('huaweiCloudToken');
    const tokenExpireTime = wx.getStorageSync('huaweiCloudTokenExpireTime');
    
    if (cachedToken && tokenExpireTime && Date.now() < tokenExpireTime) {
      this.globalData.huaweiCloud.X_Auth_Token = cachedToken;
    } else {
      // 令牌已过期或无效，清除缓存
      wx.removeStorageSync('huaweiCloudToken');
      wx.removeStorageSync('huaweiCloudTokenExpireTime');
    }
  },
  
  globalData: {
    userInfo: null,
    huaweiCloud: {
      iamEndpoint: "iam.cn-north-4.myhuaweicloud.com",       // IAM服务端点
      domainName: "obbbss",                                  // 华为云账号名（域名）
      username: "wechat",                                    // IAM用户名
      password: "gaofengli788931",                           // IAM密码
      region: "cn-north-4",                                  // 区域
      iotDAEndpoint: "540825d61b.st1.iotda-app.cn-north-4.myhuaweicloud.com", // IoTDA端点
      project_id: "6847fae8d582f200182febcb",                // 项目ID
      device_id: "6847fae8d582f200182febcb_hi3861",          // 设备ID
      X_Auth_Token: null                                     // 访问令牌
    }
  },
  
  // **核心方法：获取华为云访问令牌（必须存在）**
  getHuaweiCloudToken() {
    return new Promise((resolve, reject) => {
      // 已有令牌则直接返回
      if (this.globalData.huaweiCloud.X_Auth_Token) {
        return resolve(this.globalData.huaweiCloud.X_Auth_Token);
      }
      
      // 从本地缓存获取令牌
      const cachedToken = wx.getStorageSync('huaweiCloudToken');
      const tokenExpireTime = wx.getStorageSync('huaweiCloudTokenExpireTime');
      
      if (cachedToken && tokenExpireTime && Date.now() < tokenExpireTime) {
        this.globalData.huaweiCloud.X_Auth_Token = cachedToken;
        return resolve(cachedToken);
      }
      
      // 清除无效缓存
      if (cachedToken) {
        wx.removeStorageSync('huaweiCloudToken');
        wx.removeStorageSync('huaweiCloudTokenExpireTime');
      }
      
      // 发送请求获取新令牌（使用IoT服务API）
      const url = `https://${this.globalData.huaweiCloud.iamEndpoint}/v3/auth/tokens`;
      wx.request({
        url,
        method: "POST",
        header: { "Content-Type": "application/json" },
        data: {
          auth: {
            identity: {
              methods: ["password"],
              password: {
                user: {
                  name: this.globalData.huaweiCloud.username,
                  password: this.globalData.huaweiCloud.password,
                  domain: { name: this.globalData.huaweiCloud.domainName }
                }
              }
            },
            scope: { project: { name: this.globalData.huaweiCloud.region } }
          }
        },
        success: (res) => {
          if (res.statusCode === 201) {
            const newToken = res.header["X-Subject-Token"];
            if (newToken) {
              // 解析令牌有效期（从响应体中获取）
              const expiresAt = this.parseTokenExpireTime(res.data);
              
              this.globalData.huaweiCloud.X_Auth_Token = newToken;
              wx.setStorageSync('huaweiCloudToken', newToken);
              wx.setStorageSync('huaweiCloudTokenExpireTime', expiresAt);
              
              resolve(newToken);
            } else {
              reject(new Error("响应中未包含X-Subject-Token"));
            }
          } else {
            // 尝试使用IoT服务的认证API
            this.getIoTDAToken().then(resolve).catch(reject);
          }
        },
        fail: (err) => {
          // 尝试使用IoT服务的认证API
          this.getIoTDAToken().then(resolve).catch(reject);
        }
      });
    });
  },
  
  // 使用IoT服务API获取令牌
  getIoTDAToken() {
    return new Promise((resolve, reject) => {
      const url = `https://${this.globalData.huaweiCloud.iotDAEndpoint}/v5/iot/auth/login`;
      
      wx.request({
        url,
        method: "POST",
        header: { "Content-Type": "application/json" },
        data: {
          app_id: this.globalData.huaweiCloud.project_id, // 使用project_id作为app_id
          secret: this.globalData.huaweiCloud.password   // 使用密码作为secret
        },
        success: (res) => {
          if (res.statusCode === 200 && res.data && res.data.access_token) {
            const newToken = res.data.access_token;
            const expiresIn = res.data.expires_in || 24 * 60 * 60; // 默认24小时
            
            this.globalData.huaweiCloud.X_Auth_Token = newToken;
            wx.setStorageSync('huaweiCloudToken', newToken);
            wx.setStorageSync('huaweiCloudTokenExpireTime', Date.now() + expiresIn * 1000);
            
            resolve(newToken);
          } else {
            reject(new Error(`IoT认证失败: ${res.data?.error_msg || '未知错误'}`));
          }
        },
        fail: (err) => reject(new Error(`IoT网络请求失败: ${err.errMsg}`))
      });
    });
  },
  
  // 解析令牌有效期
  parseTokenExpireTime(tokenData) {
    try {
      // 从响应数据中提取过期时间
      if (tokenData && tokenData.token && tokenData.token.expires_at) {
        const expiresAt = new Date(tokenData.token.expires_at).getTime();
        // 提前5分钟过期，避免边缘情况
        return expiresAt - 5 * 60 * 1000;
      }
      // 默认24小时有效期
      return Date.now() + 24 * 60 * 60 * 1000;
    } catch (e) {
      // 默认24小时有效期
      return Date.now() + 24 * 60 * 60 * 1000;
    }
  },
  
  // 验证令牌格式（JWT三段式或IoT服务令牌）
  validateTokenFormat(token) {
    // 检查是否为JWT格式或长字符串格式
    return token.split('.').length === 3 || token.length > 100;
  }
});