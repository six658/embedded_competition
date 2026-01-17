const app = getApp();

// 修复后的度分格式转十进制函数
function convertDMStoDecimal(dmsString) {
  // 处理无效输入
  if (!dmsString || typeof dmsString !== 'string') {
    console.error('无效的经纬度格式:', dmsString);
    return null;
  }
  
  // 移除方向标识(N,S,E,W)并分割度分
  const direction = dmsString.slice(-1).toUpperCase();
  const numberPart = parseFloat(dmsString.slice(0, -1));
  
  // 提取度和分（格式：dddmm.mmmm）
  const degrees = Math.floor(numberPart / 100);
  const minutes = numberPart % 100;
  
  // 计算十进制值（关键修正：分钟除以60）
  const decimalValue = degrees + (minutes / 60);
  
  // 根据方向调整符号（南纬和西经为负）
  if (direction === 'S' || direction === 'W') {
    return -decimalValue;
  }
  return decimalValue;
}

Page({
  data: {
    sensorData: {
      temperature: "--",
      humidity: "--",
      voltage: "--",
      car: "离线",
      Latitude: "--",
      Longitude: "--",
      address: "--" 
    },
    loading: false,
    refreshTime: "未更新"
  },
  
  onLoad() {
    console.log("app对象:", app);
    console.log("是否存在getHuaweiCloudToken方法:", app.getHuaweiCloudToken ? "存在" : "不存在");
    this.fetchSensorData();
    this.refreshInterval = setInterval(() => this.fetchSensorData(), 30000);
  },
  
  onUnload() {
    if (this.refreshInterval) clearInterval(this.refreshInterval);
  },

  fetchSensorData() {
    this.setData({ loading: true });
    
    app.getHuaweiCloudToken()
      .then(token => {
        console.log("获取到有效令牌:", token);
        const url = `https://${app.globalData.huaweiCloud.iotDAEndpoint}/v5/iot/${app.globalData.huaweiCloud.project_id}/devices/${app.globalData.huaweiCloud.device_id}/shadow`;
        console.log("请求URL:", url);
        
        wx.request({
          url,
          header: { "X-Auth-Token": token },
          method: "GET",
          timeout: 10000,
          success: (res) => {
            console.log("获取传感器数据成功", res);
            
            if (res.statusCode === 200) {
              // 检查是否有影子数据
              if (!res.data.shadow || res.data.shadow.length === 0) {
                console.error("设备未上报数据");
                wx.showToast({
                  title: "设备未上报数据",
                  icon: "none"
                });
                return;
              }
              
              const sensorData = this.parseSensorData(res.data);
              this.setData({ 
                sensorData,
                refreshTime: new Date().toLocaleTimeString()
              });
              
              // 调试日志：显示原始经纬度
              console.log('原始纬度:', sensorData.Latitude);
              console.log('原始经度:', sensorData.Longitude);
              
              // 统一使用相同的转换函数处理经纬度
              const decimalLatitude = convertDMStoDecimal(sensorData.Latitude);
              const decimalLongitude = convertDMStoDecimal(sensorData.Longitude);
              
              // 调试日志：显示转换后的经纬度
              console.log('转换后的纬度:', decimalLatitude);
              console.log('转换后的经度:', decimalLongitude);
              
              // 检查经纬度范围
              if (decimalLatitude !== null && decimalLongitude !== null &&
                  decimalLatitude >= -90 && decimalLatitude <= 90 && 
                  decimalLongitude >= -180 && decimalLongitude <= 180) {
                // 调用逆地址解析函数
                this.reverseGeocoder(decimalLatitude, decimalLongitude);
              } else {
                console.error('经纬度超出有效范围或转换失败:', decimalLatitude, decimalLongitude);
              }
              wx.showToast({ title: "数据更新成功", icon: "none" });
            } else {
              console.error("获取数据失败", res);
              wx.showToast({ 
                title: `获取数据失败: ${res.data?.error_msg || '未知错误'}`,
                icon: "none" 
              });
            }
          },
          fail: (err) => {
            console.error("网络错误", err);
            wx.showToast({ title: "网络错误，请重试", icon: "none" });
          },
          complete: () => this.setData({ loading: false })
        });
      })
      .catch(err => {
        console.error("认证失败", err);
        wx.showToast({ title: `认证失败: ${err.message}`, icon: "none" });
      });
  },
  
  parseSensorData(responseData) {
    console.log("解析数据前，响应数据结构:", responseData);
    
    // 从 responseData.shadow 中获取设备影子
    const shadows = responseData.shadow || [];
    const sensorData = {
      temperature: "--",
      humidity: "--",
      voltage: "--",
      car: "离线",
      Latitude: "--",
      Longitude: "--",
      address: "--"
    };
    
    // 遍历所有影子服务，查找需要的属性
    shadows.forEach(shadow => {
      const serviceId = shadow.service_id;
      // 优先从 reported.properties 中获取数据（根据实际响应结构调整）
      const properties = shadow.reported?.properties || shadow.properties || {};
      
      // 匹配实际的服务ID "attribute"
      if (serviceId === 'attribute') {
        // 解析环境数据
        sensorData.temperature = properties.temperature !== undefined ? 
          (typeof properties.temperature === 'number' ? 
            properties.temperature.toFixed(1) : properties.temperature) : "--";
        
        sensorData.humidity = properties.humidity !== undefined ? 
          (typeof properties.humidity === 'number' ? 
            properties.humidity.toFixed(1) : properties.humidity) : "--";
        
        // 电压值可能需要转换（根据实际情况调整）
        sensorData.voltage = properties.voltage !== undefined ? 
          (typeof properties.voltage === 'number' ? 
            (properties.voltage / 1000).toFixed(2) : "--") : "--";
        
        // 解析小车状态（根据实际属性名调整）
        sensorData.car = "在线";
        sensorData.infrared=properties.infrared;
        // 解析位置信息
        sensorData.Latitude = properties.Latitude !== undefined ? 
          (typeof properties.Latitude === 'number' ? 
            properties.Latitude.toFixed(6) : properties.Latitude) : "--";
        
        sensorData.Longitude = properties.Longitude !== undefined ? 
          (typeof properties.Longitude === 'number' ? 
            properties.Longitude.toFixed(6) : properties.Longitude) : "--";
      }
    });
    
    console.log("解析后的传感器数据:", sensorData);
    return sensorData;
  },
  
  reverseGeocoder(latitude, longitude) {
    if (latitude === "--" || longitude === "--" || latitude === null || longitude === null) {
      return;
    }
    console.log('调用逆地理编码的经纬度:', latitude, longitude);
    wx.request({
      url: 'https://apis.map.qq.com/ws/geocoder/v1/',
      data: {
        location: `${latitude},${longitude}`,
        key: 'XVQBZ-NYEL7-72KXR-PPVC7-PFWE3-X2BCT',
        get_poi: 0 // 不获取周边兴趣点信息
      },
      success: (res) => {
        if (res.data.status === 0) {
          const newSensorData = this.data.sensorData;
          newSensorData.address = res.data.result.address;
          this.setData({
            sensorData: newSensorData
          });
        } else {
          console.error('逆地址解析失败:', res.data.message);
        }
      },
      fail: (err) => {
        console.error('网络请求失败:', err);
      }
    });
  },
  
  onRefresh() {
    this.fetchSensorData();
  }
});