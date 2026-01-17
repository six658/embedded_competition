<template>
  <view class="container">
    <!-- 数据监控界面 -->
    <view v-if="currentTab === 'monitor'" class="monitor-view">
      <view class="title">智能家居监控中心</view>
      <view class="connection-status" :class="connectionStatus">
        {{ connectionStatusText }}
        <text v-if="connectionStatus === 'connected'" class="connection-latency">{{ latency }}ms</text>
      </view>
      <view class="loading" v-if="isLoading">加载中...</view>
      <view class="data-container" v-else>
        <view class="data-grid">
          <view class="data-card">
            <text class="data-icon">🌡️</text>
            <text class="data-label">温度</text>
            <text class="data-value">{{ temperature }}°C</text>
          </view>
          <view class="data-card">
            <text class="data-icon">💧</text>
            <text class="data-label">湿度</text>
            <text class="data-value">{{ humidity }}%</text>
          </view>
          <view class="data-card">
            <text class="data-icon">🔆</text>
            <text class="data-label">光照</text>
            <text class="data-value">{{ light }}lux</text>
          </view>
          <view class="data-card">
            <text class="data-icon">👤</text>
            <text class="data-label">人员身份</text>
            <text class="data-value">{{ cy || '未知' }}</text>
          </view>
        </view>
       
        <view class="update-time">最后更新: {{ updateTime }}</view>
        <button class="refresh-btn" @click="manualRefresh" :disabled="isRefreshing">
          {{ isRefreshing ? '刷新中...' : '手动刷新' }}
        </button>
      </view>
    </view>
    
    <!-- 设备控制界面 -->
    <view v-if="currentTab === 'control'" class="control-view">
      <view class="title">设备控制中心</view>
      <view class="connection-status" :class="connectionStatus">
        {{ connectionStatusText }}
      </view>
      
      <!-- 客厅设备区域 -->
      <view class="control-section">
        <view class="section-title">客厅设备</view>
        <view class="control-grid">
          <!-- 空调控制 -->
          <view class="control-card">
            <text class="control-icon">❄️</text>
            <text class="control-label">空调</text>
            <view class="temp-control">
              <button class="temp-btn" @click="decreasekongtTemp">-</button>
              <text class="temp-value">{{ kongtTemp }}°C</text>
              <button class="temp-btn" @click="increasekongtTemp">+</button>
            </view>
            <view class="control-buttons">
              <button class="btn-on" :class="{'active': kongtvalue === '开启'}" :disabled="deviceLoading.kongt" @click="sendkongtCommand('ON')">开启</button>
              <button class="btn-off" :class="{'active': kongtvalue === '关闭'}" :disabled="deviceLoading.kongt" @click="sendkongtCommand('OFF')">关闭</button>
            </view>
          </view>
          
          <!-- 风扇控制 -->
          <view class="control-card">
            <text class="control-icon">🌀</text>
            <text class="control-label">风扇</text>
            <view class="control-buttons">
              <button class="btn-on" :class="{'active': fengsvalue === '开启'}" :disabled="deviceLoading.fengs" @click="sendFengsCommand('ON')">开启</button>
              <button class="btn-off" :class="{'active': fengsvalue === '关闭'}" :disabled="deviceLoading.fengs" @click="sendFengsCommand('OFF')">关闭</button>
            </view>
          </view>
          
          <!-- 烧水控制 -->
          <view class="control-card">
            <text class="control-icon">♨️</text>
            <text class="control-label">烧水壶</text>
            <view class="water-temp-select">
              <button class="btn-on" :class="{'active': shuihvalue === '开启'}" :disabled="deviceLoading.shuih" @click="sendshuihCommand('ON')">开启</button>
              <button class="btn-off" :class="{'active': shuihvalue === '关闭'}" :disabled="deviceLoading.shuih" @click="sendshuihCommand('OFF')">关闭</button>
            </view>
          </view>
          
          <!-- 客厅LED灯控制 -->
          <view class="control-card">
            <text class="control-icon">💡</text>
            <text class="control-label">客厅灯光</text>
            <view class="light-selector-vertical">
              <button class="light-btn" :class="{'active': lightvalueIndexLiving === 0}" :disabled="deviceLoading.leddd" @click="setLightvalue('living', 0)">关闭</button>
              <button class="light-btn" :class="{'active': lightvalueIndexLiving === 1}" :disabled="deviceLoading.leddd" @click="setLightvalue('living', 1)">冷光</button>
              <button class="light-btn" :class="{'active': lightvalueIndexLiving === 2}" :disabled="deviceLoading.leddd" @click="setLightvalue('living', 2)">暖光</button>
              <button class="light-btn" :class="{'active': lightvalueIndexLiving === 3}" :disabled="deviceLoading.leddd" @click="setLightvalue('living', 3)">白光</button>
            </view>
          </view>
        </view>
      </view>
      
      <!-- 卧室设备区域 -->
      <view class="control-section">
        <view class="section-title">卧室设备</view>
        <view class="control-grid">
          <!-- 卧室LED灯控制 -->
          <view class="control-cardd">
            <text class="control-icon">💡</text>
            <text class="control-label">卧室灯光</text>
            <view class="light-selector-horizontal stretched">
              <button class="light-btn" :class="{'active': lightvalueIndexBedroom === 0}" :disabled="deviceLoading.ledd" @click="setLightvalue('bedroom', 0)">关闭</button>
              <button class="light-btn" :class="{'active': lightvalueIndexBedroom === 1}" :disabled="deviceLoading.ledd" @click="setLightvalue('bedroom', 1)">暖光</button>
              <button class="light-btn" :class="{'active': lightvalueIndexBedroom === 2}" :disabled="deviceLoading.ledd" @click="setLightvalue('bedroom', 2)">冷光</button>
              <button class="light-btn" :class="{'active': lightvalueIndexBedroom === 3}" :disabled="deviceLoading.ledd" @click="setLightvalue('bedroom', 3)">白光</button>
            </view>
          </view>
        </view>
      </view>
      
      <!-- 厨房设备区域 -->
      <view class="control-section">
        <view class="section-title">厨房设备</view>
        <view class="control-grid">
          <!-- 燃气控制 -->
          <view class="control-card">
            <text class="control-icon">🔥</text>
            <text class="control-label">燃气</text>
            <view class="control-buttons">
              <button class="btn-on" :class="{'active': duojivalue === '开启'}" :disabled="deviceLoading.duoji" @click="sendduojiCommand('ON')">开启</button>
              <button class="btn-off" :class="{'active': duojivalue === '关闭'}" :disabled="deviceLoading.duoji" @click="sendduojiCommand('OFF')">关闭</button>
            </view>
          </view>
          
          <!-- 厨房插座控制 -->
          <view class="control-card">
            <text class="control-icon">🔌</text>
            <text class="control-label">厨房插座</text>
            <view class="control-buttons">
              <button class="btn-on" :class="{'active': socketvalueKitchen === '开启'}" :disabled="deviceLoading.relay" @click="sendSocketCommand('kitchen', 'ON')">开启</button>
              <button class="btn-off" :class="{'active': socketvalueKitchen === '关闭'}" :disabled="deviceLoading.relay" @click="sendSocketCommand('kitchen', 'OFF')">关闭</button>
            </view>
          </view>
          <!-- 陌生人区域 -->
          <view class="control-sections">
            <view class="section-title">手动报警区域</view>
            <view class="control-grid">
          <!-- 蜂鸣器控制 -->
          <view class="control-card">
            <text class="control-icon">🚨</text>
            <text class="control-label">陌生人报警</text>
            <view class="control-buttons">
              <button class="btn-on" :class="{'active': beepvalue === '开启'}" :disabled="deviceLoading.beep" @click="sendBeepCommand('ON')">开启</button>
              <button class="btn-off" :class="{'active': beepvalue === '关闭'}" :disabled="deviceLoading.beep" @click="sendBeepCommand('OFF')">关闭</button>
            </view>
          </view>
        </view>
      </view>
    </view>
	 </view>
	  </view>
	
    
    <!-- 个性化界面 -->
    <view v-if="currentTab === 'personal'" class="personal-view">
      <view class="title">智能场景设置</view>
      <view class="connection-status" :class="connectionStatus">
        {{ connectionStatusText }}
      </view>
      
      <view class="gait-section">
        <view class="section-title">步态识别身份</view>
        <view class="gait-status">
          <view class="gait-item" v-if="gaitStatus.id1">
            <text class="gait-id">身份</text>
            <text class="gait-status-text">{{ gaitStatus.id1 }}</text>
          </view>
          <view class="gait-item" v-if="gaitStatus.id2">
            <text class="gait-id">身份</text>
            <text class="gait-status-text">{{ gaitStatus.id2 }}</text>
          </view>
          <view class="gait-item" v-if="gaitStatus.id3">
            <text class="gait-id">身份</text>
            <text class="gait-status-text">{{ gaitStatus.id3 }}</text>
          </view>
          <view class="gait-item" v-if="!gaitStatus.id1 && !gaitStatus.id2 && !gaitStatus.id3">
            <text class="gait-id">身份</text>
            <text class="gait-id">未知</text>
          </view>
        </view>
      </view>
      
      <!-- 场景预设 -->
      <view class="scene-presets-section">
        <view class="section-title">场景预设</view>
        
        <!-- ID1预设 -->
        <view class="preset-card">
          <view class="preset-header">
            <text class="preset-title">ID1 预设</text>
            <button class="preset-btn" @click="applyPreset('id1')">应用</button>
          </view>
          <view class="preset-content">
            <view class="preset-item">
              <text class="preset-label">空调:</text>
              <text class="preset-value">开启 (26°C)</text>
            </view>
            <view class="preset-item">
              <text class="preset-label">风扇:</text>
              <text class="preset-value">关闭</text>
            </view>
            <view class="preset-item">
              <text class="preset-label">客厅LED:</text>
              <text class="preset-value">关闭</text>
            </view>
            <view class="preset-item">
              <text class="preset-label">卧室LED:</text>
              <text class="preset-value">冷光</text>
            </view>
          </view>
        </view>
        
        <!-- ID2预设 -->
        <view class="preset-card">
          <view class="preset-header">
            <text class="preset-title">ID2 预设</text>
            <button class="preset-btn" @click="applyPreset('id2')">应用</button>
          </view>
          <view class="preset-content">
            <view class="preset-item">
              <text class="preset-label">空调:</text>
              <text class="preset-value">关闭</text>
            </view>
            <view class="preset-item">
              <text class="preset-label">水壶:</text>
              <text class="preset-value">开启 (60°C)</text>
            </view>
			<view class="preset-item">
			  <text class="preset-label">风扇:</text>
			  <text class="preset-value">开启 </text>
			</view>
            <view class="preset-item">
              <text class="preset-label">客厅LED:</text>
              <text class="preset-value">暖光</text>
            </view>
            <view class="preset-item">
              <text class="preset-label">卧室LED:</text>
              <text class="preset-value">关闭</text>
            </view>
          </view>
        </view>
        
        <!-- 自动应用开关 -->
        <view class="auto-apply-section">
          <view class="auto-apply-title">自动应用预设</view>
          <view class="auto-apply-switch">
            <text class="auto-apply-label">检测到人员时自动应用</text>
            <switch :checked="autoApplyPreset" @change="toggleAutoApply" />
          </view>
        </view>
      </view>
    </view>
    
    <!-- 历史记录界面 -->
    <view v-if="currentTab === 'history'" class="history-view">
      <view class="title">设备操作历史</view>
      <view class="connection-status" :class="connectionStatus">
        {{ connectionStatusText }}
      </view>
      
      <view class="history-tabs">
        <view :class="['history-tab', activeHistoryTab === 'all' ? 'active' : '']" @click="activeHistoryTab = 'all'">全部</view>
        <view :class="['history-tab', activeHistoryTab === 'control' ? 'active' : '']" @click="activeHistoryTab = 'control'">控制</view>
        <view :class="['history-tab', activeHistoryTab === 'preset' ? 'active' : '']" @click="activeHistoryTab = 'preset'">预设</view>
      </view>
      
      <view class="history-table-container">
        <view class="history-table-header">
          <view class="history-table-col">时间</view>
          <view class="history-table-col">人员ID</view>
          <view class="history-table-col">动作</view>
          <view class="history-table-col">温度</view>
          <view class="history-table-col">湿度</view>
        </view>
        <view class="history-table-body">
          <view v-for="(item, index) in filteredHistory" :key="index" class="history-table-row">
            <view class="history-table-col">{{ formatTime(item.time) }}</view>
            <view class="history-table-col">{{ getPersonId(item) }}</view>
            <view class="history-table-col">{{ getActionText(item) }}</view>
            <view class="history-table-col">{{ item.temperature || '-' }}°C</view>
            <view class="history-table-col">{{ item.humidity || '-' }}%</view>
          </view>
          <view v-if="filteredHistory.length === 0" class="no-data">暂无历史记录</view>
        </view>
      </view>
    </view>
    
    <!-- 底部标签栏 -->
    <view class="tab-bar">
      <view class="tab-item" :class="{ active: currentTab === 'monitor' }" @click="currentTab = 'monitor'">
        <text class="tab-icon">📊</text>
        <text class="tab-text">显示</text>
      </view>
      <view class="tab-item" :class="{ active: currentTab === 'control' }" @click="currentTab = 'control'">
        <text class="tab-icon">🎛️</text>
        <text class="tab-text">控制</text>
      </view>
      <view class="tab-item" :class="{ active: currentTab === 'personal' }" @click="currentTab = 'personal'">
        <text class="tab-icon">✨</text>
        <text class="tab-text">个性化</text>
      </view>
      <view class="tab-item" :class="{ active: currentTab === 'history' }" @click="currentTab = 'history'">
        <text class="tab-icon">📜</text>
        <text class="tab-text">历史</text>
      </view>
    </view>

    <!-- 儿童检测报警弹窗 -->
    <view v-if="showChildAlert" class="alert-modal">
      <view class="alert-content">
        <view class="alert-icon">⚠️</view>
        <view class="alert-title">安全警告</view>
        <view class="alert-message">检测到儿童进入厨房！</view>
        <view class="alert-submessage">已自动关闭燃气和厨房插座</view>
        <button class="alert-button" @click="handleAlertConfirm">确定</button>
      </view>
    </view>
    
    <!-- 陌生人检测报警弹窗 -->
    <view v-if="showStrangerAlert" class="alert-modal">
      <view class="alert-content">
        <view class="alert-icon">👤</view>
        <view class="alert-title">陌生人警告</view>
        <view class="alert-message">检测到陌生人！</view>
        <view class="alert-submessage">是否触发报警？</view>
        <view class="alert-buttons">
          <button class="alert-button alert-button-no" @click="handleStrangerAlert(false)">否</button>
          <button class="alert-button alert-button-yes" @click="handleStrangerAlert(true)">是</button>
        </view>
      </view>
    </view>
  </view>
