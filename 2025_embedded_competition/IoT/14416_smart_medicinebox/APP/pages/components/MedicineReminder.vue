<template>
  <view v-if="visible" class="reminder-overlay">
    <view class="reminder-modal">
      <!-- 顶部标题 -->
      <view class="reminder-header">
        <text class="reminder-title">用药提醒</text>
      </view>
      
      <!-- 内容区域 -->
      <view class="reminder-content">
        <text class="medicine-name">{{ medicineName }}</text>
        <view class="medicine-details">
          <text>时间：{{ planTime }}</text>
          <text>剂量：{{ dosage }}</text>
        </view>
        <text class="reminder-message">该吃药啦！请按时服用药品以保证治疗效果</text>
      </view>
      
      <!-- 操作按钮 -->
      <view class="reminder-actions">
        <button class="later-btn" @click="onLater">稍后提醒</button>
        <button class="taken-btn" @click="onTaken">已服用</button>
      </view>
    </view>
  </view>
</template>

<script>
export default {
  props: {
    visible: {
      type: Boolean,
      default: false
    },
    medicineName: {
      type: String,
      default: ''
    },
    planTime: {
      type: String,
      default: ''
    },
    dosage: {
      type: String,
      default: ''
    },
    planId: {
      type: String,
      default: ''
    }
  },
  methods: {
    // 点击"稍后提醒"按钮
    onLater() {
      this.$emit('later', this.planId);
    },
    
    // 点击"已服用"按钮
    onTaken() {
      this.$emit('taken', this.planId);
    }
  }
};
</script>

<style scoped>
/* 背景遮罩 */
.reminder-overlay {
  position: fixed;
  top: 0;
  left: 0;
  right: 0;
  bottom: 0;
  background-color: rgba(0, 0, 0, 0.5);
  display: flex;
  justify-content: center;
  align-items: center;
  z-index: 9999;
}

/* 弹窗主体 */
.reminder-modal {
  width: 80%;
  background-color: white;
  border-radius: 20rpx;
  overflow: hidden;
}

/* 标题栏 */
.reminder-header {
  background-color: #007aff;
  padding: 30rpx;
  text-align: center;
}

.reminder-title {
  color: white;
  font-size: 36rpx;
  font-weight: bold;
}

/* 内容区域 */
.reminder-content {
  padding: 40rpx 30rpx;
  text-align: center;
}

.medicine-name {
  font-size: 38rpx;
  font-weight: bold;
  color: #333;
  display: block;
  margin-bottom: 30rpx;
}

.medicine-details {
  display: flex;
  justify-content: space-around;
  margin-bottom: 30rpx;
  font-size: 30rpx;
  color: #666;
}

.reminder-message {
  font-size: 28rpx;
  color: #888;
  line-height: 1.5;
}

/* 操作按钮 */
.reminder-actions {
  display: flex;
  border-top: 1px solid #eee;
}

.later-btn, .taken-btn {
  flex: 1;
  padding: 25rpx 0;
  font-size: 32rpx;
  border-radius: 0;
  border: none;
  margin: 0;
}

.later-btn {
  background-color: #f5f5f5;
  color: #333;
}

.taken-btn {
  background-color: #007aff;
  color: white;
}
</style>