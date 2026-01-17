<template>
  <view class="container">
    <!-- 加载状态 -->
    <view v-if="loading" class="loading-overlay">
      <view class="loading">
        <text class="loading-text">正在获取设备数据...</text>
        <view class="loading-icon">
          <view class="dot dot-1"></view>
          <view class="dot dot-2"></view>
          <view class="dot dot-3"></view>
        </view>
      </view>
    </view>

    <scroll-view class="content" scroll-y="true">
      <!-- 顶部宣传图 -->
      <image 
        class="app-banner" 
        src="/static/daohang/logo.jpg"
        mode="widthFix"
        lazy-load
      ></image>

      <!-- 药品状态组件 -->
      <MedicineStatusCard :medicines="savedMedicines" />
      
      <!-- 药箱状态组件 -->
      <BoxStatusCard 
        :temperature="temperature"
        :humidity="humidity"
        :boxStatus="boxStatus"
        :tempNormalRange="tempNormalRange"
        :humNormalRange="humNormalRange"
      />
      
      <!-- 温湿度图表组件 -->
      <EnvironmentChart 
        :temperatureHistory="temperatureHistory"
        :humidityHistory="humidityHistory"
        :timeLabels="timeLabels"
        :maxHistoryPoints="maxHistoryPoints"
        :currentTemperature="temperature"  
        :currentHumidity="humidity"        
      />
      
      <!-- 药品管理组件 -->
      <MedicineManagement 
        :medicines="savedMedicines"
        @delete="deleteMedicine"
      />
      
      <!-- 今日用药计划组件 -->
      <TodayPlan 
        :plans="todayPlans"
        :currentDate="currentDate"
        @mark-taken="markAsTaken"
      />
         
      <!-- 发送按钮容器 -->
      <view class="send-plan-btn-container">
        <button class="send-plan-btn" @click="sendPlanToDevice">发送服药计划到设备</button>
        <button class="send-medicine-btn" @click="sendMedicinesToDevice">发送药品数据到设备</button>
      </view>
    </scroll-view>
       
    <!-- 状态提示 -->
    <view v-if="showMessage" class="message-status" :class="messageClass">
      <text>{{ messageText }}</text>
    </view>
    
    <!-- 删除确认弹窗 -->
    <DeleteConfirmModal 
      :visible="showDeleteModal"
      :medicineName="selectedMedicineName"
      @confirm="confirmDelete"
      @cancel="cancelDelete"
    />
  </view>
</template>
<script>
import MedicineStatusCard from '@/components/MedicineStatusCard.vue';
import BoxStatusCard from '@/components/BoxStatusCard.vue';
import EnvironmentChart from '@/components/EnvironmentChart.vue';
import MedicineManagement from '@/components/MedicineManagement.vue';
import TodayPlan from '@/components/TodayPlan.vue';
import DeleteConfirmModal from '@/components/DeleteConfirmModal.vue';

import medicineData from '@/utils/medicinedata.js';
import planData from '@/utils/plandata.js';
import { messageService } from '@/utils/messageService.js';