</template>

<script>
import { request } from './request';

// 华为云配置
const HUAWEI_CLOUD_CONFIG = {
  project_name: "cn-north-4",
  project_id: "685ca2a1d582f200183528ae",
  domain_name: "hid_v_mj7d26dp7gmqm",
  username: "wxl",
  password: "ngh20231430203",
  iam_endpoint: "https://iam.cn-north-4.myhuaweicloud.com",
  iotdm_endpoint: process.env.NODE_ENV === 'production' 
    ? "https://your-production-domain.com" 
    : "https://8ff3458960.st1.iotda-app.cn-north-4.myhuaweicloud.com",
  device_id: "685ca2a1d582f200183528ae_hi3861_led"
};

export default {
  data() {
    return {
      // 环境配置
      isProduction: process.env.NODE_ENV === 'production',
      baseUrl: process.env.NODE_ENV === 'development' 
        ? 'http://localhost:8080/api' 
        : 'https://your-production-domain.com/api',
      
      // 连接状态
      connectionStatus: 'disconnected', // disconnected/connecting/connected/error
      connectionStatusText: '连接中...',
      reconnectAttempts: 0,
      maxReconnectAttempts: 5,
      latency: 0,
      lastPingTime: 0,
      animationTimers: {}, // 用于存储动画定时器
      
      // 监控数据
      temperature: '暂无数据',
      humidity: '暂无数据',
      light: '暂无数据',
      cy: '未知',
      updateTime: '未获取到数据',
      isLoading: true,
      isRefreshing: false,
      
      // 设备状态
      kongtvalue: '未知',
      kongtTemp: 26,
      fengsvalue: '未知',
      duojivalue: '未知',
      socketvalueKitchen: '未知',
      shuihvalue: '未知',
      beepvalue: '未知',
      lightvalueIndexLiving: 0,
      lightvalueIndexBedroom: 0,
      waterTemp: 50,
      
      // 步态识别状态
      gaitStatus: {
        id1: '',
        id2: '',
        id3: ''
      },
      
      // 儿童检测报警
      showChildAlert: false,
      lastChildAlertTime: 0,
      
      // 陌生人检测报警
      showStrangerAlert: false,
      lastStrangerAlertTime: 0,
      
      // 自动应用预设
      autoApplyPreset: true,
      lastManualControlTime: 0,
      manualControlTimeout: 300000,
      
      // 场景预设
      presets: {
        id1: {
          kongt: '开启',
          fengs: '关闭',
          livingLed: '关闭',
          bedroomLed: '冷光'
        },
        id2: {
          kongt: '关闭',
          shuih: '开启',
          livingLed: '暖光',
          bedroomLed: '关闭'
        }
      },
      
      // 历史记录
      historyRecords: [],
      activeHistoryTab: 'all',
      
      // 当前标签页
      currentTab: 'monitor',
      
      // 华为云相关
      token: null,
      lastTokenTime: 0,
      tokenExpireTime: 3600000,
      refreshInterval: 5000,
      refreshTimer: null,
      fastCheckTimer: null,
      socket: null,
      
      // 设备加载状态
      deviceLoading: {
        kongt: false,
        fengs: false,
        duoji: false,
        relay: false,
        ledd: false,
        leddd: false,
        shuih: false,
        beep: false
      },
      
      // LED模式
      lightvalues: ['关闭', '冷光', '暖光', '白光'],
      
      // 设备URL映射
      deviceUrls: {
        kongt: 'https://4fca647850.st1.iotda-app.cn-north-4.myhuaweicloud.com:443/v5/iot/0c55e01637a44287afa2fb69420d47ed/devices/685ca2a1d582f200183528ae_ledd/commands',
        leddd: 'https://4fca647850.st1.iotda-app.cn-north-4.myhuaweicloud.com:443/v5/iot/0c55e01637a44287afa2fb69420d47ed/devices/685ca2a1d582f200183528ae_ledd/commands',
        ledd: 'https://4fca647850.st1.iotda-app.cn-north-4.myhuaweicloud.com:443/v5/iot/0c55e01637a44287afa2fb69420d47ed/devices/685ca2a1d582f200183528ae_ledd/commands',
        fengs: 'https://4fca647850.st1.iotda-app.cn-north-4.myhuaweicloud.com:443/v5/iot/0c55e01637a44287afa2fb69420d47ed/devices/685ca2a1d582f200183528ae_hi3861_led/commands',
        duoji: 'https://4fca647850.st1.iotda-app.cn-north-4.myhuaweicloud.com:443/v5/iot/0c55e01637a44287afa2fb69420d47ed/devices/685ca2a1d582f200183528ae_hi3861_led/commands',
        relay: 'https://4fca647850.st1.iotda-app.cn-north-4.myhuaweicloud.com:443/v5/iot/0c55e01637a44287afa2fb69420d47ed/devices/685ca2a1d582f200183528ae_hi3861_led/commands',
        shuih: 'https://4fca647850.st1.iotda-app.cn-north-4.myhuaweicloud.com:443/v5/iot/0c55e01637a44287afa2fb69420d47ed/devices/685ca2a1d582f200183528ae_ledd/commands',
        beep: 'https://4fca647850.st1.iotda-app.cn-north-4.myhuaweicloud.com:443/v5/iot/0c55e01637a44287afa2fb69420d47ed/devices/685ca2a1d582f200183528ae_hi3861_led/commands'
      }
    };
  },
  computed: {
    filteredHistory() {
      if (this.activeHistoryTab === 'all') return this.historyRecords;
      return this.historyRecords.filter(item => item.type === this.activeHistoryTab);
    },
    isManualControlActive() {
      return Date.now() - this.lastManualControlTime < this.manualControlTimeout;
    }
  },
  onLoad() {
    this.initData();
  },
  onShow() {
    this.setupRealTimeUpdates();
  },
  onHide() {
    this.stopRefreshTimer();
  },
  onUnload() {
    this.stopRefreshTimer();
    // 清除所有动画定时器
    Object.values(this.animationTimers).forEach(timer => {
      clearTimeout(timer);
    });
  },
  methods: {
    // 数值动画效果 - 修改为兼容APP的版本
    animateValue(type, oldValue, newValue) {
      // 清除已有的定时器
      if (this.animationTimers[type]) {
        clearTimeout(this.animationTimers[type]);
      }

      if (oldValue === '暂无数据' || oldValue === '获取失败') {
        this[`${type}`] = newValue;
        return;
      }

      if (type === 'temperature' || type === 'humidity' || type === 'light') {
        const duration = 1000;
        const startTime = Date.now();
        const startValue = parseFloat(oldValue);
        const endValue = parseFloat(newValue);
        
        const animate = () => {
          const now = Date.now();
          const progress = Math.min((now - startTime) / duration, 1);
          const easeOutQuad = progress * (2 - progress);
          const currentValue = startValue + (endValue - startValue) * easeOutQuad;
          
          this[`${type}`] = type === 'light' 
            ? Math.round(currentValue).toLocaleString() 
            : currentValue.toFixed(1);
          
          if (progress < 1) {
            this.animationTimers[type] = setTimeout(animate, 16);
          }
        };
        
        animate();
      } else {
        this[`${type}`] = newValue;
      }
    },

    // 其他方法保持不变...
    // ...（保持原有的所有其他方法不变）
    
    // 初始化数据
    async initData() {
      this.isLoading = true;
      this.updateConnectionStatus('connecting', '正在初始化...');
      
      try {
        const tokenInfo = await this.getTokenFromStorage();
        
        if (tokenInfo && this.isTokenValid(tokenInfo)) {
          this.token = tokenInfo.token;
          this.lastTokenTime = tokenInfo.timestamp;
        } else {
          await this.getNewToken();
        }
        
        await this.getDeviceProperties();
        this.setupRealTimeUpdates();
        
      } catch (error) {
        console.error('初始化数据失败:', error);
        this.updateConnectionStatus('disconnected', '连接失败: ' + error.message);
        this.temperature = '获取失败';
        this.humidity = '获取失败';
        this.light = '获取失败';
        
        // 失败后重试
        setTimeout(() => this.initData(), 5000);
      } finally {
        this.isLoading = false;
      }
    },
    
    // 设置实时更新
    setupRealTimeUpdates() {
      this.stopRefreshTimer();
      
      if (this.isProduction && typeof WebSocket !== 'undefined') {
        this.startWebSocketConnection();
      } else {
        this.startPollingRefresh();
      }
      
      // 无论哪种方式都启动后台检查
      this.startBackgroundCheck();
    },
    
    // 启动WebSocket连接
    startWebSocketConnection() {
      if (this.socket) return;
      
      this.updateConnectionStatus('connecting', '正在建立实时连接...');
      
      try {
        const wsUrl = this.baseUrl.replace('http', 'ws') + '/realtime';
        this.socket = new WebSocket(wsUrl);
        
        this.socket.onopen = () => {
          console.log('WebSocket连接已建立');
          this.reconnectAttempts = 0;
          this.updateConnectionStatus('connected', '实时连接已建立');
          
          // 发送认证信息
          this.socket.send(JSON.stringify({
            type: 'auth',
            token: this.token
          }));
          
          // 开始心跳检测
          this.startHeartbeat();
        };
        
        this.socket.onmessage = (event) => {
          const data = JSON.parse(event.data);
          if (data.type === 'update') {
            this.handleDeviceUpdate(data.payload);
          } else if (data.type === 'ping') {
            this.socket.send(JSON.stringify({ type: 'pong' }));
          } else if (data.type === 'pong') {
            this.latency = Date.now() - this.lastPingTime;
          }
        };
        
        this.socket.onclose = () => {
          console.log('WebSocket连接关闭');
          this.updateConnectionStatus('disconnected', '连接断开，尝试重连...');
          this.socket = null;
          
          if (this.reconnectAttempts < this.maxReconnectAttempts) {
            this.reconnectAttempts++;
            setTimeout(() => this.startWebSocketConnection(), 2000 * this.reconnectAttempts);
          } else {
            this.updateConnectionStatus('disconnected', '连接失败，切换到轮询模式');
            this.startPollingRefresh();
          }
        };
        
        this.socket.onerror = (error) => {
          console.error('WebSocket错误:', error);
          this.updateConnectionStatus('error', '连接错误: ' + error.message);
          this.socket.close();
        };
        
      } catch (error) {
        console.error('建立WebSocket连接失败:', error);
        this.updateConnectionStatus('error', '无法建立实时连接');
        this.startPollingRefresh();
      }
    },
    
    // 启动心跳检测
    startHeartbeat() {
      if (this.heartbeatTimer) clearInterval(this.heartbeatTimer);
      
      this.heartbeatTimer = setInterval(() => {
        if (this.socket && this.socket.readyState === WebSocket.OPEN) {
          this.lastPingTime = Date.now();
          this.socket.send(JSON.stringify({ type: 'ping' }));
        }
      }, 10000);
    },
    
    // 启动轮询刷新
    startPollingRefresh() {
      this.stopRefreshTimer();
      this.updateConnectionStatus('connected', '使用轮询模式更新数据');
      
      this.refreshTimer = setInterval(() => {
        this.getDeviceProperties();
      }, this.refreshInterval);
    },
    
    // 启动后台检查
    startBackgroundCheck() {
      this.fastCheckTimer = setInterval(() => {
        this.checkConnection();
      }, 2000);
    },
    
    // 检查连接状态
    checkConnection() {
      if (!this.token || !this.isTokenValid({ token: this.token, timestamp: this.lastTokenTime })) {
        this.getNewToken();
      }
      
      // 如果使用WebSocket但连接断开，尝试重连
      if (this.isProduction && this.socket === null && this.reconnectAttempts < this.maxReconnectAttempts) {
        this.startWebSocketConnection();
      }
    },
    
    // 手动刷新
    manualRefresh() {
      if (this.isRefreshing) return;
      
      this.isRefreshing = true;
      this.getDeviceProperties()
        .finally(() => {
          setTimeout(() => {
            this.isRefreshing = false;
          }, 1000);
        });
    },
    
    // 更新连接状态
    updateConnectionStatus(status, text) {
      this.connectionStatus = status;
      this.connectionStatusText = text || {
        disconnected: '连接断开',
        connecting: '连接中...',
        connected: '已连接',
        error: '连接错误'
      }[status];
    },
    
    // 停止所有刷新
    stopRefreshTimer() {
      if (this.refreshTimer) {
        clearInterval(this.refreshTimer);
        this.refreshTimer = null;
      }
      if (this.fastCheckTimer) {
        clearInterval(this.fastCheckTimer);
        this.fastCheckTimer = null;
      }
      if (this.heartbeatTimer) {
        clearInterval(this.heartbeatTimer);
        this.heartbeatTimer = null;
      }
      if (this.socket) {
        this.socket.close();
        this.socket = null;
      }
    },
    
    // 从本地存储获取Token
    getTokenFromStorage() {
      return new Promise((resolve) => {
        uni.getStorage({
          key: 'huaweiCloudToken',
          success: (res) => resolve(res.data),
          fail: () => resolve(null)
        });
      });
    },
    
    // 保存Token到本地存储
    saveTokenToStorage(token) {
      const tokenInfo = {
        token,
        timestamp: Date.now()
      };
      
      uni.setStorage({
        key: 'huaweiCloudToken',
        data: tokenInfo
      });
      
      this.lastTokenTime = Date.now();
      return tokenInfo;
    },
    
    // 检查Token是否有效
    isTokenValid(tokenInfo) {
      if (!tokenInfo) return false;
      return (Date.now() - tokenInfo.timestamp) < this.tokenExpireTime;
    },
    
    // 获取新Token
    async getNewToken() {
      const authPayload = {
        "auth": {
          "identity": {
            "methods": ["password"],
            "password": {
              "user": {
                "name": HUAWEI_CLOUD_CONFIG.username,
                "password": HUAWEI_CLOUD_CONFIG.password,
                "domain": {
                  "name": HUAWEI_CLOUD_CONFIG.domain_name
                }
              }
            }
          },
          "scope": {
            "project": {
              "name": HUAWEI_CLOUD_CONFIG.project_name
            }
          }
        }
      };
      
      try {
        const res = await request(`${HUAWEI_CLOUD_CONFIG.iam_endpoint}/v3/auth/tokens`, 'POST', authPayload);
        const token = res.header['X-Subject-Token'];
        if (!token) throw new Error('获取Token失败');
        
        this.token = token;
        this.saveTokenToStorage(token);
        this.updateConnectionStatus('connected', '认证成功');
        return token;
        
      } catch (error) {
        console.error('获取Token失败:', error);
        this.updateConnectionStatus('error', '认证失败: ' + error.message);
        throw error;
      }
    },
    
    // 获取设备属性
    async getDeviceProperties() {
      if (!this.token || !this.isTokenValid({ token: this.token, timestamp: this.lastTokenTime })) {
        await this.getNewToken();
      }
      
      const propertiesUrl = `${HUAWEI_CLOUD_CONFIG.iotdm_endpoint}/v5/iot/${HUAWEI_CLOUD_CONFIG.project_id}/devices/${HUAWEI_CLOUD_CONFIG.device_id}/shadow`;
      
      try {
        const res = await request(propertiesUrl, 'GET', { service_id: 'test1' }, {
          "X-Auth-Token": this.token
        });
        
        const shuxing = res.data.shadow[0].reported.properties;
        if (!shuxing) throw new Error('未包含设备属性数据');
        
        this.handleDeviceUpdate(shuxing);
        
      } catch (error) {
        console.error('获取设备属性失败:', error);
        if (error.message.includes('401')) {
          uni.removeStorage({ key: 'huaweiCloudToken' });
          this.token = null;
          this.lastTokenTime = 0;
          this.updateConnectionStatus('disconnected', '认证失效，正在重新登录...');
          this.getNewToken();
        } else {
          this.updateConnectionStatus('error', '数据更新失败: ' + error.message);
        }
      }
    },
    
    // 处理设备更新
    handleDeviceUpdate(shuxing) {
      // 更新环境数据
      this.animateValue('temperature', this.temperature, shuxing.temperature);
      this.animateValue('humidity', this.humidity, shuxing.humidity);
      this.animateValue('light', this.light, shuxing.light);
      
      // 更新人员身份
      this.updatePersonStatus(shuxing.cy);
      
      // 更新设备状态
      this.kongtvalue = shuxing.kongt?.value ? '开启' : '关闭' || '未知';
      this.fengsvalue = shuxing.fengs?.value ? '开启' : '关闭' || '未知';
      this.duojivalue = shuxing.duoji?.value ? '开启' : '关闭' || '未知';
      this.socketvalueKitchen = shuxing.relay?.value ? '开启' : '关闭' || '未知';
      this.shuihvalue = shuxing.shuih?.value ? '开启' : '关闭' || '未知';
      this.beepvalue = shuxing.beep?.value ? '开启' : '关闭' || '未知';
      
      // 更新灯光状态
      this.lightvalueIndexLiving = shuxing.leddd?.value !== undefined ? parseInt(shuxing.leddd.value) : 0;
      this.lightvalueIndexBedroom = shuxing.ledd?.value !== undefined ? parseInt(shuxing.ledd.value) : 0;
      
      this.updateTime = new Date().toLocaleString();
      this.addHistoryRecord('环境传感器', '数据更新', '成功', 'sensor');
      
      // 更新连接状态
      this.updateConnectionStatus('connected', '数据已更新');
    },
    
    // 更新人员身份和步态识别状态
    updatePersonStatus(cy) {
      this.cy = cy || '未知';
      
      if (cy === 1) {
        this.gaitStatus = { id1: 'ID1', id2: '', id3: '' };
        if (this.autoApplyPreset && !this.isManualControlActive) {
          this.applyPreset('id1');
        }
      } else if (cy === 2) {
        this.gaitStatus = { id1: '', id2: 'ID2', id3: '' };
        if (this.autoApplyPreset && !this.isManualControlActive) {
          this.applyPreset('id2');
        }
      } else if (cy === 3) {
        this.gaitStatus = { id1: '', id2: '', id3: '儿童' };
        this.handleChildDetection();
      } else if (cy === 0) {
        // 检测到陌生人
        this.gaitStatus = { id1: '', id2: '', id3: '' };
        this.handleStrangerDetection();
      } else {
        this.gaitStatus = { id1: '', id2: '', id3: '' };
      }
    },
    
    // 处理儿童检测
    async handleChildDetection() {
      const now = Date.now();
      if (now - this.lastChildAlertTime < 30000) return;
      
      this.lastChildAlertTime = now;
      this.showChildAlert = true;
      this.addHistoryRecord('安全系统', '检测到儿童进入厨房', '警告', 'alert');
      
      try {
        this.deviceLoading.beep = true;
        await this.sendDeviceCommandAsync('beep', {value: 'ON'});
        this.addHistoryRecord('蜂鸣器', '触发报警', '成功', 'alert');
      } catch (error) {
        console.error('触发蜂鸣器失败:', error);
        this.addHistoryRecord('蜂鸣器', '触发报警失败', '失败', 'alert');
      } finally {
        this.deviceLoading.beep = false;
      }
      
      try {
        this.deviceLoading.duoji = true;
        await this.sendDeviceCommandAsync('duoji', {value: 'OFF'});
        this.duojivalue = '关闭';
        this.addHistoryRecord('燃气', '自动关闭(儿童保护)', '成功', 'alert');
        
        this.deviceLoading.relay = true;
        await this.sendDeviceCommandAsync('relay', {value: 'OFF'});
        this.socketvalueKitchen = '关闭';
        this.addHistoryRecord('厨房插座', '自动关闭(儿童保护)', '成功', 'alert');
        
      } catch (error) {
        console.error('关闭厨房设备失败:', error);
        this.addHistoryRecord('安全系统', '关闭厨房设备失败', '失败', 'alert');
      } finally {
        this.deviceLoading.duoji = false;
        this.deviceLoading.relay = false;
      }
    },
    
    // 处理陌生人检测
    handleStrangerDetection() {
      const now = Date.now();
      if (now - this.lastStrangerAlertTime < 30000) return;
      
      this.lastStrangerAlertTime = now;
      this.showStrangerAlert = true;
      this.addHistoryRecord('安全系统', '检测到陌生人', '警告', 'alert');
    },
    
    // 发送蜂鸣器控制命令
    sendBeepCommand(command) {
      this.beepvalue = command === 'ON' ? '开启' : '关闭';
      this.lastManualControlTime = Date.now();
      
      const historyId = this.addHistoryRecord('蜂鸣器', `${command === 'ON' ? '开启' : '关闭'}`, '已发送', 'control');
      
      this.deviceLoading.beep = true;
      
      this.sendDeviceCommandAsync('beep', {value: command})
        .then(() => {
          this.updateHistoryRecord(historyId, '成功');
        })
        .catch(error => {
          console.error('发送蜂鸣器命令失败:', error);
          this.updateHistoryRecord(historyId, '失败');
        })
        .finally(() => {
          this.deviceLoading.beep = false;
        });
    },
    
    // 处理陌生人报警弹窗
    async handleStrangerAlert(shouldAlarm) {
      this.showStrangerAlert = false;
      
      if (shouldAlarm) {
        const historyId = this.addHistoryRecord('安全系统', '检测到陌生人触发报警', '处理中', 'alert');
        
        try {
          this.deviceLoading.beep = true;
          await this.sendDeviceCommandAsync('beep', {value: 'ON'});
          this.updateHistoryRecord(historyId, '成功');
          
          // 5秒后自动关闭蜂鸣器
          setTimeout(async () => {
            try {
              await this.sendDeviceCommandAsync('beep', {value: 'OFF'});
              this.addHistoryRecord('蜂鸣器', '自动关闭报警', '成功', 'alert');
            } catch (error) {
              console.error('关闭蜂鸣器失败:', error);
              this.addHistoryRecord('蜂鸣器', '自动关闭报警失败', '失败', 'alert');
            } finally {
              this.deviceLoading.beep = false;
            }
          }, 5000);
          
          uni.showToast({
            title: '已触发报警',
            icon: 'success'
          });
        } catch (error) {
          console.error('触发蜂鸣器失败:', error);
          this.updateHistoryRecord(historyId, '失败');
          uni.showToast({
            title: '报警失败',
            icon: 'none'
          });
        } finally {
          this.deviceLoading.beep = false;
        }
      } else {
        this.addHistoryRecord('安全系统', '检测到陌生人未报警', '已忽略', 'alert');
      }
    },
    
    // 处理报警弹窗确认按钮
    async handleAlertConfirm() {
      try {
        this.deviceLoading.beep = true;
        await this.sendDeviceCommandAsync('beep', {value: 'OFF'});
        this.addHistoryRecord('蜂鸣器', '关闭报警', '成功', 'alert');
      } catch (error) {
        console.error('关闭蜂鸣器失败:', error);
        this.addHistoryRecord('蜂鸣器', '关闭报警失败', '失败', 'alert');
      } finally {
        this.deviceLoading.beep = false;
        this.showChildAlert = false;
      }
    },
    
    // 应用预设
    async applyPreset(presetId) {
      if (this.isManualControlActive) {
        uni.showToast({
          title: '手动控制中，预设不生效',
          icon: 'none'
        });
        return;
      }

      const preset = this.presets[presetId];
      if (!preset) return;

      const historyId = this.addHistoryRecord('场景预设', `应用${presetId}预设`, '处理中', 'preset', presetId);

      try {
        if (presetId === 'id1') {
          await Promise.all([
            this.sendkongtCommand('ON'),
            this.sendFengsCommand('OFF'),
            this.setLightvalue('living', 0),
            this.setLightvalue('bedroom', 1)
          ]);
          this.kongtTemp = 26;
        } else if (presetId === 'id2') {
          await Promise.all([
            this.sendkongtCommand('OFF'),
            this.sendshuihCommand('ON'),
            this.setLightvalue('living', 2),
            this.setLightvalue('bedroom', 0)
          ]);
        }

        this.updateHistoryRecord(historyId, '成功');
        uni.showToast({
          title: `预设${presetId}应用成功`,
          icon: 'success'
        });
      } catch (error) {
        console.error('应用预设失败:', error);
        this.updateHistoryRecord(historyId, '失败');
        uni.showToast({
          title: `预设应用失败`,
          icon: 'none'
        });
      }
    },
    
    // 切换自动应用预设
    toggleAutoApply(e) {
      this.autoApplyPreset = e.detail.value;
      uni.showToast({
        title: this.autoApplyPreset ? '已开启自动应用' : '已关闭自动应用',
        icon: 'none'
      });
    },
    
    // 发送空调控制命令
    sendkongtCommand(command) {
      this.kongtvalue = command === 'ON' ? '开启' : '关闭';
      this.lastManualControlTime = Date.now();
      
      const historyId = this.addHistoryRecord('空调', `${command === 'ON' ? '开启' : '关闭'}`, '已发送', 'control');
      
      this.deviceLoading.kongt = true;
      
      this.sendDeviceCommandAsync('kongt', {value: command})
        .then(() => {
          this.updateHistoryRecord(historyId, '成功');
        })
        .catch(error => {
          console.error('发送空调命令失败:', error);
          this.updateHistoryRecord(historyId, '失败');
        })
        .finally(() => {
          this.deviceLoading.kongt = false;
        });
    },
    
    // 增加空调温度
    increasekongtTemp() {
      if (this.kongtTemp < 30) {
        this.kongtTemp += 1;
        this.lastManualControlTime = Date.now();
        if (this.kongtvalue === '开启') {
          this.sendkongtCommand('ON');
        }
      }
    },
    
    // 降低空调温度
    decreasekongtTemp() {
      if (this.kongtTemp > 16) {
        this.kongtTemp -= 1;
        this.lastManualControlTime = Date.now();
        if (this.kongtvalue === '开启') {
          this.sendkongtCommand('ON');
        }
      }
    },
    
    // 发送风扇控制命令
    sendFengsCommand(command) {
      this.fengsvalue = command === 'ON' ? '开启' : '关闭';
      this.lastManualControlTime = Date.now();
      
      const historyId = this.addHistoryRecord('风扇', `${command === 'ON' ? '开启' : '关闭'}`, '已发送', 'control');
      
      this.deviceLoading.fengs = true;
      
      this.sendDeviceCommandAsync('fengs', {value: command})
        .then(() => {
          this.updateHistoryRecord(historyId, '成功');
        })
        .catch(error => {
          console.error('发送风扇命令失败:', error);
          this.updateHistoryRecord(historyId, '失败');
        })
        .finally(() => {
          this.deviceLoading.fengs = false;
        });
    },
    
    // 发送燃气控制命令
    sendduojiCommand(command) {
      this.duojivalue = command === 'ON' ? '开启' : '关闭';
      this.lastManualControlTime = Date.now();
      
      const historyId = this.addHistoryRecord('燃气', `${command === 'ON' ? '开启' : '关闭'}`, '已发送', 'control');
      
      this.deviceLoading.duoji = true;
      
      this.sendDeviceCommandAsync('duoji', {value: command})
        .then(() => {
          this.updateHistoryRecord(historyId, '成功');
        })
        .catch(error => {
          console.error('发送燃气命令失败:', error);
          this.updateHistoryRecord(historyId, '失败');
        })
        .finally(() => {
          this.deviceLoading.duoji = false;
        });
    },
    
    // 发送插座控制命令
    sendSocketCommand(area, command) {
      const device = area === 'kitchen' ? 'relay' : 'socketLiving';
      this.lastManualControlTime = Date.now();
      
      this.socketvalueKitchen = command === 'ON' ? '开启' : '关闭';
      
      const historyId = this.addHistoryRecord('厨房插座', `${command === 'ON' ? '开启' : '关闭'}`, '已发送', 'control');
      
      this.deviceLoading.relay = true;
      
      this.sendDeviceCommandAsync(device, {value: command})
        .then(() => {
          this.updateHistoryRecord(historyId, '成功');
        })
        .catch(error => {
          console.error('发送插座命令失败:', error);
          this.updateHistoryRecord(historyId, '失败');
        })
        .finally(() => {
          this.deviceLoading.relay = false;
        });
    },
    
    // 设置烧水温度
    sendshuihCommand(command) {
      this.shuihvalue = command === 'ON' ? '开启' : '关闭';
      this.lastManualControlTime = Date.now();
      
      const historyId = this.addHistoryRecord('烧水壶', `${command === 'ON' ? '开启' : '关闭'}`, '已发送', 'control');
      
      this.deviceLoading.shuih = true;
      
      this.sendDeviceCommandAsync('shuih', {value: command})
        .then(() => {
          this.updateHistoryRecord(historyId, '成功');
        })
        .catch(error => {
          console.error('发送烧水壶命令失败:', error);
          this.updateHistoryRecord(historyId, '失败');
        })
        .finally(() => {
          this.deviceLoading.shuih = false;
        });
    },
    
    // 设置灯光模式
    setLightvalue(area, index) {
      if (area === 'living') {
        this.lightvalueIndexLiving = index;
      } else {
        this.lightvalueIndexBedroom = index;
      }
      
      this.lastManualControlTime = Date.now();
      
      const modeNames = ['关闭', '冷光', '暖光', '白光'];
      const historyId = this.addHistoryRecord(
        area === 'living' ? '客厅LED灯' : '卧室LED灯', 
        `切换为${modeNames[index]}`, 
        '已发送', 
        'control'
      );
      
      const device = area === 'living' ? 'leddd' : 'ledd';
      this.deviceLoading[device] = true;
      
      this.sendDeviceCommandAsync(device, {value: index})
        .then(() => {
          this.updateHistoryRecord(historyId, '成功');
        })
        .catch(error => {
          console.error('发送灯光命令失败:', error);
          this.updateHistoryRecord(historyId, '失败');
        })
        .finally(() => {
          this.deviceLoading[device] = false;
        });
    },
    
    // 异步发送设备命令
    async sendDeviceCommandAsync(device, params) {
      if (!this.token || !this.isTokenValid({ token: this.token, timestamp: this.lastTokenTime })) {
        await this.getNewToken();
      }
      
      try {
        const commandUrl = this.deviceUrls[device] || `${HUAWEI_CLOUD_CONFIG.iotdm_endpoint}/v5/iot/${HUAWEI_CLOUD_CONFIG.project_id}/devices/${HUAWEI_CLOUD_CONFIG.device_id}/commands`;
        const deviceId = device.includes('led') ? "685ca2a1d582f200183528ae_ledd" : HUAWEI_CLOUD_CONFIG.device_id;
        
        const commandPayload = {
          "service_id": "attribute",
          "command_name": device,
          "paras": params,
          "object_device_id": deviceId,
          "callback_url": ""
        };
        
        const res = await request(commandUrl, 'POST', commandPayload, {
          "X-Auth-Token": this.token
        });
        
        return res;
      } catch (error) {
        console.error('发送命令:', error);
        
        let errorMsg = `发送命令: ${error.message}`;
        if (error.message.includes('400')) {
          errorMsg = '命令格式错误';
        } else if (error.message.includes('401')) {
          errorMsg = '认证失败，请重新登录';
          uni.removeStorage({ key: 'huaweiCloudToken' });
          this.token = null;
          this.lastTokenTime = 0;
        }
        
        uni.showToast({
          title: errorMsg,
          icon: 'none'
        });
        
        throw error;
      }
    },
    
    // 添加历史记录并返回ID
    addHistoryRecord(device, action, value, type, personId) {
      const id = type + Date.now();
      const now = new Date();
      this.historyRecords.unshift({
        id,
        time: now.toISOString(),
        device,
        action,
        value,
        type,
        personId,
        temperature: this.temperature,
        humidity: this.humidity
      });
      
      if (this.historyRecords.length > 50) {
        this.historyRecords.pop();
      }
      
      return id;
    },
    
    // 更新历史记录状态
    updateHistoryRecord(id, value) {
      const recordIndex = this.historyRecords.findIndex(item => item.id === id);
      if (recordIndex !== -1) {
        this.$set(this.historyRecords[recordIndex], 'value', value);
      }
    },
    
    // 获取设备名称
    getDeviceName(device) {
      const names = {
        kongt: '空调',
        fengs: '风扇',
        duoji: '燃气',
        relay: '厨房插座',
        leddd: '客厅LED灯',
        ledd: '卧室LED灯',
        shuih: '烧水壶',
        beep: '蜂鸣器'
      };
      return names[device] || device;
    },
    
    // 格式化时间显示为月日分
    formatTime(timeStr) {
      if (!timeStr) return '';
      const date = new Date(timeStr);
      if (isNaN(date.getTime())) return timeStr;
      
      const month = date.getMonth() + 1;
      const day = date.getDate();
      const hours = date.getHours();
      const minutes = date.getMinutes();
      
      return `${month}月${day}日 ${hours}:${minutes.toString().padStart(2, '0')}`;
    },
    
    // 获取人员ID
    getPersonId(item) {
      if (item.personId) return item.personId;
      if (item.type === 'preset') return item.presetId || '-';
      return this.cy || '未知';
    },
    
    // 获取动作文本
    getActionText(item) {
      if (item.action) return item.action;
      if (item.device && item.value) {
        return `${item.device} ${item.value}`;
      }
      return '-';
    }
  }
};
</script>

