<template>
  <view class="medicine-list card">
    <view class="list-header">
      <text class="card-title">药品管理</text>
    </view>
    <view 
      v-for="medicine in medicines" 
      :key="medicine.id" 
      class="medicine-item"
    >
      <view class="medicine-info">
        <text class="medicine-name">{{medicine.name}}</text>
        <text class="medicine-detail">位置: {{medicine.storageLocation}} | 剩余: {{medicine.quantity}}片</text>
        <text class="medicine-expiry" :class="getExpiryStatus(medicine.expiryDate)">
          {{formatDate(medicine.expiryDate)}}
        </text>
      </view>
      <button 
        class="delete-btn" 
        @click="$emit('delete', medicine.id)"
      >
        <uni-icons type="trash" size="28" color="#F56C6C" />
        <text class="delete-text">删除</text>
      </button>
    </view>
  </view>
</template>

<script>
export default {
  props: {
    medicines: Array
  },
  methods: {
    formatDate(dateString) {
      return dateString;
    },
    getExpiryStatus(expiryDate) {
      const today = new Date();
      const expiry = new Date(expiryDate);
      if (expiry < today) return 'expired';
      const diffDays = Math.ceil((expiry - today) / (1000 * 60 * 60 * 24));
      return diffDays <= 30 ? 'expiring-soon' : 'normal';
    }
  }
}
</script>

<style scoped>
.medicine-list {
  .medicine-item {
    padding: 28rpx 0;
    border-bottom: 1rpx solid #eee;
    display: flex;
    align-items: center;
    justify-content: space-between;
    
    &:last-child {
      border-bottom: none;
    }
  }
  
  .medicine-info {
    flex: 1;
    min-width: 0;
  }
  
  .medicine-name {
    font-size: 32rpx;
    color: #303133;
    font-weight: 500;
    margin-bottom: 8rpx;
  }
  
  .medicine-detail {
    font-size: 26rpx;
    color: #909399;
    margin-bottom: 4rpx;
  }
  
  .medicine-expiry {
    font-size: 24rpx;
    padding: 4rpx 16rpx;
    border-radius: 16rpx;
    display: inline-block;
    margin-top: 4rpx;
  }
  
  .normal {
    background: rgba(#67C23A, 0.1);
    color: #67C23A;
  }
  
  .expiring-soon {
    background: rgba(#E6A23C, 0.1);
    color: #E6A23C;
  }
  
  .expired {
    background: rgba(#F56C6C, 0.1);
    color: #F56C6C;
  }
  
  .delete-btn {
    background: none;
    border: none;
    padding: 12rpx 20rpx;
    margin-left: 20rpx;
    display: flex;
    align-items: center;
    gap: 8rpx;
    border-radius: 16rpx;
    transition: background 0.3s;

    &:hover {
      background: #fef0f0;
    }

    .delete-text {
      font-size: 24rpx;
      color: #F56C6C;
    }
  }
}
</style>