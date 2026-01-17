<template>
  <scroll-view scroll-y="true" class="scroll-container">
    <!-- 用药计划模块 -->
    <view class="plan-module card">
      <text class="module-title">用药计划</text>
      
      <view class="plan-input">
        <view class="form-item">
          <label>药品名称</label>
          <input
            v-model="newPlanMedicine"
            placeholder="请输入药品名称"
            class="input-field"
          />
        </view>
        
        <view class="form-item">
          <label>每日服用</label>
          <picker 
            :range="dailyFrequencies" 
            :value="dailyFrequencyIndex" 
            @change="onDailyFrequencyChange"
            class="time-picker"
          >
            <view class="picker-input">
              {{ dailyFrequencies[dailyFrequencyIndex] }}
              <uni-icons type="arrowdown" size="16" color="#999" />
            </view>
          </picker>
        </view>
        
        <view v-if="dailyFrequencyIndex > 0" class="frequency-times">
          <view v-for="(time, index) in getTimesForFrequency(dailyFrequencyIndex)" :key="index" class="time-item">
            <text class="time-label">时间 {{ index + 1 }}</text>
            <picker 
              mode="time" 
              :value="newPlanTimes[index]" 
              @change="(e) => onTimeChange(e, index)"
              class="time-picker"
            >
              <view class="picker-input">
                {{ newPlanTimes[index] || '点击选择时间' }}
                <uni-icons type="arrowdown" size="16" color="#999" />
              </view>
            </picker>
          </view>
        </view>
        
        <view class="form-item">
          <label>每次剂量</label>
          <input
            v-model="newPlanDosage"
            placeholder="请输入剂量"
            type="number"
            class="input-field dosage-input"
          />
          <text class="unit">粒</text>
        </view>
        
        <view class="form-item">
          <label>用药时长</label>
          <input
            v-model="newPlanDuration"
            placeholder="请输入天数"
            type="number"
            class="input-field"
          />
          <text class="unit">天</text>
        </view>
      </view>

      <button 
        @click="addPlan" 
        class="add-btn"
        :disabled="!isPlanValid"
      >
        添加计划
      </button>

      <view v-if="planList.length > 0" class="plan-list">
        <view 
          v-for="(plan, index) in planList" 
          :key="index" 
          class="plan-item"
        >
          <view class="plan-info">
            <text class="medicine-name">{{ plan.medicine }}</text>
            <text class="time">{{ formatPlanTimes(plan) }}</text>
            <text class="dosage">{{ plan.dosage }}粒/次</text>
            <text class="duration">{{ plan.duration }}天</text>
            <text class="start-date">开始日期：{{ plan.startDate }}</text>
          </view>
          <button 
            @click="deletePlan(index)" 
            class="delete-btn"
          >
            删除
          </button>
        </view>
      </view>
      <view v-else class="empty-tip">暂无用药计划</view>
    </view>

    <!-- 用药提醒模块 -->
    <view class="reminder-module card">
      <text class="module-title">用药提醒</text>
      
      <view class="reminder-settings">
        <view class="setting-item">
          <text class="setting-label">提醒方式</text>
          <picker 
            :range="reminderTypes" 
            :value="reminderTypeIndex" 
            @change="onReminderTypeChange"
            class="picker"
          >
            <view class="picker-value">
              {{ reminderTypes[reminderTypeIndex] }}
              <uni-icons type="arrowdown" size="16" color="#999" />
            </view>
          </picker>
        </view>
        
        <view class="setting-item">
          <text class="setting-label">提醒提前量</text>
          <picker 
            :range="reminderAdvanceTimes" 
            :value="reminderAdvanceTimeIndex" 
            @change="onReminderAdvanceTimeChange"
            class="picker"
          >
            <view class="picker-value">
              {{ reminderAdvanceTimes[reminderAdvanceTimeIndex] }}
              <uni-icons type="arrowdown" size="16" color="#999" />
            </view>
          </picker>
        </view>
        
        <view class="switch-item">
          <text class="switch-label">声音提醒</text>
          <switch 
            :checked="soundReminder" 
            @change="onSoundReminderChange"
          />
        </view>
        
        <view class="switch-item">
          <text class="switch-label">启用提醒</text>
          <switch 
            :checked="isReminderEnabled" 
            @change="onReminderStatusChange"
          />
        </view>
      </view>
    </view>

    <button 
      @click="saveSettings" 
      class="save-btn"
      :disabled="isSaving || planList.length === 0"
    >
      {{ isSaving ? '保存中...' : '保存设置' }}
    </button>
  </scroll-view>