<style>
.container {
  display: flex;
  flex-direction: column;
  height: 100vh;
  background-color: #f5f7fa;
}

.title {
  font-size: 20px;
  font-weight: bold;
  text-align: center;
  padding: 15px 0;
  color: #333;
  background-color: #fff;
  border-bottom: 1px solid #eee;
}

/* 连接状态样式 */
.connection-status {
  padding: 5px 10px;
  margin: 0 15px 10px;
  border-radius: 15px;
  font-size: 12px;
  text-align: center;
  display: flex;
  justify-content: center;
  align-items: center;
}

.connection-status.connected {
  background-color: #e1f5d8;
  color: #07c160;
}

.connection-status.connecting {
  background-color: #fff3bf;
  color: #f4b400;
}

.connection-status.disconnected,
.connection-status.error {
  background-color: #ffebee;
  color: #ee0a24;
}

.connection-latency {
  margin-left: 8px;
  font-size: 10px;
  opacity: 0.8;
}

/* 监控界面样式 */
.monitor-view {
  flex: 1;
  overflow-y: auto;
  padding-bottom: 60px;
}

.data-grid {
  display: grid;
  grid-template-columns: 1fr 1fr;
  gap: 15px;
  padding: 15px;
}

.data-card {
  background-color: #fff;
  border-radius: 12px;
  padding: 20px;
  display: flex;
  flex-direction: column;
  align-items: center;
  box-shadow: 0 2px 8px rgba(0, 0, 0, 0.05);
}

