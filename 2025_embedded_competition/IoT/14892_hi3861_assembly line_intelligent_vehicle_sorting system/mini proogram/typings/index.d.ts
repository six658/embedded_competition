/// <reference path="./types/index.d.ts" />

interface IAppOption {
  globalData: {
    userInfo?: WechatMiniprogram.UserInfo,
    // 设备运行状态
    isRunning: boolean,
    currentSpeed: number,
    speedText: string,
    
    // 分拣计数数据
    sortingCounts: {
      position1: number,
      position2: number,
      position3: number
    },
    
    // WebSocket连接状态
    socketConnected: boolean,
    serverUrl: string,
    
    // 舵机调试数据
    servoValues: number[],
    
    // 调试信息
    debugMessages: Array<{
      time: string,
      message: string
    }>
  },
  // WebSocket管理器实例
  websocketManager?: any,
  userInfoReadyCallback?: WechatMiniprogram.GetUserInfoSuccessCallback,
  initWebSocket?: () => void,
  handleSocketMessage?: (data: any) => void,
  notifyPagesUpdate?: (type: string, data: any) => void,
  sendCommand?: (command: any) => void,
  getSpeedText?: (speed: number) => string,
  reconnectWebSocket?: () => void,
  getConnectionStatus?: () => boolean
}