</template>

<script>
import planData from '@/utils/plandata.js';

export default {
  data() {
    return {
      // 用药计划相关
      newPlanMedicine: '',
      newPlanDosage: '',
      newPlanDuration: '',
      dailyFrequencies: ['请选择', '一日一次', '一日两次', '一日三次'],
      dailyFrequencyIndex: 0,
      newPlanTimes: ['', '', ''],
      planList: [],
      
      // 用药提醒相关
      reminderTypes: ['仅APP提醒'], // 默认非App平台选项
      reminderTypeIndex: 0,
      reminderAdvanceTimes: ['不提前', '提前5分钟', '提前10分钟', '提前15分钟', '提前30分钟', '提前1小时'],
      reminderAdvanceTimeIndex: 2,
      soundReminder: true,
      isReminderEnabled: true,
      
      // 保存状态
      isSaving: false,
      
      // 数据加载状态
      isDataLoaded: false,
      
      // 通知调度相关
      scheduledNotifications: {},
      platformSupportsNotification: false,
      
      // API支持状态
      hasPermissionApi: false
    };
  },
  computed: {
    isPlanValid() {
      if (!this.newPlanMedicine || !this.newPlanDosage || !this.newPlanDuration || this.dailyFrequencyIndex === 0) {
        return false;
      }
      
      for (let i = 0; i < this.dailyFrequencyIndex; i++) {
        if (!this.newPlanTimes[i]) {
          return false;
        }
      }
      
      return true;
    }
  },
  onLoad() {
    this.checkPlatformSupport();
    this.loadSavedData();
    
    // 延迟注册通知事件（确保plus对象已加载）
    if (this.platformSupportsNotification) {
      setTimeout(() => {
        this.checkNotificationPermission();
        this.handleNotificationClick();
      }, 1000);
    }
  },
  methods: {
    // 检测是否为APP平台
    isAppPlatform() {
      try {
        return uni.getSystemInfoSync().platform === 'app-plus';
      } catch (e) {
        console.error('平台检测失败:', e);
        return false;
      }
    },
    
    // 安全调用uni API
    safeCall(api, params = {}) {
      if (typeof uni[api] !== 'function') {
        console.warn(`${api} 方法不可用`);
        return Promise.reject(new Error(`${api} 方法不可用`));
      }
      
      return new Promise((resolve, reject) => {
        uni[api]({
          ...params,
          success: resolve,
          fail: reject
        });
      });
    },
    
    async loadSavedData() {
      try {
        const savedPlans = await planData.getPlanList();
        if (savedPlans && Array.isArray(savedPlans)) {
          this.planList = savedPlans.map(plan => ({
            ...plan,
            startDate: plan.startDate || new Date().toISOString().split('T')[0]
          }));
        } else {
          this.planList = [];
        }
        
        const reminderSettings = await planData.getReminderSettings();
        if (reminderSettings) {
          this.reminderTypeIndex = this.platformSupportsNotification 
            ? reminderSettings.reminderTypeIndex 
            : 0;
          this.reminderAdvanceTimeIndex = reminderSettings.reminderAdvanceTimeIndex;
          this.soundReminder = reminderSettings.soundReminder;
          this.isReminderEnabled = reminderSettings.isReminderEnabled;
        }
        
        // 加载后重新调度通知
        if (this.isReminderEnabled && this.platformSupportsNotification) {
          this.scheduleAllNotifications();
        }
        
        this.isDataLoaded = true;
      } catch (error) {
        console.error('加载保存的数据失败:', error);
        this.isDataLoaded = true;
        uni.showToast({ 
          title: '加载数据失败，请稍后重试', 
          icon: 'none' 
        });
      }
    },
    
    // 检查平台支持和API可用性
    checkPlatformSupport() {
      try {
        const systemInfo = uni.getSystemInfoSync();
        this.platformSupportsNotification = systemInfo.platform === 'app-plus';
        
        // 检查权限相关API是否可用
        this.hasPermissionApi = typeof uni.getSetting === 'function' && 
                               typeof uni.requestPermission === 'function';
        
        // 动态调整提醒方式选项
        if (this.platformSupportsNotification) {
          this.reminderTypes = ['仅APP提醒', 'APP+系统通知', 'APP+本地推送', '全部开启'];
          this.reminderTypeIndex = 2;
          
          // 检查plus.push是否可用
          setTimeout(() => {
            if (typeof plus === 'undefined' || !plus.push) {
              this.platformSupportsNotification = false;
              console.warn('plus.push 不可用，当前App环境不支持推送');
              uni.showToast({
                title: '当前环境不支持本地通知',
                icon: 'none'
              });
            }
          }, 1000);
        } else {
          // 非App平台使用简化逻辑
          this.reminderTypes = ['仅APP提醒'];
          this.reminderTypeIndex = 0;
        }
      } catch (e) {
        console.error('平台支持检测失败:', e);
        this.platformSupportsNotification = false;
      }
    },
    
    onDailyFrequencyChange(e) {
      this.dailyFrequencyIndex = parseInt(e.detail.value);
      this.newPlanTimes = ['', '', ''];
    },
    
    onTimeChange(e, index) {
      this.newPlanTimes[index] = e.detail.value;
    },
    
    getTimesForFrequency(index) {
      return Array(index).fill('');
    },
    
    formatPlanTimes(plan) {
      if (plan.times.length === 1) {
        return `每日 ${plan.times[0]}`;
      } else if (plan.times.length === 2) {
        return `每日 ${plan.times[0]} 和 ${plan.times[1]}`;
      } else if (plan.times.length === 3) {
        return `每日 ${plan.times[0]}、${plan.times[1]} 和 ${plan.times[2]}`;
      }
      return '';
    },
    
    addPlan() {
      if (!this.isPlanValid) {
        uni.showToast({ title: '请填写完整计划信息', icon: 'none' });
        return;
      }
      
      const times = this.newPlanTimes.slice(0, this.dailyFrequencyIndex);
      const newPlan = {
        id: Date.now().toString(),
        medicine: this.newPlanMedicine,
        times: times,
        dosage: this.newPlanDosage,
        duration: this.newPlanDuration,
        frequencyText: this.dailyFrequencies[this.dailyFrequencyIndex],
        history: [],
        startDate: new Date().toISOString().split('T')[0]
      };
      
      this.planList.push(newPlan);
      this.resetPlanForm();
      uni.showToast({ title: '计划已添加' });
      
      // 如果提醒已启用，为新计划调度通知
      if (this.isReminderEnabled && this.platformSupportsNotification) {
        const today = new Date().toISOString().split('T')[0];
        newPlan.times.forEach(time => {
          const dateTime = `${today}T${time}:00`;
          this.scheduleLocalNotification(newPlan, dateTime, this.reminderAdvanceTimeIndex);
        });
      }
    },
    
    resetPlanForm() {
      this.newPlanMedicine = '';
      this.newPlanDosage = '';
      this.newPlanDuration = '';
      this.dailyFrequencyIndex = 0;
      this.newPlanTimes = ['', '', ''];
    },
    
    deletePlan(index) {
      const plan = this.planList[index];
      this.planList.splice(index, 1);
      
      // 取消该计划的所有通知
      if (this.platformSupportsNotification) {
        Object.keys(this.scheduledNotifications).forEach(id => {
          if (this.scheduledNotifications[id].planId === plan.id) {
            delete this.scheduledNotifications[id];
          }
        });
        // 重新调度剩余通知
        this.scheduleAllNotifications();
      }
      
      uni.showToast({ title: '计划已删除' });
    },
    
    onReminderTypeChange(e) {
      this.reminderTypeIndex = e.detail.value;
      // 非App平台强制使用仅APP提醒
      if (!this.platformSupportsNotification) {
        this.reminderTypeIndex = 0;
      }
    },
    
    onReminderAdvanceTimeChange(e) {
      this.reminderAdvanceTimeIndex = e.detail.value;
      // 重新调度所有通知
      if (this.isReminderEnabled && this.platformSupportsNotification) {
        this.scheduleAllNotifications();
      }
    },
    
    onSoundReminderChange(e) {
      this.soundReminder = e.detail.value;
      // 重新调度所有通知
      if (this.isReminderEnabled && this.platformSupportsNotification) {
        this.scheduleAllNotifications();
      }
    },
    
    onReminderStatusChange(e) {
      this.isReminderEnabled = e.detail.value;
      if (this.isReminderEnabled) {
        if (this.platformSupportsNotification) {
          this.checkNotificationPermission();
          this.scheduleAllNotifications();
        } else {
          // 非App平台提示
          uni.showToast({
            title: '当前平台仅支持APP内提醒',
            icon: 'none'
          });
        }
      } else if (this.platformSupportsNotification) {
        this.cancelAllLocalNotifications();
      }
    },
    
    // 检查通知权限
    async checkNotificationPermission() {
      if (!this.platformSupportsNotification || !this.hasPermissionApi) return;
      
      try {
        const res = await this.safeCall('getSetting');
        if (!res.authSetting['scope.notification']) {
          const permissionRes = await this.safeCall('requestPermission', { 
            scope: 'scope.notification' 
          });
          
          if (!permissionRes.authSetting['scope.notification']) {
            console.log('用户未授予通知权限');
            uni.showModal({
              title: '权限申请',
              content: '为了及时提醒您用药，请在设置中开启通知权限',
              success: (res) => {
                if (res.confirm) {
                  this.safeCall('openSetting');
                } else {
                  // 禁用提醒功能
                  this.isReminderEnabled = false;
                  uni.showToast({
                    title: '未开启通知权限，提醒功能将无法使用',
                    icon: 'none'
                  });
                }
              }
            });
          }
        }
      } catch (e) {
        console.error('权限检查失败:', e);
      }
    },
    
    // 创建本地通知（使用plus.push API，仅App平台）
    scheduleLocalNotification(plan, time, advanceIndex) {
      if (!this.platformSupportsNotification || typeof plus === 'undefined' || !plus.push) {
        console.warn('跳过通知：当前平台不支持');
        return;
      }
      
      try {
        // 获取提前时间（分钟）
        const advanceMinutes = [0, 5, 10, 15, 30, 60][advanceIndex] || 0;
        
        // 计算提醒时间
        const planTime = new Date(time);
        const reminderTime = new Date(planTime.getTime() - advanceMinutes * 60 * 1000);
        
        // 确保提醒时间在当前时间之后
        const now = new Date();
        if (reminderTime <= now) {
          reminderTime.setDate(reminderTime.getDate() + 1);
        }

        // 生成唯一通知ID
        const notificationId = `${plan.id}_${Date.parse(time)}`;

        // 创建本地通知
        plus.push.createMessage(
          `${plan.medicine} 该吃药了，每次${plan.dosage}粒`,
          JSON.stringify({ 
            planId: plan.id, 
            time: time,
            notificationId: notificationId
          }),
          {
            title: '用药提醒',
            when: reminderTime.getTime(),
            sound: this.soundReminder ? 'system' : '',
            vibrate: this.soundReminder ? [500, 300, 500] : [],
            // Android特有配置
            channelId: 'medicine_reminder',
            channelName: '用药提醒',
            // iOS特有配置
            badge: 1,
            threadIdentifier: 'medicine_reminder'
          }
        );

        console.log(`通知创建成功: ${notificationId}`);
        this.recordScheduledNotification(notificationId, plan, time);

      } catch (e) {
        console.error(`创建通知失败: ${e.message}`);
      }
    },
    
    // 记录已调度的通知
    recordScheduledNotification(id, plan, time) {
      if (!this.scheduledNotifications) {
        this.scheduledNotifications = {};
      }
      
      this.scheduledNotifications[id] = {
        planId: plan.id,
        time: time,
        reminderTime: new Date(time).getTime()
      };
    },
    
    // 取消所有已调度的通知
    cancelAllLocalNotifications() {
      if (!this.platformSupportsNotification || typeof plus === 'undefined' || !plus.push) {
        return;
      }
      
      try {
        plus.push.clear();
        console.log('所有通知已取消');
        this.scheduledNotifications = {};
      } catch (e) {
        console.error('取消通知失败:', e);
      }
    },
    
    // 为所有计划调度通知
    scheduleAllNotifications() {
      if (!this.platformSupportsNotification || typeof plus === 'undefined' || !plus.push) {
        return;
      }
      
      try {
        this.cancelAllLocalNotifications();
        
        if (!this.isReminderEnabled) return;
        
        const now = new Date();
        const today = now.toISOString().split('T')[0];
        
        // 调度未来7天的通知
        for (let dayOffset = 0; dayOffset < 7; dayOffset++) {
          const currentDate = new Date(now);
          currentDate.setDate(now.getDate() + dayOffset);
          const currentDateStr = currentDate.toISOString().split('T')[0];
          
          this.planList.forEach(plan => {
            // 只处理未结束的计划
            const endDate = new Date(plan.startDate);
            endDate.setDate(endDate.getDate() + parseInt(plan.duration));
            const endDateStr = endDate.toISOString().split('T')[0];
            
            if (currentDateStr >= plan.startDate && currentDateStr <= endDateStr) {
              plan.times.forEach(time => {
                // 构建完整时间
                const dateTime = `${currentDateStr}T${time}:00`;
                this.scheduleLocalNotification(plan, dateTime, this.reminderAdvanceTimeIndex);
              });
            }
          });
        }
      } catch (e) {
        console.error('调度通知时发生错误:', e);
        uni.showToast({
          title: '通知功能不可用',
          icon: 'none'
        });
      }
    },
    
    // 处理通知点击事件
    handleNotificationClick() {
      if (!this.platformSupportsNotification || typeof plus === 'undefined' || !plus.push) {
        return;
      }
      
      try {
        // 点击通知事件
        plus.push.addEventListener('click', (msg) => {
          // 解析通知数据
          let payload = {};
          try {
            payload = JSON.parse(msg.payload);
          } catch (e) {
            console.error('解析通知数据失败:', e);
            return;
          }

          // 跳转到用药页面
          this.safeCall('navigateTo', { url: '/pages/medication/medication' });

          // 记录历史
          if (payload.planId) {
            const planIndex = this.planList.findIndex(p => p.id === payload.planId);
            if (planIndex !== -1) {
              this.planList[planIndex].history.push({
                time: new Date().toISOString(),
                status: 'taken',
                notificationId: payload.notificationId || ''
              });
              planData.savePlanList(this.planList);
            }
          }
        });

        // 接收通知事件（前台时）
        plus.push.addEventListener('receive', (msg) => {
          console.log('收到通知:', msg);
          this.safeCall('showToast', {
            title: `用药提醒: ${msg.content}`,
            icon: 'none'
          });
        });
      } catch (e) {
        console.error('注册通知事件失败:', e);
      }
    },
    
    async saveSettings() {
      if (this.planList.length === 0) {
        uni.showToast({ title: '请至少添加一个用药计划', icon: 'none' });
        return;
      }
      
      this.isSaving = true;
      try {
        await planData.savePlanList(this.planList);
        
        const reminderSettings = {
          reminderTypeIndex: this.reminderTypeIndex,
          reminderAdvanceTimeIndex: this.reminderAdvanceTimeIndex,
          soundReminder: this.soundReminder,
          isReminderEnabled: this.isReminderEnabled
        };
        await planData.saveReminderSettings(reminderSettings);
        
        // 保存设置后重新调度所有通知
        if (this.isReminderEnabled && this.platformSupportsNotification) {
          this.scheduleAllNotifications();
        } else if (this.platformSupportsNotification) {
          this.cancelAllLocalNotifications();
        }
        
        uni.showToast({ title: '设置已保存' });
        
        setTimeout(() => {
          uni.navigateBack();
        }, 1500);
      } catch (error) {
        console.error('保存设置失败:', error);
        uni.showToast({ title: '保存失败，请重试', icon: 'none' });
      } finally {
        this.isSaving = false;
      }
    }
  }
};
</script>