.data-icon {
  font-size: 24px;
  margin-bottom: 10px;
}

.data-label {
  font-size: 14px;
  color: #666;
  margin-bottom: 5px;
}

.data-value {
  font-size: 24px;
  font-weight: bold;
  color: #333;
  transition: opacity 0.3s ease;
}

.update-time {
  text-align: center;
  font-size: 12px;
  color: #999;
  padding: 10px;
}

.refresh-btn {
  display: block;
  margin: 10px auto;
  padding: 8px 20px;
  background-color: #1989fa;
  color: white;
  border: none;
  border-radius: 20px;
  font-size: 14px;
  width: 120px;
}

.refresh-btn[disabled] {
  opacity: 0.6;
}

/* 控制界面样式 */
.control-view {
  flex: 1;
  overflow-y: auto;
  padding-bottom: 60px;
}

.control-sections {
  background-color: #fff;
  margin: 15px;
  width:   180%;
  border-radius: 12px;
  box-shadow: 0 2px 8px rgba(0, 0, 0, 0.05);
}

.section-title {
  font-size: 16px;
  font-weight: bold;
  padding: 10px 15px;
  width: 200%;
  color: #333;
  border-bottom: 1px solid #eee;
  border-left: 4px solid #1989fa;
  margin-left: 10px;
}

