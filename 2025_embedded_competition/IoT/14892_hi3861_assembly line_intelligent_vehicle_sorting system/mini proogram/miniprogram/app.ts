// app.ts

/**
 * 定义App的全局类型，包括globalData和自定义方法
 */
interface IAppOption {
  globalData: {
    isRunning: boolean
    currentSpeed: number
    speedText: string
    sortingCounts: {
      position1: number
      position2: number
      position3: number
    }
    servoValues: number[]
    servoPwmInfo: {
      id: number
      name: string
      pwm: number
    }[]
    debugMessages: any[]
    udpConnected: boolean
    userInfo?: WechatMiniprogram.UserInfo
    udpSocket: WechatMiniprogram.UDPSocket | null
    udpManager: UDPManager | null
    heartbeatFailCount: number
    lastPageName: string
    reconnectAttempts: number
    maxReconnectAttempts: number
    isConnecting: boolean
    lastCommandResponse: string
    lastCommandTimestamp: number
  }
  updateCallbacks?: Map<any, any>
  notifyPagesUpdate: (type: string, data: any) => void
  getSpeedText: (speed: number) => string
  initUDPSocket: () => void
  connectToCommModule: () => Promise<boolean>
  disconnectCommModule: () => void
  handleUDPMessage: (result: any) => void
  tryRestoreConnection: () => void
  attemptReconnect: () => void
}

import { getSpeedText } from './utils/util'
import UDPManager from './utils/udp-manager'
import { UDP_CONFIG } from './config/index'