<style scoped>
/* 保持原有样式不变 */
.scroll-container {
  height: 100vh;
  background-color: #f8f8f8;
  padding: 20rpx;
}

.card {
  background: #ffffff;
  border-radius: 16rpx;
  padding: 30rpx;
  margin-bottom: 30rpx;
  box-shadow: 0 2rpx 12rpx rgba(0, 0, 0, 0.05);
}

.module-title {
  display: block;
  font-size: 32rpx;
  font-weight: 500;
  color: #333;
  margin-bottom: 30rpx;
  padding-bottom: 20rpx;
  border-bottom: 1rpx solid #eee;
}

.plan-input {
  background: #f8f8f8;
  border-radius: 12rpx;
  padding: 20rpx;
  margin: 20rpx 0;
}

.form-item {
  display: flex;
  align-items: center;
  margin-bottom: 20rpx;
}

.form-item label {
  width: 140rpx;
  font-size: 28rpx;
  color: #333;
}

.input-field {
  flex: 1;
  height: 80rpx;
  padding: 0 20rpx;
  border: 1rpx solid #e5e5e5;
  border-radius: 8rpx;
  font-size: 28rpx;
}

.time-picker {
  flex: 1;
}

.picker-input {
  height: 80rpx;
  padding: 0 20rpx;
  border: 1rpx solid #e5e5e5;
  border-radius: 8rpx;
  display: flex;
  align-items: center;
  justify-content: space-between;
  color: #333;
  font-size: 28rpx;
}

