// pages/camera/camera.js

// 配置服务器地址和端口
const SERVER_IP = "192.168.43.64"; // 电脑的局域网IP地址
const SERVER_PORT = 5000;          // Python服务器监听的端口

Page({
  data: {
    snapshotUrl: null,
    loading: false,
    timestamp: null,
    serverAddress: `http://${SERVER_IP}:${SERVER_PORT}`,
    detectionStatus: "检测状态获取中...",
    analysisResult: null,
    analysisLoading: false,
    analysisTimer: null,
    analysisProgress: 0,
    maxPollCount: 20,
    pollCount: 0,
    analysisTimeout: false,
    analysisError: false,
    currentAnalysisId: 0, // 当前分析ID
    analysisStatus: "未开始" // 分析状态：未开始、处理中、已完成、已超时、错误
  },

  onLoad() {
    this.checkServerStatus();
    this.startStatusPolling();
  },

  onUnload() {
    if (this.statusTimer) {
      clearInterval(this.statusTimer);
    }
    this.stopAnalysisPolling();
  },

  stopAnalysisPolling() {
    if (this.data.analysisTimer) {
      clearInterval(this.data.analysisTimer);
      this.setData({ 
        analysisTimer: null,
        analysisStatus: "已停止"
      });
    }
  },

  startStatusPolling() {
    this.statusTimer = setInterval(() => {
      this.getDetectionStatus();
    }, 1000);
  },

  getDetectionStatus() {
    wx.request({
      url: `http://${SERVER_IP}:${SERVER_PORT}/status`,
      method: 'GET',
      success: (res) => {
        if (res.data && res.data.vehicle_status) {
          this.setData({
            detectionStatus: res.data.vehicle_status
          });
        }
      },
      fail: (err) => {
        console.error('状态获取失败:', err);
        this.setData({
          detectionStatus: "状态获取失败"
        });
      }
    });
  },

  checkServerStatus() {
    wx.request({
      url: `http://${SERVER_IP}:${SERVER_PORT}/status`,
      method: 'GET',
      success: (res) => {
        if (res.data.status === 'running') {
          console.log('服务器状态正常:', res.data);
        } else {
          wx.showToast({
            title: '服务器连接异常',
            icon: 'error'
          });
        }
      },
      fail: (err) => {
        console.error('服务器连接失败:', err);
        wx.showToast({
          title: '无法连接服务器',
          icon: 'error',
          duration: 3000
        });
      }
    });
  },

  takeSnapshot() {
    // 生成新的分析ID
    const newAnalysisId = Date.now();
    
    // 重置所有状态
    this.setData({ 
      currentAnalysisId: newAnalysisId,
      analysisResult: null,
      analysisLoading: true,
      analysisProgress: 0,
      pollCount: 0,
      analysisTimeout: false,
      analysisError: false,
      analysisStatus: "处理中",
      loading: true,
      snapshotUrl: null,
      timestamp: null,
    });
    
    console.log(`开始新的拍照请求，分析ID: ${newAnalysisId}`);
    
    // 发送截图请求
    wx.request({
      url: `http://${SERVER_IP}:${SERVER_PORT}/snapshot`,
      method: 'GET',
      success: (res) => {
        if (res.data && res.data.status === 'success') {
          console.log(`拍照成功，服务器分析ID: ${res.data.analysis_id}`);
          
          this.setData({
            snapshotUrl: res.data.image,
            timestamp: this.formatTimestamp(res.data.timestamp),
            loading: false,
            currentAnalysisId: res.data.analysis_id // 使用服务器分配的ID
          });
          
          // 开始轮询分析结果
          this.startAnalysisPolling();
        } else {
          this.handleError(res.data?.message || '截图失败');
          this.setData({ 
            analysisLoading: false,
            analysisError: true,
            analysisStatus: "错误: " + (res.data?.message || '图片获取失败')
          });
        }
      },
      fail: (err) => {
        this.handleError('网络请求失败');
        this.setData({ 
          analysisLoading: false,
          analysisError: true,
          analysisStatus: "错误: 网络请求失败"
        });
      }
    });
  },

  startAnalysisPolling() {
    // 停止之前的轮询
    this.stopAnalysisPolling();
    
    // 创建新的轮询定时器
    const timer = setInterval(() => {
      let progress = this.data.analysisProgress + 5;
      let pollCount = this.data.pollCount + 1;
      
      // 更新进度和轮询计数
      if (progress > 95) progress = 95;
      
      this.setData({ 
        analysisProgress: progress,
        pollCount: pollCount,
        analysisStatus: `分析中... (${progress}%)`
      });
      
      // 检查是否超时
      if (pollCount >= this.data.maxPollCount) {
        this.stopAnalysisPolling();
        this.setData({
          analysisResult: null,
          analysisLoading: false,
          analysisTimeout: true,
          analysisError: true,
          analysisStatus: "超时: 分析未完成"
        });
        wx.showToast({
          title: '分析超时，请重新拍照',
          icon: 'none'
        });
        return;
      }
      
      // 获取分析结果
      this.getAnalysisResult();
    }, 1000);
    
    this.setData({ 
      analysisTimer: timer,
      analysisStatus: "开始轮询分析结果"
    });
  },

  getAnalysisResult() {
    const currentId = this.data.currentAnalysisId;
    console.log(`查询分析结果 (ID: ${currentId})`);
    
    wx.request({
      url: `http://${SERVER_IP}:${SERVER_PORT}/last_analysis`,
      method: 'GET',
      data: {
        id: currentId  // 携带当前分析ID
      },
      success: (res) => {
        if (res.data && res.data.status === 'success' && res.data.analysis) {
          // 成功获取分析结果
          this.stopAnalysisPolling();
          
          const analysis = res.data.analysis;
          let analysisText = analysis.analysis;
          
          // 处理可能的数据格式
          if (typeof analysisText === 'object') {
            // 尝试提取文本内容
            if (analysisText.text) {
              analysisText = analysisText.text;
            } else if (Array.isArray(analysisText) && analysisText.length > 0 && analysisText[0].text) {
              analysisText = analysisText[0].text;
            } else {
              analysisText = JSON.stringify(analysisText);
            }
          }
          
          // 检查分析结果是否有效
          const isValidAnalysis = analysisText && analysisText.trim().length > 10;
          
          if (isValidAnalysis) {
            // 有效分析结果
            analysis.analysis = analysisText;
            
            // 处理多车角度显示
            if (analysis.vehicles && analysis.vehicles.length > 0) {
              // 为每辆车添加格式化后的角度
              analysis.vehicles.forEach(vehicle => {
                vehicle.formattedAngle = parseFloat(vehicle.angle).toFixed(1) + '°';
                vehicle.statusClass = vehicle.is_proper ? 'proper' : 'improper';
              });
            }
            
            this.setData({
              analysisResult: analysis,
              analysisLoading: false,
              analysisProgress: 100,
              analysisStatus: "分析完成"
            });
            
            // 显示成功通知
            wx.showToast({
              title: '分析完成',
              icon: 'success',
              duration: 2000
            });
            
            // 1秒后重置进度条
            setTimeout(() => {
              this.setData({ analysisProgress: 0 });
            }, 1000);
          } else {
            // 无效分析结果
            this.setData({
              analysisResult: null,
              analysisError: true,
              analysisLoading: false,
              analysisStatus: "错误: 无效分析结果"
            });
            wx.showToast({
              title: '分析失败，请重新拍照',
              icon: 'none'
            });
          }
        } else if (res.data && res.data.status === 'pending') {
          // 分析结果尚未生成，继续轮询
          console.log(`分析结果尚未生成 (ID: ${currentId})，继续轮询...`);
          this.setData({
            analysisStatus: `等待分析结果 (${this.data.analysisProgress}%)`
          });
        } else {
          // 未获取到有效分析结果
          this.setData({
            analysisResult: null,
            analysisError: true,
            analysisLoading: false,
            analysisStatus: "错误: 未获取到结果"
          });
        }
      },
      fail: (err) => {
        // 获取分析结果失败
        console.error('获取分析结果失败:', err);
        this.setData({
          analysisStatus: "错误: 请求失败"
        });
      }
    });
  },


  // 重新拍照方法
  retryPhoto() {
    // 重置所有状态
    this.setData({ 
      analysisError: false,
      analysisTimeout: false,
      analysisResult: null,
      analysisLoading: false,
      analysisProgress: 0,
      pollCount: 0,
      analysisStatus: "未开始",
      snapshotUrl: null,
      timestamp: null
    });
  },

  onImageLoad(e) {
    console.log('图片加载完成', e.detail);
  },

  formatTimestamp(ts) {
    if (!ts) return '';
    
    // 格式: YYYYMMDD_HHMMSS_fff
    const year = ts.substring(0, 4);
    const month = ts.substring(4, 6);
    const day = ts.substring(6, 8);
    const hour = ts.substring(9, 11);
    const minute = ts.substring(11, 13);
    const second = ts.substring(13, 15);
    const millis = ts.substring(16, 19);
    
    return `${year}/${month}/${day} ${hour}:${minute}:${second}.${millis}`;
  },

  handleError(msg) {
    this.setData({ 
      loading: false,
      analysisLoading: false,
      analysisStatus: "错误: " + msg
    });
    
    wx.showToast({
      title: msg,
      icon: 'none',
      duration: 3000
    });
  },
  
  // 复制分析结果
  copyAnalysis() {
    if (this.data.analysisResult) {
      wx.setClipboardData({
        data: this.data.analysisResult.analysis,
        success: () => {
          wx.showToast({
            title: '分析结果已复制',
            icon: 'success'
          });
        }
      });
    }
  },
  
  // 查看原始图片
  previewImage() {
    if (this.data.snapshotUrl) {
      wx.previewImage({
        urls: [this.data.snapshotUrl],
        current: this.data.snapshotUrl
      });
    }
  }
});