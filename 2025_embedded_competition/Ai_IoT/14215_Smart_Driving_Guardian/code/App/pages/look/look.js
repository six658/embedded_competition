Page({
  data: {
    latitude: 0,
    longitude: 0,
    userLatitude: 0,
    userLongitude: 0,
    markers: [],
    scale: 16,
    polyline: [],
    controls: [{
      id: 1,
      iconPath: '/img/navigation.png',
      position: {
        left: 15,
        top: 15,
        width: 40,
        height: 40
      },
      clickable: true
    }],
    timer: null,
    showRoute: false,
    routeInfo: {
      distance: '--',
      time: '--'
    }
  },

  onLoad: function(options) {
    console.log('页面参数:', options);

    // 初始化高德地图
    this.initAMap();
    
  // 从云端获取设备位置
  if (options.latitude && options.longitude) {
    console.log('使用传入的位置参数:', options.latitude, options.longitude);
    this.initMap(
      parseFloat(options.latitude),
      parseFloat(options.longitude)
    );
  } else {
    console.log('从云端获取设备位置');
    this.getDeviceLocation();
  }
    
  // 获取用户位置
  console.log('获取用户位置');
  this.getUserLocation();
  
  // 启动轮询更新
  this.startRealTimeUpdate();
  },

  onUnload: function() {
    if (this.data.timer) {
      clearInterval(this.data.timer);
    }
  },

  // 初始化高德地图
  initAMap: function() {
    if (wx.require) {
      wx.require({
        src: 'https://webapi.amap.com/wx/jssdk?key=f7dada96780539b06bce69ae5f65e6ad',
        success: (module) => {
          this.amap = module;
          console.log('高德地图SDK加载成功');
        },
        fail: (err) => {
          console.error('高德地图SDK加载失败:', err);
        }
      });
    }
  },

  // 启动实时更新
  startRealTimeUpdate: function() {
    if (this.data.timer) {
      clearInterval(this.data.timer);
    }
    
    this.data.timer = setInterval(() => {
      this.getDeviceLocation();
      this.getUserLocation();
    }, 5000);
  },

  // 从云端获取设备位置
  getDeviceLocation: function() {
    const token = wx.getStorageSync('token');
    if (!token) {
      console.error('Token不存在');
      wx.showToast({
        title: '请先获取Token',
        icon: 'none'
      });
      return;
    }
    wx.request({
      url: 'https://c9fe50c2bb.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/c934e889d07e43a0bc98567ec1999844/devices/6810e1fd84adf27cda53c93a_HiSpark/shadow',
      header: {'X-Auth-Token': token},
      success: (res) => {
        console.log('设备位置响应:', res); // 添加日志
        if (res.data && res.data.shadow && res.data.shadow[0] && res.data.shadow[0].reported) {
          const props = res.data.shadow[0].reported.properties;
          console.log('设备属性:', props);
          if (props.Latitude && props.Longitude) {
            this.updateDevicePosition(
              parseFloat(props.Latitude),
              parseFloat(props.Longitude)
            );
          } else {
            console.error('设备位置数据格式错误:', props);
            wx.showToast({
              title: '设备位置数据格式错误',
              icon: 'none'
            });
          }
        }else {
          console.error('影子数据格式错误:', res.data);
        }
      },
      fail: (err) => {
        console.error('获取设备位置失败:', err);
        wx.showToast({
          title: '获取设备位置失败',
          icon: 'none'
        });
      }
    });
  },

  // 初始化地图
  initMap: function(lat, lng) {
    this.setData({
      latitude: lat,
      longitude: lng,
      markers: [{
        id: 1,
        latitude: lat,
        longitude: lng,
        title: '设备位置',
        iconPath: '/img/look1.png',
        width: 30,
        height: 30,
        callout: {
          content: '设备实时位置',
          color: '#ffffff',
          bgColor: '#1a73e8',
          padding: 5,
          borderRadius: 4,
          display: 'ALWAYS'
        }
      }]
    });
  },

  // 更新设备位置
  updateDevicePosition: function(lat, lng) {
    console.log('更新设备位置:', lat, lng);
    const markers = this.data.markers.filter(m => m.id !== 1);
    markers.push({
      id: 1,
      latitude: lat,
      longitude: lng,
      title: '设备位置',
      iconPath: '/img/look1.png',
      width: 30,
      height: 30,
      callout: {
        content: `设备位置\n${new Date().toLocaleTimeString()}`,
        color: '#ffffff',
        bgColor: '#1a73e8'
      }
    });
    
    this.setData({
      latitude: lat,
      longitude: lng,
      markers: markers
    });
    
    // 如果有用户位置，则计算路线
    if (this.data.userLatitude && this.data.userLongitude) {
      this.calculateRoute(this.data.userLatitude, this.data.userLongitude, lat, lng);
    }
  },

  // 获取用户位置
  getUserLocation: function() {
    wx.getLocation({
      type: 'gcj02',
      success: (res) => {
        console.log('用户位置获取成功:', res);
        this.setData({
          userLatitude: res.latitude,
          userLongitude: res.longitude
        });
        
        // 更新用户位置标记
        const markers = this.data.markers.filter(m => m.id !== 2);
        markers.push({
          id: 2,
          latitude: res.latitude,
          longitude: res.longitude,
          title: '我的位置',
          iconPath: '/img/user.png',
          width: 30,
          height: 30,
          callout: {
            content: '我的位置',
            color: '#ffffff',
            bgColor: '#4CAF50'
          }
        });
        
        this.setData({ 
          markers: markers,
          userLatitude: res.latitude,
          userLongitude: res.longitude
        });
        
        // 如果有设备位置，则计算路线
        if (this.data.latitude && this.data.longitude) {
          this.calculateRoute(res.latitude, res.longitude, this.data.latitude, this.data.longitude);
        }
      },
      fail: (err) => {
        console.error('获取用户位置失败:', err);
        wx.showToast({
          title: '获取位置失败，请检查权限设置',
          icon: 'none'
        });
        
        // 引导用户打开位置权限
        wx.openSetting({
          success: (res) => {
            if (res.authSetting['scope.userLocation']) {
              this.getUserLocation();
            }
          }
        });
      }
    });
  },

  // 计算路线
  calculateRoute: function(startLat, startLng, endLat, endLng) {
    if (!this.amap) return;
    
    const driving = new this.amap.Driving({
      policy: this.amap.DrivingPolicy.LEAST_TIME,
      map: this.amap.Map.getMap('deviceMap')
    });
    
    driving.search(
      [startLng, startLat],
      [endLng, endLat],
      (status, result) => {
        if (status === 'complete') {
          this.drawRoute(result);
        } else {
          console.error('路线规划失败:', result);
        }
      }
    );
  },

  // 绘制路线
  drawRoute: function(routeResult) {
    if (!routeResult.routes || routeResult.routes.length === 0) return;
    
    const route = routeResult.routes[0];
    
    // 更新路线信息
    this.setData({
      routeInfo: {
        distance: (route.distance / 1000).toFixed(1) + '公里',
        time: Math.ceil(route.time / 60) + '分钟'
      },
      showRoute: true
    });
    
    // 转换路线坐标格式
    const points = route.steps.reduce((acc, step) => {
      return acc.concat(step.path.map(p => ({
        latitude: p.lat,
        longitude: p.lng
      })));
    }, []);
    
    this.setData({
      polyline: [{
        points: points,
        color: '#1296db',
        width: 6,
        dottedLine: false
      }]
    });
    
    // 调整地图视野显示完整路线
    this.mapCtx = wx.createMapContext('deviceMap');
    this.mapCtx.includePoints({
      points: points,
      padding: [50, 50, 50, 50]
    });
  },

  // 地图控件点击事件 - 导航按钮
  onControlTap: function() {
    if (!this.data.userLatitude || !this.data.userLongitude) {
      wx.showToast({
        title: '正在获取您的位置...',
        icon: 'none'
      });
      this.getUserLocation();
      return;
    }
    
    if (!this.data.latitude || !this.data.longitude) {
      wx.showToast({
        title: '正在获取设备位置...',
        icon: 'none'
      });
      this.getDeviceLocation();
      return;
    }
    
    // 计算并显示路线
    this.calculateRoute(
      this.data.userLatitude, 
      this.data.userLongitude, 
      this.data.latitude, 
      this.data.longitude
    );
    
    wx.showToast({
      title: '已规划导航路线',
      icon: 'success'
    });
  },
  
  // 刷新位置
  refreshLocation: function() {
    wx.showLoading({
      title: '刷新中...',
    });
    this.getUserLocation();
    this.getDeviceLocation();
    setTimeout(() => {
      wx.hideLoading();
    }, 2000);
  },
  
  // 切换路线显示
  toggleRoute: function() {
    this.setData({
      showRoute: !this.data.showRoute,
      polyline: this.data.showRoute ? [] : this.data.polyline
    });
  }
});