.control-grid {
  display: grid;
  grid-template-columns: 1fr 1fr;
  gap: 15px;
  padding: 15px;
  width: 100%;
}

.control-cardd {
  background-color: #f7f8fa;
  width: 200%;
  border-radius: 12px;
  padding: 15px;
  display: flex;
  flex-direction: column;
  align-items: center;
  box-shadow: 0 1px 3px rgba(0, 0, 0, 0.05);
}

.control-card {
  background-color: #f7f8fa;
  border-radius: 12px;
  padding: 15px;
  display: flex;
  flex-direction: column;
  align-items: center;
  box-shadow: 0 1px 3px rgba(0, 0, 0, 0.05);
  transition: all 0.3s ease;
}

.control-card:hover {
  transform: translateY(-2px);
  box-shadow: 0 4px 12px rgba(0, 0, 0, 0.1);
}

.control-icon {
  font-size: 24px;
  margin-bottom: 10px;
}

.control-label {
  font-size: 14px;
  font-weight: bold;
  margin-bottom: 10px;
  color: #333;
}

.control-buttons {
  display: flex;
  width: 100%;
  justify-content: space-around;
  margin: 10px 0;
}

.btn-on, .btn-off {
  padding: 5px 10px;
  font-size: 12px;
  border-radius: 15px;
  border: none;
}