export default {
  components: {
    MedicineStatusCard,
    BoxStatusCard,
    EnvironmentChart,
    MedicineManagement,
    TodayPlan,
    DeleteConfirmModal
  },
  data() {
    return {
      loading: true,
      temperature: 0,
      humidity: 0,
      boxStatus: false,
      savedMedicines: [],
      temperatureHistory: [],
      humidityHistory: [],
      timeLabels: [],
      maxHistoryPoints: 24, // 24个点（每个点代表5分钟，总共2小时）
      tempNormalRange: [10, 30],  // 10-25度正常
      humNormalRange: [0, 65],    // 0-65%湿度正常
      showDeleteModal: false,
      medicineToDelete: null,
      selectedMedicineName: '',
      currentDate: new Date().toISOString().split('T')[0],
      planList: [],
      showMessage: false,
      messageText: '',
      messageClass: '',
      deviceDataTimer: null,
      tokenTimerId: null,
      cachedToken: {
        token: '',
        createTime: 0,
        expireTime: 0
      },
      shadowData: null,
      
      // 温度过高警告相关
      highTempWarningTimer: null,   // 警告定时器
      lastHighTempWarningTime: 0,   // 上次警告时间
      highTempWarningDebounce: null, // 防抖定时器
      
      // 数据变化检测相关
      lastTemperature: null,        // 上次温度值
      lastHumidity: null,           // 上次湿度值
      lastChartUpdateTime: 0,       // 上次图表更新时间
      dataChanged: false,           // 数据是否有变化
      changeThreshold: 0.1,         // 变化阈值（温度0.1度或湿度1%）
      minUpdateInterval: 10000,     // 最小更新间隔（10秒）
      maxUpdateInterval: 300000     // 最大更新间隔（5分钟）
    };
  },
  computed: {
    todayPlans() {
      const todayStart = new Date(this.currentDate);
      const todayEnd = new Date(this.currentDate);
      todayEnd.setDate(todayEnd.getDate() + 1);

      return this.planList
        .filter(plan => {
          const startDate = new Date(plan.startDate);
          if (isNaN(startDate)) return false;

          const durationDays = Math.max(parseInt(plan.duration, 10) || 0);
          const endDate = durationDays === 0 
            ? new Date(startDate) 
            : new Date(startDate.getTime() + durationDays * 24 * 60 * 60 * 1000 - 1);

          const now = new Date();
          return now >= startDate && now <= endDate;
        })
        .flatMap(plan => {
          return (plan.times || []).map(time => {
            const [hours, minutes = '00'] = time.split(':');
            const formattedTime = `${hours.padStart(2, '0')}:${minutes.padStart(2, '0')}`;
            return {
              id: `${plan.id}-${formattedTime}`,
              medicine: plan.medicine,
              time: formattedTime,
              dosage: plan.dosage,
              planId: plan.id,
              fullPlan: plan
            };
          });
        })
        .filter(item => {
          try {
            const planTime = new Date(`${this.currentDate}T${item.time}`);
            return planTime >= todayStart && planTime < todayEnd;
          } catch (e) {
            return false;
          }
        });
    }
  },
  methods: {
    isDevelopmentEnv() {
      try {
        return process.env.NODE_ENV === 'development' && 
               typeof uni !== 'undefined' && 
               uni.getSystemInfoSync().platform === 'devtools';
      } catch (e) {
        console.error('环境判断错误:', e);
        return false;
      }
    },
    
    loadSavedMedicines() {
      this.savedMedicines = medicineData.getSavedMedicines();
    },
    
    loadPlanList() {
      this.planList = planData.getPlanList();
    },
    
    getHuaweiCloudToken() {
     return new Promise((resolve, reject) => {
       const region = 'cn-north-4';
       const projectId = '010592b8bf2e4279948ca56aed91a51b';
       const mainAccountDomain = 'mw2966762993';
       const authUsername = 'mw';
       const authPassword = 'mw20050907';
   
       const authUrl = this.isDevelopmentEnv() 
         ? '/iam-api/auth/tokens' 
         : 'https://iam.cn-north-4.myhuaweicloud.com/v3/auth/tokens';
   
       const authPayload = {
         auth: {
           identity: {
             methods: ['password'],
             password: {
               user: {
                 domain: { name: mainAccountDomain },
                 name: authUsername,
                 password: authPassword
               }
             }
           },
           scope: {
             project: { name: region, id: projectId }
           }
         }
       };
       
       uni.request({
         url: authUrl,
         method: 'POST',
         header: { 'Content-Type': 'application/json' },
         data: authPayload,
         success: (res) => {
           if (res.statusCode === 201) {
             const token = 
               res.header['x-subject-token'] || 
               res.header['X-Subject-Token'] || 
               res.header['X-SUBJECT-TOKEN'];
             
             if (token) {
               resolve(token);
             } else if (res.data && res.data.token) {
               resolve(res.data.token);
             } else {
               reject(new Error('认证失败：未获取到有效Token'));
             }
           } else {
             reject(new Error(`认证失败: ${res.statusCode}`));
           }
         },
         fail: (err) => {
           reject(new Error(`网络错误: ${err.errMsg}`));
         }
       });
     });
   },
    
    async forceGetNewToken() {
      try {
        const newToken = await this.getHuaweiCloudToken();
        
        this.cachedToken.token = newToken;
        this.cachedToken.createTime = Date.now();
        this.cachedToken.expireTime = this.cachedToken.createTime + (12 * 60 * 60 * 1000);
        
        uni.setStorageSync('huaweiCloudToken', {
          token: newToken,
          createTime: new Date(this.cachedToken.createTime).toISOString(),
          expireTime: new Date(this.cachedToken.expireTime).toISOString()
        });
        
        return newToken;
      } catch (err) {
        console.error('获取新Token失败:', err);
        this.showStatusMessage('设备认证失败', 'error');
        throw err;
      }
    },
    
    isTokenExpired() {
      if (!this.cachedToken.createTime) return true;
      const now = Date.now();
      const twelveHours = 12 * 60 * 60 * 1000;
      return now - this.cachedToken.createTime > twelveHours;
    },
    
    async getIoTShadowData(token) {
      const apiUrl = this.isDevelopmentEnv()
        ? '/iot-api/010592b8bf2e4279948ca56aed91a51b/devices/68397d7cd582f200182c4f50_zhihuiyaoxiang/shadow'
        : 'https://484ee5478d.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/010592b8bf2e4279948ca56aed91a51b/devices/68397d7cd582f200182c4f50_zhihuiyaoxiang/shadow';
      
      return new Promise((resolve, reject) => {
        uni.request({
          url: apiUrl,
          method: 'GET',
          header: {
            'X-Auth-Token': token,
            'Content-Type': 'application/json;charset=utf8'
          },
          timeout: 15000,
          success: (res) => {
            if (res.statusCode === 200) {
              resolve(res.data);
            } else {
              reject(new Error(`API错误: ${res.statusCode}`));
            }
          },
          fail: (err) => {
            reject(new Error(`请求失败: ${err.errMsg}`));
          }
        });
      });
    },
    
    async fetchDeviceShadowData() {
      try {
        if (!this.cachedToken.token || this.isTokenExpired()) {
          await this.forceGetNewToken();
        }
        
        this.shadowData = await this.getIoTShadowData(this.cachedToken.token);
        
        if (this.shadowData?.shadow?.[0]?.reported?.properties) {
          const props = this.shadowData.shadow[0].reported.properties;
          
          // 添加数据验证
          const newTemp = typeof props.temperature === 'number' 
            ? parseFloat(props.temperature) 
            : 0;
          const newHumidity = typeof props.humidity === 'number' 
            ? parseFloat(props.humidity) 
            : 0;
          
          // 更新温度值
          this.temperature = newTemp;
          this.humidity = newHumidity;
          this.boxStatus = props.boxStatus === true;
          
          // 检查数据变化并更新图表
          this.checkDataChangeAndUpdateChart(newTemp, newHumidity);
          
          // 检查温度状态并处理警告
          this.checkTemperatureStatus(newTemp);
        } else {
          this.showStatusMessage('设备数据格式错误', 'error');
        }
      } catch (error) {
        console.error('获取设备数据失败:', error);
        this.showStatusMessage('设备数据获取失败', 'error');
      } finally {
        this.loading = false;
      }
    },
    
    // 检查数据变化并更新图表
    checkDataChangeAndUpdateChart(newTemp, newHumidity) {
      const currentTime = Date.now();
      let shouldUpdate = false;
      
      // 如果是第一次获取数据
      if (this.lastTemperature === null || this.lastHumidity === null) {
        this.lastTemperature = newTemp;
        this.lastHumidity = newHumidity;
        shouldUpdate = true;
      } 
      // 检查数据是否有变化（超过阈值）
      else {
        const tempChanged = Math.abs(newTemp - this.lastTemperature) >= this.changeThreshold;
        const humChanged = Math.abs(newHumidity - this.lastHumidity) >= this.changeThreshold;
        
        if (tempChanged || humChanged) {
          this.lastTemperature = newTemp;
          this.lastHumidity = newHumidity;
          this.dataChanged = true;
          shouldUpdate = true;
        }
        
        // 检查是否达到最大更新间隔（5分钟）
        if (!shouldUpdate && currentTime - this.lastChartUpdateTime >= this.maxUpdateInterval) {
          shouldUpdate = true;
        }
      }
      
      // 如果需要更新图表
      if (shouldUpdate) {
        this.updateEnvironmentHistory();
        this.lastChartUpdateTime = currentTime;
        this.dataChanged = false;
      }
    },
    
    // 检查温度状态并处理警告
    checkTemperatureStatus(temperature) {
      // 清除防抖定时器
      if (this.highTempWarningDebounce) {
        clearTimeout(this.highTempWarningDebounce);
        this.highTempWarningDebounce = null;
      }
      
      // 设置防抖，避免短时间内多次触发
      this.highTempWarningDebounce = setTimeout(() => {
        // 温度过高
        if (temperature > this.tempNormalRange[1]) {
          // 如果还没有启动警告定时器
          if (!this.highTempWarningTimer) {
            // 立即显示一次警告
            this.showHighTempWarning(temperature);
            
            // 启动每10秒一次的警告定时器
            this.highTempWarningTimer = setInterval(() => {
              this.showHighTempWarning(temperature);
            }, 10000); // 10秒
          }
        } 
        // 温度恢复正常
        else {
          // 停止警告
          this.stopHighTempWarning();
        }
      }, 500); // 防抖延迟500毫秒
    },
    
    // 显示高温警告
    showHighTempWarning(temperature) {
      const currentTime = Date.now();
      // 避免过于频繁的警告（至少间隔2秒）
      if (currentTime - this.lastHighTempWarningTime > 2000) {
        this.showStatusMessage(`警告：温度过高！当前温度：${temperature}°C`, 'error');
        this.lastHighTempWarningTime = currentTime;
      }
    },
    
    // 停止高温警告
    stopHighTempWarning() {
      if (this.highTempWarningTimer) {
        clearInterval(this.highTempWarningTimer);
        this.highTempWarningTimer = null;
      }
    },
    
    // 初始化历史数据（5分钟间隔）
    initHistoryData() {
      const now = new Date();
      
      // 确保当前时间是有效的
      if (isNaN(now)) {
        now = new Date(); // 如果无效则重新创建
      }
      
      // 创建24个初始数据点，每个点间隔5分钟
      for (let i = 0; i < this.maxHistoryPoints; i++) {
        // 计算时间偏移（5分钟 = 300,000毫秒）
        const timeOffset = (this.maxHistoryPoints - 1 - i) * 300000;
        const time = new Date(now.getTime() - timeOffset);
        
        // 确保时间有效
        if (isNaN(time)) continue;
        
        // 处理可能的空值
        const hours = time.getHours() || 0;
        const minutes = time.getMinutes() || 0;
        
        this.timeLabels.push(
          `${hours.toString().padStart(2, '0')}:${minutes.toString().padStart(2, '0')}`
        );
        
        // 初始值为0
        this.temperatureHistory.push(0);
        this.humidityHistory.push(0);
      }
    },
    
    // 更新环境历史记录
    updateEnvironmentHistory() {
      const now = new Date();
      
      // 确保当前时间是有效的
      if (isNaN(now)) return;
      
      // 处理可能的空值
      const hours = now.getHours() || 0;
      const minutes = now.getMinutes() || 0;
      const timeLabel = `${hours.toString().padStart(2, '0')}:${minutes.toString().padStart(2, '0')}`;
      
      // 移除最旧的数据点（第一个）
      this.timeLabels.shift();
      this.temperatureHistory.shift();
      this.humidityHistory.shift();
      
      // 添加最新的数据点（最后一个）
      this.timeLabels.push(timeLabel);
      this.temperatureHistory.push(this.temperature);
      this.humidityHistory.push(this.humidity);
    },
    
    // 启动设备数据轮询（10秒）
    startDeviceDataPolling() {
      // 先立即获取一次数据
      this.fetchDeviceShadowData();
      
      // 每10秒更新一次（10000毫秒）
      this.deviceDataTimer = setInterval(() => {
        this.fetchDeviceShadowData();
      }, 10000);
    },
    
    showStatusMessage(text, type) {
      this.messageText = text;
      this.messageClass = type;
      this.showMessage = true;
      
      setTimeout(() => {
        this.showMessage = false;
      }, 3000);
    },
    
    deleteMedicine(id) {
      const medicine = this.savedMedicines.find(m => m.id === id);
      if (medicine) {
        this.medicineToDelete = id;
        this.selectedMedicineName = medicine.name;
        this.showDeleteModal = true;
      }
    },
    
    confirmDelete() {
      if (this.medicineToDelete) {
        const deleteSuccess = medicineData.deleteSavedMedicine(this.medicineToDelete);
        if (deleteSuccess) {
          this.loadSavedMedicines();
          uni.showToast({ title: '药品已删除', icon: 'success' });
        } else {
          uni.showToast({ title: '删除失败', icon: 'none' });
        }
      }
      this.showDeleteModal = false;
    },
    
    cancelDelete() {
      this.showDeleteModal = false;
    },
    
    async markAsTaken(plan) {
      if (this.isPlanTaken(plan)) return;
      try {
        await planData.addMedicationRecord(plan.planId, new Date().toISOString());
        this.planList = planData.getPlanList();
        uni.showToast({ title: '已标记为已服用' });
      } catch (error) {
        uni.showToast({ title: '标记失败', icon: 'none' });
      }
    },
    
    isPlanTaken(plan) {
      return plan.fullPlan.history?.some(
        record => record.timestamp.startsWith(this.currentDate)
      );
    },
    
    async sendPlanToDevice() {
      if (this.todayPlans.length === 0) {
        this.showStatusMessage('今日无用药计划', 'warning');
        return;
      }
      
      this.showStatusMessage('正在发送服药计划...', 'sending');
      
      try {
        const planData = {
          date: this.currentDate,
          plans: this.todayPlans
        };
        
        const result = await messageService.sendMedicationPlan(planData);
        
        if (result) {
          this.showStatusMessage('服药计划已成功发送到设备', 'success');
        } else {
          this.showStatusMessage('发送失败，请重试', 'error');
        }
      } catch (error) {
        this.showStatusMessage('发送失败: ' + error.message, 'error');
      }
    },
    
    async sendMedicinesToDevice() {
      if (this.savedMedicines.length === 0) {
        this.showStatusMessage('药箱中没有药品数据', 'warning');
        return;
      }
      
      this.showStatusMessage('正在发送药品数据...', 'sending');
      
      try {
        const medicineDataToSend = this.savedMedicines.map(medicine => ({
          id: medicine.id,
          name: medicine.name,
          specification: medicine.specification,
          productionDate: medicine.productionDate,
          expiryDate: medicine.expiryDate,
          storageConditions: medicine.storageConditions,
          description: medicine.description
        }));
        
        const result = await messageService.sendMedicineData(medicineDataToSend);
        
        if (result) {
          this.showStatusMessage('药品数据已成功发送到设备', 'success');
        } else {
          this.showStatusMessage('发送失败，请重试', 'error');
        }
      } catch (error) {
        this.showStatusMessage('发送失败: ' + error.message, 'error');
      }
    }
  },
  onLoad() {
    // 初始化历史数据（24个点，每个点间隔5分钟）
    this.initHistoryData();
    
    // 从缓存加载Token
    const cachedToken = uni.getStorageSync('huaweiCloudToken');
    if (cachedToken) {
      this.cachedToken = {
        token: cachedToken.token,
        createTime: new Date(cachedToken.createTime).getTime(),
        expireTime: new Date(cachedToken.expireTime).getTime()
      };
    }
    
    // 初始化数据变化检测
    this.lastTemperature = null;
    this.lastHumidity = null;
    this.lastChartUpdateTime = 0;
    
    this.loadSavedMedicines();
    this.loadPlanList();
    
    // 启动设备数据轮询（10秒一次）
    this.startDeviceDataPolling();
  },
  
  onUnload() {
    // 清除定时器
    if (this.deviceDataTimer) {
      clearInterval(this.deviceDataTimer);
      this.deviceDataTimer = null;
    }
    if (this.tokenTimerId) {
      clearTimeout(this.tokenTimerId);
      this.tokenTimerId = null;
    }
    
    // 清除高温警告定时器
    this.stopHighTempWarning();
    
    // 清除防抖定时器
    if (this.highTempWarningDebounce) {
      clearTimeout(this.highTempWarningDebounce);
      this.highTempWarningDebounce = null;
    }
  },
  
  onShow() {
    this.loadSavedMedicines();
    this.loadPlanList();
  }
};
</script>
<style scoped>
/* 基础容器样式 */
.container {
  display: flex;
  flex-direction: column;
  height: 100vh;
  background-color: #f5f5f5;
  position: relative;
}