App<IAppOption>({
  globalData: {
    // 设备运行状态
    isRunning: false,
    currentSpeed: 0, // 0-停止, 1-慢速, 2-中速, 3-高速
    speedText: '停止',
    
    // 分拣计数数据
    sortingCounts: {
      position1: 0,
      position2: 0,
      position3: 0
    },
    
    // 舵机调试数据
    servoValues: [50, 50, 50, 50], // 四个舵机的滑块值，范围0-100
    
    // 舵机PWM信息
    servoPwmInfo: [
      { id: 0, name: '舵机1', pwm: 1500 },
      { id: 1, name: '舵机2', pwm: 1500 },
      { id: 2, name: '舵机3', pwm: 1500 },
      { id: 3, name: '舵机4', pwm: 1500 }
    ],
    
    // 调试信息
    debugMessages: [],

    // UDP连接状态
    udpConnected: false,
    udpSocket: null,
    udpManager: null,
    heartbeatFailCount: 0,
    lastPageName: '',
    reconnectAttempts: 0,
    maxReconnectAttempts: 3,
    isConnecting: false,
    // 添加最后一次命令响应存储
    lastCommandResponse: '',
    lastCommandTimestamp: 0
  },
  
  // 页面更新通知队列
  updateCallbacks: new Map(),

  onLaunch() {
    console.log('智慧物流控制系统启动');
    console.log('通信模式：UDP直连通信机');
    
    // 初始化UDP管理器
    if (!this.globalData.udpManager) {
      this.globalData.udpManager = new UDPManager(this);
    }
    
    // 初始化UDP Socket
    this.initUDPSocket();
    
    // 检查设备信息
    const systemInfo = wx.getSystemInfoSync();
    console.log('设备信息:', systemInfo);
    
    // 尝试恢复上次的连接
    this.tryRestoreConnection();
  },
  
  /**
   * 初始化UDP Socket
   */
  initUDPSocket() {
    try {
      // 如果已存在，先关闭
      if (this.globalData.udpSocket) {
        try {
          this.globalData.udpSocket.close();
          this.globalData.udpSocket = null;
        } catch (e) {
          console.warn('关闭已有UDP Socket失败:', e);
        }
      }
      
      // 创建新的Socket
      const udpSocket = wx.createUDPSocket();
      this.globalData.udpSocket = udpSocket;
      
      // 绑定本地端口（随机端口）
      try {
        const localPort = udpSocket.bind();
        console.log('UDP Socket绑定到本地端口:', localPort);
      } catch (bindErr) {
        console.error('UDP Socket绑定失败:', bindErr);
        // 即使绑定失败也继续使用，某些环境下可能不需要明确绑定
      }
      
      // 监听UDP消息
      udpSocket.onMessage((result) => {
        this.handleUDPMessage(result);
      });
      
      // 添加错误处理
      udpSocket.onError((error) => {
        console.error('UDP Socket错误:', error);
        
        // 尝试重新创建
        setTimeout(() => {
          this.initUDPSocket();
        }, 1000);
      });
      
      console.log('UDP Socket已初始化');
    } catch (error) {
      console.error('UDP Socket初始化失败:', error);
      wx.showToast({
        title: 'UDP初始化失败',
        icon: 'error'
      });
    }
  },
  
  /**
   * 处理UDP消息
   */
  handleUDPMessage(result: any) {
    try {
      const message = String.fromCharCode(...new Uint8Array(result.message));
      console.log('收到UDP消息:', message, '来自:', result.remoteInfo);
      
      // 保存最后一次服务器响应
      this.globalData.lastCommandResponse = message;
      this.globalData.lastCommandTimestamp = Date.now();
      
      // 记录错误响应
      if (message.startsWith('ERROR:')) {
        console.error('服务器返回错误:', message);
      } 
      // 记录成功响应
      else if (message.startsWith('SUCCESS:')) {
        console.log('服务器操作成功:', message);
      }
      
      // 解析消息并更新界面
      if (message.startsWith('STATUS:')) {
        const parts = message.replace('STATUS:', '').split(',');
        const isRunning = parts[0] === '1';
        const speed = parseInt(parts[1]);
        
        // 更新全局数据
        this.globalData.isRunning = isRunning;
        this.globalData.currentSpeed = speed;
        this.globalData.speedText = this.getSpeedText(speed);
        
        // 通知所有页面更新
        this.notifyPagesUpdate('device_status', {
          isRunning,
          speedText: this.globalData.speedText
        });
      } else if (message.startsWith('SORT:')) {
        const parts = message.replace('SORT:', '').split(',');
        this.globalData.sortingCounts = {
          position1: parseInt(parts[0]) || 0,
          position2: parseInt(parts[1]) || 0,
          position3: parseInt(parts[2]) || 0
        };
        
        // 通知所有页面更新
        this.notifyPagesUpdate('sorting_counts', this.globalData.sortingCounts);
      } else if (message.startsWith('PWM:')) {
        const parts = message.replace('PWM:', '').split(',');
        
        // 更新舵机PWM信息
        const servoPwmInfo = this.globalData.servoPwmInfo.map((item, index) => {
          if (index < parts.length) {
            return { 
              ...item, 
              pwm: parseInt(parts[index]) || item.pwm
            };
          }
          return item;
        });
        
        this.globalData.servoPwmInfo = servoPwmInfo;
        
        // 通知所有页面更新
        this.notifyPagesUpdate('servo_pwm', { servoList: servoPwmInfo });
      } else if (message === 'CONNECT_OK' || message === 'COMM_CONNECTED') {
        // 接收到连接确认响应
        this.globalData.udpConnected = true;
        this.globalData.isConnecting = false;
        
        // 重置重连尝试次数
        this.globalData.reconnectAttempts = 0;
        
        // 确保UDPManager也更新连接状态
        if (this.globalData.udpManager) {
          this.globalData.udpManager.setConnected(true);
        }
        
        console.log('通信机连接确认');
        
        // 通知所有页面更新连接状态
        this.notifyPagesUpdate('udp_status', { connected: true });
        
        // 连接成功后隐藏加载提示
        try {
          wx.hideLoading();
        } catch (e) {
          console.warn('隐藏loading失败:', e);
        }
        
        // 显示连接成功的提示
        wx.showToast({
          title: '连接成功',
          icon: 'success',
          duration: 1500
        });
        
        // 发送一次状态查询
        setTimeout(() => {
          if (this.globalData.udpManager && this.globalData.udpConnected) {
            this.globalData.udpManager.queryStatus()
              .catch(e => {
                console.warn('状态查询失败', e);
                this.attemptReconnect();
              });
            this.globalData.udpManager.queryCounts()
              .catch(e => console.warn('计数查询失败', e));
          }
        }, 300);
      } else if (message === 'HEARTBEAT_OK') {
        // 心跳响应，确认连接状态
        this.globalData.udpConnected = true;
        
        // 重置心跳失败计数
        this.globalData.heartbeatFailCount = 0;
        
        // 确保UDPManager也更新连接状态
        if (this.globalData.udpManager && !this.globalData.udpManager.getConnectionStatus()) {
          this.globalData.udpManager.setConnected(true);
          // 通知所有页面更新连接状态
          this.notifyPagesUpdate('udp_status', { connected: true });
        }
      }
    } catch (error) {
      console.error('解析UDP消息失败:', error);
    }
  },
  
  /**
   * 尝试恢复上次的连接
   */
  async tryRestoreConnection() {
    // 检查是否有上次连接的记录
    const lastConnection = wx.getStorageSync('last_connection');
    
    if (lastConnection && lastConnection.ip && lastConnection.port) {
      // 检查上次连接时间是否在24小时内
      const now = Date.now();
      const lastTime = lastConnection.timestamp || 0;
      const hoursDiff = (now - lastTime) / (1000 * 60 * 60);
      
      // 如果上次连接在24小时内，尝试自动重连
      if (hoursDiff < 24) {
        console.log(`尝试自动连接到上次的通信机 (${lastConnection.ip}:${lastConnection.port})`);
        
        // 延迟一点执行，确保应用完全启动
        setTimeout(() => {
          wx.showModal({
            title: '自动连接',
            content: `是否连接到上次的通信机 (${lastConnection.ip}:${lastConnection.port})?`,
            success: (res) => {
              if (res.confirm) {
                this.connectToCommModule();
              }
            }
          });
        }, 1000);
      }
    }
  },
  
  /**
   * 尝试重新连接
   */
  attemptReconnect() {
    // 如果已经在连接中，不要重复尝试
    if (this.globalData.isConnecting) {
      console.log('已有连接请求正在进行中，跳过重连');
      return;
    }
    
    if (this.globalData.reconnectAttempts < this.globalData.maxReconnectAttempts) {
      this.globalData.reconnectAttempts++;
      this.globalData.isConnecting = true;
      
      console.log(`尝试重新连接 (${this.globalData.reconnectAttempts}/${this.globalData.maxReconnectAttempts})...`);
      
      // 短暂延迟后尝试重新连接
      setTimeout(() => {
        if (this.globalData.udpManager) {
          this.globalData.udpManager.reconnect()
            .then(() => {
              console.log('重新连接成功');
              // 连接成功后会在handleUDPMessage中收到CONNECT_OK消息，并更新状态
            })
            .catch(err => {
              console.error('重新连接失败:', err);
              this.globalData.isConnecting = false;
              
              if (this.globalData.reconnectAttempts >= this.globalData.maxReconnectAttempts) {
                // 确保隐藏loading
                try {
                  wx.hideLoading();
                } catch (e) {
                  console.warn('隐藏loading失败:', e);
                }
                
                wx.showToast({
                  title: '连接失败',
                  icon: 'error'
                });
                
                // 更新连接状态
                this.globalData.udpConnected = false;
                this.notifyPagesUpdate('udp_status', { connected: false });
              } else {
                // 如果还有重试次数，继续尝试
                setTimeout(() => {
                  this.attemptReconnect();
                }, UDP_CONFIG.RECONNECT_DELAY);
              }
            });
        }
      }, UDP_CONFIG.RECONNECT_DELAY);
    } else {
      // 超过最大重试次数，通知用户
      console.warn('超过最大重试次数，放弃连接');
      this.globalData.udpConnected = false;
      this.globalData.isConnecting = false;
      this.notifyPagesUpdate('udp_status', { connected: false });
      
      // 确保隐藏loading
      try {
        wx.hideLoading();
      } catch (e) {
        console.warn('隐藏loading失败:', e);
      }
      
      wx.showToast({
        title: '连接失败',
        icon: 'error'
      });
    }
  },
  
  /**
   * 连接到通信机
   */
  async connectToCommModule(): Promise<boolean> {
    // 如果已经在连接中，不要重复尝试
    if (this.globalData.isConnecting) {
      console.log('已有连接请求正在进行中，跳过连接');
      return false;
    }
    
    if (!this.globalData.udpManager) {
      console.error('UDP管理器未初始化');
      wx.showToast({
        title: 'UDP管理器未初始化',
        icon: 'error'
      });
      return false;
    }

    // 标记为正在连接
    this.globalData.isConnecting = true;
    
    // 重置重连尝试次数
    this.globalData.reconnectAttempts = 0;
    
    // 创建连接加载对话框的超时ID
    let loadingTimeoutId: number | null = null;
    
    try {
      // 显示加载提示
      try {
        wx.hideLoading();  // 先隐藏可能存在的loading
      } catch (e) {}
      
      wx.showLoading({ 
        title: '连接通信机...',
        mask: true 
      });
      
      // 确保UDP Socket已初始化
      if (!this.globalData.udpSocket) {
        console.log('UDP Socket未初始化，正在重新创建...');
        this.initUDPSocket();
      }
      
      // 获取连接信息 - 优先使用UI输入的值，其次是上次连接记录，最后是默认值
      let ip: string
      let port: number
      
      // 尝试获取上次连接信息
      const lastConnection = wx.getStorageSync('last_connection') || {};
      
      // 尝试从页面数据获取
      const pages = getCurrentPages()
      const currentPage = pages[pages.length - 1]
      if (currentPage && currentPage.data && currentPage.data.deviceIP) {
        ip = currentPage.data.deviceIP
        port = currentPage.data.devicePort || UDP_CONFIG.DEFAULT_PORT
        console.log('从页面获取连接信息:', ip, port)
      } else if (lastConnection.ip && lastConnection.port) {
        ip = lastConnection.ip
        port = lastConnection.port
        console.log('从上次记录获取连接信息:', ip, port)
      } else {
        ip = UDP_CONFIG.DEFAULT_IP
        port = UDP_CONFIG.DEFAULT_PORT
        console.log('使用默认连接信息:', ip, port)
      }
      
      console.log(`尝试连接到通信机 ${ip}:${port}`);
      
      // 重置连接状态
      this.globalData.udpConnected = false;
      if (this.globalData.udpManager) {
        this.globalData.udpManager.setConnected(false);
      }
      
      // 通知页面更新连接状态
      this.notifyPagesUpdate('udp_status', { connected: false });
      
      // 设置超时，确保即使没有收到响应也会隐藏loading
      loadingTimeoutId = setTimeout(() => {
        if (this.globalData.isConnecting) {
          try {
            wx.hideLoading();
          } catch (e) {}
          loadingTimeoutId = null;
        }
      }, UDP_CONFIG.CONNECTION_TIMEOUT + 2000);
      
      // 进行连接
      await this.globalData.udpManager.connect(ip, port);
      
      // 注意：连接状态在接收到CONNECT_OK消息后在handleUDPMessage中更新
      
      return true;
    } catch (error) {
      console.error('连接失败:', error);
      
      // 标记连接结束
      this.globalData.isConnecting = false;
      
      // 隐藏加载提示并显示错误
      try {
        wx.hideLoading();
      } catch (e) {}
      
      wx.showToast({
        title: '连接失败',
        icon: 'error'
      });
      
      // 更新连接状态
      this.globalData.udpConnected = false;
      if (this.globalData.udpManager) {
        this.globalData.udpManager.setConnected(false);
      }
      
      // 通知页面更新连接状态
      this.notifyPagesUpdate('udp_status', { connected: false });
      
      return false;
    } finally {
      // 清除loading超时
      if (loadingTimeoutId !== null) {
        clearTimeout(loadingTimeoutId);
        
        // 确保loading被隐藏
        try {
          wx.hideLoading();
        } catch (e) {}
      }
    }
  },
  
  /**
   * 断开通信机连接
   */
  disconnectCommModule() {
    // 标记连接结束
    this.globalData.isConnecting = false;
    
    if (this.globalData.udpManager) {
      const connectionInfo = this.globalData.udpManager.disconnect();
      
      // 存储上次连接的信息
      if (connectionInfo && connectionInfo.savedIP && connectionInfo.savedPort) {
        wx.setStorageSync('last_connection', {
          ip: connectionInfo.savedIP,
          port: connectionInfo.savedPort,
          timestamp: Date.now()
        });
      }
    }
    
    // 更新全局状态
    this.globalData.udpConnected = false;
    this.globalData.isRunning = false;
    this.globalData.speedText = '停止';
    
    // 通知所有页面更新连接状态
    this.notifyPagesUpdate('udp_status', { connected: false });
    this.notifyPagesUpdate('device_status', { 
      isRunning: false,
      speedText: '停止'
    });
    
    wx.showToast({
      title: '已断开连接',
      icon: 'success'
    });
  },

  // 通知页面更新数据
  notifyPagesUpdate(type: string, data: any) {
    const pages = getCurrentPages()
    pages.forEach(page => {
      if (page.onGlobalDataUpdate && typeof page.onGlobalDataUpdate === 'function') {
        page.onGlobalDataUpdate(type, data)
      }
    })
  },

  // 获取速度文本
  getSpeedText(speed: number): string {
    return getSpeedText(speed)
  },
})
