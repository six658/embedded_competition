// pages/map/map.js
const app = getApp();

Page({
  data: {
    latitude: 39.9042,
    longitude: 116.4074,
    markers: [{
      id: 0,
      latitude: 39.9042,
      longitude: 116.4074,
      iconPath: '/images/marker.png',
      width: 30,
      height: 30
    }],
    deviceStatus: '未知',
    lastUpdateTime: '--',
    address: '正在获取位置...',
    routePolyline: [],
    routeInfo: null,
    showRoute: false,
    myLocation: null,
    includePoints: [],
    isAlerting: false,
    alertStatus: '未激活',
    token: null,
    showMap: false,
    buttonActive: null,
    connectionStatus: '未连接'
  },

  onLoad() {
    this.getHuaweiToken();
    this.tokenTimer = setInterval(() => {
      this.getHuaweiToken();
    }, 3600000);
  },

  onUnload() {
    clearInterval(this.tokenTimer);
    if (this.locationTimer) clearInterval(this.locationTimer);
  },

  // 获取华为云token
  getHuaweiToken() {
    const that = this;
    wx.showLoading({ title: '连接华为云...', mask: true });
    
    wx.request({
      url: 'https://iam.cn-north-4.myhuaweicloud.com/v3/auth/tokens',
      data: {
        "auth": { 
          "identity": {
            "methods": ["password"],
            "password": {
              "user": {
                "name": "chenzimo",
                "password": "15303160978cC",
                "domain": {"name": "hid_7ou8-p22_v6y_k8"}
              }
            }
          },
          "scope": {"project": {"name": "cn-north-4"}}
        }
      },
      method: 'POST',
      header: {'content-type': 'application/json'},
      success: function(res) {
        wx.hideLoading();
        const token = res.header['X-Subject-Token'];
        that.setData({ 
          token,
          connectionStatus: '已连接'
        });
        wx.setStorageSync('huawei_token', token);
        wx.showToast({
          title: '华为云连接成功',
          icon: 'success',
          duration: 2000
        });
      },
      fail: function() {
        wx.hideLoading();
        that.setData({ connectionStatus: '连接失败' });
        wx.showToast({
          title: '华为云连接失败',
          icon: 'error',
          duration: 2000
        });
      }
    });
  },

  // 显示当前位置
  showCurrentLocation() {
    this.setData({ 
      showMap: true,
      buttonActive: 'location'
    });
    
    this.getDeviceLocation();
    this.getMyLocation();
    
    if (this.locationTimer) clearInterval(this.locationTimer);
    this.locationTimer = setInterval(() => {
      this.getDeviceLocation();
    }, 30000);
  },

  // 从华为云获取设备位置
  getDeviceLocation() {
    const that = this;
    wx.showLoading({ title: '获取位置中...', mask: true });
    
    let token = this.data.token;
    if (!token) {
      token = wx.getStorageSync('huawei_token');
      if (!token) {
        wx.hideLoading();
        wx.showToast({ title: '请先连接华为云', icon: 'none' });
        return;
      }
      this.setData({ token });
    }
    
    wx.request({
      url: 'https://d94db39552.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/2873d883cb114184b3c2d36a76bd4318/devices/6845768532771f177b400a12_147852368/shadow',
      method: 'GET',
      header: {
        'content-type': 'application/json',
        'X-Auth-Token': token
      },
      success: function(res) {
        wx.hideLoading();
        if (res.data && res.data.shadow && res.data.shadow[0]) {
          const shadow = res.data.shadow[0];
          const properties = shadow.reported.properties;
          
          const longitude = parseFloat(properties.temperature);
          const latitude = parseFloat(properties.humidity);
          const timestamp = Date.now();
          
          that.setData({
            longitude: longitude,
            latitude: latitude,
            'markers[0].latitude': latitude,
            'markers[0].longitude': longitude,
            deviceStatus: '在线',
            lastUpdateTime: that.formatTime(timestamp)
          });
          
          that.reverseGeocode(latitude, longitude);
          
          if (that.data.showRoute) {
            that.planRoute();
          }
        } else {
          that.setData({
            deviceStatus: '离线',
            lastUpdateTime: '--'
          });
          wx.showToast({ title: '未找到设备位置', icon: 'none' });
        }
      },
      fail: function() {
        wx.hideLoading();
        wx.showToast({ title: '获取位置失败', icon: 'none' });
      }
    });
  },

  // 获取家属当前位置
  getMyLocation() {
    wx.getLocation({
      type: 'gcj02',
      success: res => {
        this.setData({
          myLocation: {
            latitude: res.latitude,
            longitude: res.longitude
          }
        });
        
        const markers = this.data.markers;
        markers.push({
          id: 1,
          latitude: res.latitude,
          longitude: res.longitude,
          iconPath: '/images/my_location.png',
          width: 30,
          height: 30
        });
        
        this.setData({ markers });
      },
      fail: err => {
        wx.showToast({ title: '需要位置权限才能规划路线', icon: 'none' });
      }
    });
  },

  // 格式化时间
  formatTime(timestamp) {
    const date = new Date(timestamp);
    const month = (date.getMonth() + 1).toString().padStart(2, '0');
    const day = date.getDate().toString().padStart(2, '0');
    const hours = date.getHours().toString().padStart(2, '0');
    const minutes = date.getMinutes().toString().padStart(2, '0');
    return `${month}-${day} ${hours}:${minutes}`;
  },

  // 逆地址解析
  reverseGeocode(lat, lng) {
    const that = this;
    const qqMapKey = 'MQTBZ-J7PEZ-6J4XR-733ZF-XBOXQ-ILB2Y';
    
    wx.request({
      url: 'https://apis.map.qq.com/ws/geocoder/v1/',
      data: {
        location: `${lat},${lng}`,
        key: qqMapKey,
        get_poi: 0
      },
      success(res) {
        if (res.data.status === 0) {
          let address = res.data.result.address;
          if (address.includes('中国')) {
            address = address.replace('中国', '');
          }
          that.setData({ address });
        } else {
          that.setData({ 
            address: `地址解析错误: ${res.data.message || '未知'}`
          });
        }
      },
      fail(err) {
        that.setData({ address: '地址服务不可用' });
      }
    });
  },

  // 手动刷新位置
  onRefreshTap() {
    wx.showLoading({ title: '刷新中...' });
    this.getDeviceLocation();
  },

  // 一键导航
  onNavigateTap() {
    this.setData({ buttonActive: 'navigate' });
    wx.openLocation({
      latitude: this.data.latitude,
      longitude: this.data.longitude,
      name: '盲人当前位置',
      address: this.data.address
    });
  },

  // 路线规划功能
  planRoute() {
    const that = this;
    const { myLocation, latitude, longitude } = this.data;
    
    if (!myLocation) {
      wx.showToast({ title: '请先获取您的位置', icon: 'none' });
      return;
    }
    
    wx.showLoading({ title: '路线规划中...', mask: true });
    
    wx.request({
      url: 'https://apis.map.qq.com/ws/direction/v1/driving/',
      data: {
        from: `${myLocation.latitude},${myLocation.longitude}`,
        to: `${latitude},${longitude}`,
        key: 'MQTBZ-J7PEZ-6J4XR-733ZF-XBOXQ-ILB2Y',
        output: 'json'
      },
      success(res) {
        wx.hideLoading();
        if (res.data.status !== 0) {
          wx.showToast({ title: '路线规划失败: ' + res.data.message, icon: 'none' });
          return;
        }
        
        const result = res.data.result;
        const routes = result.routes;
        if (!routes || routes.length === 0) {
          wx.showToast({ title: '未规划到路线', icon: 'none' });
          return;
        }
        
        const route = routes[0];
        const points = [];
        const routeLine = route.polyline;
        const coords = that.decodePolyline(routeLine);
        
        for (let i = 0; i < coords.length; i++) {
          points.push({
            latitude: coords[i].lat,
            longitude: coords[i].lng
          });
        }
        
        const includePoints = [
          { latitude: myLocation.latitude, longitude: myLocation.longitude },
          { latitude: latitude, longitude: longitude }
        ];
        
        const distanceInKm = (route.distance / 1000).toFixed(1);
        const durationInMinutes = Math.ceil(route.duration / 60);
        
        that.setData({
          routePolyline: [{
            points: points,
            color: '#00B06B',
            width: 6,
            dottedLine: false
          }],
          routeInfo: {
            distance: route.distance,
            duration: route.duration,
            distanceText: distanceInKm + '公里',
            durationText: durationInMinutes + '分钟'
          },
          includePoints: includePoints,
          showRoute: true
        });
      },
      fail(err) {
        wx.hideLoading();
        wx.showToast({ title: '路线请求失败', icon: 'none' });
      }
    });
  },
  
  // 解码腾讯地图的路线折线编码
  decodePolyline(polyline) {
    const points = [];
    let index = 0;
    const len = polyline.length;
    let lat = 0;
    let lng = 0;
    
    while (index < len) {
      let b;
      let shift = 0;
      let result = 0;
      do {
        b = polyline.charCodeAt(index++) - 63;
        result |= (b & 0x1f) << shift;
        shift += 5;
      } while (b >= 0x20);
      const dlat = ((result & 1) ? ~(result >> 1) : (result >> 1));
      lat += dlat;
      
      shift = 0;
      result = 0;
      do {
        b = polyline.charCodeAt(index++) - 63;
        result |= (b & 0x1f) << shift;
        shift += 5;
      } while (b >= 0x20);
      const dlng = ((result & 1) ? ~(result >> 1) : (result >> 1));
      lng += dlng;
      
      points.push({ lat: lat / 1e5, lng: lng / 1e5 });
    }
    return points;
  },

  // 清除路线
  clearRoute() {
    this.setData({
      routePolyline: [],
      routeInfo: null,
      includePoints: [],
      showRoute: false
    });
  },
  
  // 发送紧急报警指令到华为云
  sendAlertCommand() {
    this.setData({ buttonActive: 'alert' });
    const that = this;
    wx.showModal({
      title: '紧急报警',
      content: '确定要发送紧急报警指令给盲人设备吗？',
      confirmText: '发送',
      confirmColor: '#ff0000',
      success(res) {
        if (res.confirm) {
          that.setData({
            isAlerting: true,
            alertStatus: '发送中...'
          });
          
          let token = that.data.token;
          if (!token) {
            token = wx.getStorageSync('huawei_token');
            if (!token) {
              that.setData({
                isAlerting: false,
                alertStatus: '请先获取token'
              });
              wx.showToast({ title: '请先连接华为云', icon: 'none' });
              return;
            }
            that.setData({ token });
          }
          
          wx.request({
            url: 'https://d94db39552.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/2873d883cb114184b3c2d36a76bd4318/devices/6845768532771f177b400a12_147852368/commands',
            data: {
              "service_id": "environment",
              "command_name": "HELP",
              "paras": { "led": 1 }
            },
            method: 'POST',
            header: {
              'content-type': 'application/json',
              'X-Auth-Token': token
            },
            success: function(res) {
              wx.showToast({
                title: '报警指令已发送',
                icon: 'success'
              });
              that.setData({
                alertStatus: '已发送'
              });
              
              setTimeout(() => {
                that.setData({
                  isAlerting: false,
                  alertStatus: '未激活',
                  buttonActive: null
                });
              }, 5000);
            },
            fail: function(err) {
              wx.showToast({
                title: '发送失败',
                icon: 'error'
              });
              that.setData({
                isAlerting: false,
                alertStatus: '发送失败',
                buttonActive: null
              });
            }
          });
        }
      }
    });
  },
 
  // 返回主界面
  backToMain() {
    this.setData({
      showMap: false,
      buttonActive: null
    });
  }
});