/* 内容区域 - 可滚动 */
.content {
  flex: 1;
  overflow-y: auto;
  padding: 20rpx;
  box-sizing: border-box;
}

/* 顶部宣传图 */
.app-banner {
  width: 100%;
  border-radius: 12rpx;
  margin-bottom: 30rpx;
}

/* 组件间距 */
MedicineStatusCard,
BoxStatusCard,
EnvironmentChart,
MedicineManagement,
TodayPlan {
  margin-bottom: 30rpx;
}

/* 发送按钮容器 */
.send-plan-btn-container {
  margin: 40rpx 0;
  padding: 0 20rpx;
}

/* 发送按钮样式 */
.send-plan-btn {
  background-color: #007aff;
  color: white;
  border-radius: 10rpx;
  font-size: 32rpx;
  padding: 20rpx 0;
  width: 100%;
}

.send-medicine-btn {
  background-color: #34C759;
  color: white;
  border-radius: 10rpx;
  font-size: 32rpx;
  padding: 20rpx 0;
  width: 100%;
  margin-top: 20rpx;
}

/* 状态提示消息 */
.message-status {
  position: fixed;
  top: 50%;
  left: 50%;
  transform: translate(-50%, -50%);
  padding: 30rpx 60rpx;
  border-radius: 16rpx;
  background-color: rgba(0, 0, 0, 0.7);
  color: white;
  font-size: 32rpx;
  z-index: 1000;
  opacity: 0.9;
  text-align: center;
  max-width: 80%;
}