.btn-on {
  background-color: #07c160;
  color: white;
}

.btn-off {
  background-color: #ee0a24;
  color: white;
}

.btn-on.active {
  background-color: #07c160;
  color: white;
  box-shadow: 0 0 0 2px rgba(7, 193, 96, 0.3);
}

.btn-off.active {
  background-color: #ee0a24;
  color: white;
  box-shadow: 0 0 0 2px rgba(238, 10, 36, 0.3);
}

.btn-on[disabled], .btn-off[disabled] {
  opacity: 0.5;
}

.temp-control {
  display: flex;
  width: 100%;
  justify-content: center;
  align-items: center;
  margin-bottom: 10px;
  gap: 10px;
}

.temp-btn {
  width: 30px;
  height: 30px;
  border-radius: 50%;
  background-color: #fff;
  border: 1px solid #ddd;
  display: flex;
  justify-content: center;
  align-items: center;
  font-size: 16px;
  font-weight: bold;
}

.temp-value {
  font-size: 18px;
  font-weight: bold;
  min-width: 30px;
  text-align: center;
}

/* 灯光选择器样式 */
.light-selector-vertical {
  display: flex;
  flex-direction: column;
  width: 100%;
  gap: 5px;
}

.light-selector-horizontal {
  display: flex;
  flex-direction: row;
  width: 100%;
  gap: 5px;
}

