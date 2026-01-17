<template>
  <view class="card today-plan">
    <view class="section-title">
      <uni-icons type="calendar-check" size="20"></uni-icons>
      <text class="title-text">今日用药计划</text>
	  
	   <!-- 添加发送按钮 -->
	        <view class="send-icon" @click.stop="$emit('send-plan')">
	          <uni-icons type="paperplane" size="20" color="#4a90e2"></uni-icons>
	        </view>
    </view>
	
    <view v-if="plans.length > 0" class="plan-list">
      <view 
        v-for="(plan, index) in plans" 
        :key="plan.id" 
        class="plan-item"
        @click="markAsTaken(plan)"
      >
        <view class="plan-info">
          <text class="medicine">{{ plan.medicine }}</text>
          <view class="time-dose">
            <text class="time">{{ formatTimeRange(plan) }}</text>
            <text class="dose">{{ plan.dosage }}粒/次</text>
          </view>
        </view>
        <view class="status-container">
          <view class="status-badges">
            <text v-if="isReminded(plan) && !isPlanTaken(plan)" class="status-badge reminded">已提醒</text>
            <text v-if="isPlanTaken(plan)" class="status-badge taken">已服用</text>
          </view>
          <view class="status-indicator">
            <uni-icons 
              :type="isPlanTaken(plan) ? 'checkmarkempty' : 'circle'" 
              :color="isPlanTaken(plan) ? '#67C23A' : '#909399'" 
              size="24"
            />
          </view>
        </view>
      </view>
    </view>

    <view v-else class="empty-tip">
      <text>今日没有用药计划</text>
      <text class="sub-tip">请到用药计划页面添加</text>
    </view>
  </view>
</template>

<script>
export default {
  props: {
    plans: Array,
    currentDate: String
  },
  methods: {
    isReminded(plan) {
      const now = new Date();
      const planTime = new Date(`${this.currentDate}T${plan.time}`);
      return now >= planTime && !this.isPlanTaken(plan);
    },
    isPlanTaken(plan) {
      return plan.fullPlan.history?.some(
        record => record.timestamp.startsWith(this.currentDate)
      );
    },
    formatTimeRange(plan) {
      return `今日 ${plan.time}`;
    },
    markAsTaken(plan) {
      this.$emit('mark-taken', plan);
    }
  }
}
</script>

<style scoped>
.today-plan {
  .plan-item {
    padding: 24rpx 0;
    display: flex;
    align-items: center;
    justify-content: space-between;
    border-bottom: 1rpx solid #eee;
    
    &:last-child {
      border-bottom: none;
    }
    
    .status-container {
      display: flex;
      align-items: center;
      gap: 16rpx;
      margin-left: 20rpx;
    }
    
    .status-badges {
      display: flex;
      flex-direction: column;
      align-items: flex-end;
      gap: 8rpx;
    }
    
    .status-badge {
      font-size: 24rpx;
      padding: 4rpx 12rpx;
      border-radius: 16rpx;
      white-space: nowrap;
      min-width: 80rpx;
      text-align: center;
      
      &.taken {
        background: rgba(#67C23A, 0.1);
        color: #67C23A;
      }
      
      &.reminded {
        background: rgba(#409EFF, 0.1);
        color: #409EFF;
      }
    }
    
    .status-indicator {
      width: 48rpx;
      display: flex;
      justify-content: flex-end;
    }
  }
  
  .plan-info {
    flex: 1;
    min-width: 0;
  }
  
  .medicine {
    font-size: 30rpx;
    color: #303133;
    font-weight: 500;
  }
  
  .time-dose {
    margin-top: 8rpx;
    display: flex;
    align-items: center;
  }
  
  .time {
    font-size: 26rpx;
    color: #409EFF;
    margin-right: 20rpx;
  }
  
  .dose {
    font-size: 26rpx;
    color: #909399;
  }
  
  .empty-tip {
    padding: 40rpx 0;
    text-align: center;
    color: #909399;
    
    .sub-tip {
      display: block;
      font-size: 24rpx;
      margin-top: 12rpx;
      color: #909399;
    }
  }
}

</style>