.message-status.sending {
  background-color: rgba(0, 122, 255, 0.9);
}

.message-status.success {
  background-color: rgba(40, 167, 69, 0.9);
}

.message-status.error {
  background-color: rgba(220, 53, 69, 0.9);
}

.message-status.warning {
  background-color: rgba(255, 193, 7, 0.9);
}

/* 加载状态样式 */
.loading-overlay {
  position: fixed;
  top: 0;
  left: 0;
  right: 0;
  bottom: 0;
  background-color: rgba(255, 255, 255, 0.9);
  display: flex;
  justify-content: center;
  align-items: center;
  z-index: 9999;
}

.loading {
  text-align: center;
  background-color: white;
  padding: 40rpx;
  border-radius: 20rpx;
  box-shadow: 0 4rpx 20rpx rgba(0, 0, 0, 0.1);
}

.loading-text {
  font-size: 32rpx;
  color: #333;
  margin-bottom: 30rpx;
  display: block;
}

.loading-icon {
  display: flex;
  justify-content: center;
}

.dot {
  width: 24rpx;
  height: 24rpx;
  border-radius: 50%;
  background-color: #007aff;
  margin: 0 10rpx;
  animation: bounce 1.4s infinite ease-in-out both;
}

.dot-1 {
  animation-delay: -0.32s;
}

.dot-2 {
  animation-delay: -0.16s;
}

@keyframes bounce {
  0%, 80%, 100% {
    transform: scale(0);
  }
  40% {
    transform: scale(1);
  }
}

/* 组件卡片基础样式 */
.card {
  background-color: white;
  border-radius: 16rpx;
  padding: 24rpx;
  margin-bottom: 30rpx;
  box-shadow: 0 4rpx 12rpx rgba(0, 0, 0, 0.05);
}

.card-title {
  font-size: 36rpx;
  font-weight: bold;
  color: #333;
  margin-bottom: 20rpx;
  display: block;
}
</style>