.light-btn {
  flex: 1;
  padding: 5px 10px;
  font-size: 12px;
  border-radius: 15px;
  border: 1px solid #ddd;
  background-color: #fff;
  text-align: center;
}

.light-btn.active {
  background-color: #1989fa;
  color: white;
  border-color: #1989fa;
}

/* 个性化界面样式 */
.personal-view {
  flex: 1;
  overflow-y: auto;
  padding-bottom: 60px;
}

.gait-section {
  background-color: #fff;
  margin: 15px;
  border-radius: 12px;
  padding: 15px;
  box-shadow: 0 2px 8px rgba(0, 0, 0, 0.05);
}

.gait-status {
  margin-top: 10px;
  display: flex;
  flex-direction: column;
  gap: 10px;
}

.gait-item {
  display: flex;
  justify-content: space-between;
  align-items: center;
  padding: 10px;
  background-color: #f7f8fa;
  border-radius: 8px;
}

.gait-id {
  font-weight: bold;
  color: #333;
}

.gait-status-text {
  color: #1989fa;
  font-size: 14px;
}

/* 自动应用预设样式 */
.auto-apply-section {
  background-color: #fff;
  margin: 15px;
  border-radius: 12px;
  padding: 15px;
  box-shadow: 0 2px 8px rgba(0, 0, 0, 0.05);
}

