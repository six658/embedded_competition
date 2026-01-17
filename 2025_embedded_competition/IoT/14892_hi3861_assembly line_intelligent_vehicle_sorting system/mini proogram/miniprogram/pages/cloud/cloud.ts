// pages/cloud/cloud.ts
import { UDP_CONFIG } from '../../config/index'
import UDPManager from '../../utils/udp-manager'

interface CloudPageData {
  udpConnected: boolean
  isRunning: boolean
  speedText: string
  deviceIP: string
  devicePort: number
  sortingCounts: {
    position1: number
    position2: number
    position3: number
  }
}

Page({
  data: {
    udpConnected: false,
    isRunning: false,
    speedText: '停止',
    deviceIP: UDP_CONFIG.DEFAULT_IP,
    devicePort: UDP_CONFIG.DEFAULT_PORT,
    sortingCounts: {
      position1: 0,
      position2: 0,
      position3: 0
    }
  } as CloudPageData,

  udpManager: null as UDPManager | null,

  onLoad() {
    const app = getApp()
    this.udpManager = app.globalData.udpManager
    this.updateDataFromGlobal()
  },

  onShow() {
    this.updateDataFromGlobal()
  },

  /**
   * 从全局数据更新页面数据
   */
  updateDataFromGlobal() {
    const app = getApp()
    this.setData({
      udpConnected: app.globalData.udpConnected,
      isRunning: app.globalData.isRunning || false,
      speedText: app.globalData.speedText || '停止',
      deviceIP: app.globalData.udpManager?.boardIP || UDP_CONFIG.DEFAULT_IP,
      devicePort: app.globalData.udpManager?.boardPort || UDP_CONFIG.DEFAULT_PORT,
      sortingCounts: app.globalData.sortingCounts || {
        position1: 0,
        position2: 0,
        position3: 0
      }
    })
  },

  /**
   * 刷新分拣统计
   */
  async onRefreshCounts() {
    const app = getApp()
    
    if (!app.globalData.udpManager || !app.globalData.udpConnected) {
      wx.showToast({
        title: '请先连接通信机',
        icon: 'error'
      })
      return
    }

    try {
      await app.globalData.udpManager.sendRawCommand('_refresh')
      
      // 指令发送成功后立即显示成功提示
      wx.showToast({
        title: '刷新成功',
        icon: 'success'
      })
    } catch (error) {
      wx.showToast({
        title: '刷新失败',
        icon: 'error'
      })
    }
  },

  /**
   * 连接设备
   */
  async onConnectDevice() {
    const app = getApp()
    await app.connectToCommModule()
  },
  
  /**
   * 断开连接
   */
  onDisconnectDevice() {
    const app = getApp()
    app.disconnectCommModule()
  },

  /**
   * 全局数据更新回调
   */
  onGlobalDataUpdate(type: string, data: any) {
    const app = getApp()
    
    switch (type) {
      case 'udp_status':
        this.setData({ 
          udpConnected: data.connected,
          deviceIP: app.globalData.udpManager?.boardIP || UDP_CONFIG.DEFAULT_IP,
          devicePort: app.globalData.udpManager?.boardPort || UDP_CONFIG.DEFAULT_PORT
        })
        break;
      case 'device_status':
        this.setData({
          isRunning: data.isRunning,
          speedText: data.speedText
        })
        break;
      case 'sorting_counts':
        this.setData({ 
          sortingCounts: data 
        })
        break;
    }
  }
})