.dosage-input {
  padding-right: 80rpx;
}

.unit {
  position: absolute;
  right: 20rpx;
  color: #999;
  font-size: 24rpx;
}

.add-btn {
  height: 88rpx;
  line-height: 88rpx;
  font-size: 32rpx;
  border-radius: 12rpx;
  margin-top: 10rpx;
  background: #007aff;
  color: white;
}

.add-btn[disabled] {
  background: #cccccc;
  color: #666;
}

.plan-list {
  margin-top: 30rpx;
}

.plan-item {
  display: flex;
  justify-content: space-between;
  align-items: center;
  padding: 20rpx 0;
  border-bottom: 1rpx solid #eee;
}

.plan-info {
  flex: 1;
}

.medicine-name {
  font-size: 32rpx;
  color: #333;
  font-weight: 500;
}

.time {
  font-size: 26rpx;
  color: #007aff;
}

.dosage, .duration {
  font-size: 24rpx;
  color: #666;
  margin-left: 16rpx;
}

.start-date {
  font-size: 24rpx;
  color: #666;
  margin-left: 16rpx;
  display: block;
  margin-top: 8rpx;
}

.delete-btn {
  color: #ff3b30;
  font-size: 28rpx;
  padding: 10rpx 20rpx;
}

.empty-tip {
  text-align: center;
  padding: 40rpx 0;
  color: #999;
  font-size: 28rpx;
}

.frequency-times {
  margin-top: 20rpx;
  padding: 10rpx 0;
  background: #ffffff;
  border-radius: 8rpx;
}

.time-item {
  display: flex;
  align-items: center;
  margin-bottom: 15rpx;
}

.time-label {
  width: 140rpx;
  font-size: 26rpx;
  color: #666;
}

.reminder-settings {
  margin-top: 20rpx;
}

.setting-item, .switch-item {
  display: flex;
  align-items: center;
  justify-content: space-between;
  padding: 25rpx 0;
  border-bottom: 1rpx solid #eee;
}

.setting-label, .switch-label {
  font-size: 28rpx;
  color: #333;
}

.picker-value {
  display: flex;
  align-items: center;
  color: #666;
  font-size: 28rpx;
}

.save-btn {
  height: 88rpx;
  line-height: 88rpx;
  font-size: 32rpx;
  border-radius: 12rpx;
  margin-top: 20rpx;
  background: #007aff;
  color: white;
}

.save-btn[disabled] {
  background: #cccccc;
  color: #666;
}
</style>