.auto-apply-title {
  font-size: 16px;
  font-weight: bold;
  margin-bottom: 10px;
  color: #333;
}

.auto-apply-switch {
  display: flex;
  justify-content: space-between;
  align-items: center;
}

.auto-apply-label {
  font-size: 14px;
  color: #666;
}

/* 场景预设样式 */
.scene-presets-section {
  background-color: #fff;
  margin: 15px;
  border-radius: 12px;
  padding: 15px;
  box-shadow: 0 2px 8px rgba(0, 0, 0, 0.05);
}

.preset-card {
  background-color: #f7f8fa;
  border-radius: 8px;
  padding: 15px;
  margin-bottom: 15px;
}

.preset-card:last-child {
  margin-bottom: 0;
}

.preset-header {
  display: flex;
  justify-content: space-between;
  align-items: center;
  margin-bottom: 10px;
}

.preset-title {
  font-weight: bold;
  color: #333;
}

.preset-btn {
  background-color: #1989fa;
  color: white;
  border: none;
  border-radius: 15px;
  padding: 5px 15px;
  font-size: 12px;
}

.preset-content {
  display: flex;
  flex-direction: column;
  gap: 5px;
}

.preset-item {
  display: flex;
  justify-content: space-between;
}

.preset-label {
  color: #666;
}

.preset-value {
  font-weight: bold;
  color: #333;
}

/* 历史记录界面样式 */
.history-view {
  flex: 1;
  overflow-y: auto;
  padding-bottom: 60px;
}

.history-tabs {
  display: flex;
  background-color: #fff;
  border-bottom: 1px solid #eee;
}

.history-tab {
  flex: 1;
  text-align: center;
  padding: 15px 0;
  font-size: 14px;
  color: #666;
}

.history-tab.active {
  color: #1989fa;
  border-bottom: 2px solid #1989fa;
}

.history-table-container {
  padding: 15px;
}

.history-table-header {
  display: flex;
  background-color: #f7f8fa;
  border-radius: 8px 8px 0 0;
  padding: 10px 5px;
  font-weight: bold;
  font-size: 14px;
  border-bottom: 1px solid #eee;
}

.history-table-body {
  background-color: #fff;
  border-radius: 0 0 8px 8px;
}

.history-table-row {
  display: flex;
  padding: 10px 5px;
  border-bottom: 1px solid #f5f5f5;
  font-size: 13px;
}

.history-table-row:last-child {
  border-bottom: none;
}

.history-table-col {
  flex: 1;
  text-align: center;
  word-break: break-word;
  padding: 0 3px;
}

.no-data {
  text-align: center;
  padding: 20px;
  color: #999;
  font-size: 14px;
}

/* 底部标签栏样式 */
.tab-bar {
  position: fixed;
  bottom: 0;
  left: 0;
  right: 0;
  display: flex;
  flex-direction: row;
  background-color: #fff;
  border-top: 1px solid #eee;
  padding: 5px 0;
}

.tab-item {
  flex: 1;
  display: flex;
  flex-direction: column;
  align-items: center;
  justify-content: center;
  padding: 5px 0;
  gap: 5px;
}

.tab-icon {
  font-size: 20px;
  color: #666;
}

.tab-text {
  font-size: 12px;
  color: #666;
  text-align: center;
  white-space: nowrap;
}

/* 激活状态样式 */
.tab-item.active .tab-icon,
.tab-item.active .tab-text {
  color: #1989fa;
}

/* 加载状态样式 */
.loading {
  text-align: center;
  padding: 30px 0;
  font-size: 14px;
  color: #999;
}

/* 报警弹窗样式 */
.alert-modal {
  position: fixed;
  top: 0;
  left: 0;
  right: 0;
  bottom: 0;
  background-color: rgba(0, 0, 0, 0.5);
  display: flex;
  justify-content: center;
  align-items: center;
  z-index: 999;
}

.alert-content {
  background-color: #fff;
  width: 80%;
  max-width: 300px;
  border-radius: 12px;
  padding: 20px;
  text-align: center;
  box-shadow: 0 4px 12px rgba(0, 0, 0, 0.15);
}

.alert-icon {
  font-size: 40px;
  margin-bottom: 10px;
  color: #ee0a24;
}

.alert-title {
  font-size: 18px;
  font-weight: bold;
  margin-bottom: 10px;
  color: #ee0a24;
}

.alert-message {
  font-size: 16px;
  margin-bottom: 5px;
  color: #333;
}

.alert-submessage {
  font-size: 14px;
  margin-bottom: 15px;
  color: #666;
}

.alert-buttons {
  display: flex;
  justify-content: space-around;
  margin-top: 20px;
}

.alert-button {
  flex: 1;
  max-width: 100px;
  color: white;
  border: none;
  border-radius: 20px;
  padding: 8px 20px;
  font-size: 14px;
  margin: 0 5px;
}

.alert-button-yes {
  background-color: #ee0a24;
}

.alert-button-no {
  background-color: #1989fa;
}
</style>