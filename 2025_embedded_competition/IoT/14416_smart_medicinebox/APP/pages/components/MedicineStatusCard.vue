<template>
  <view class="card">
    <view class="section-title">
      <uni-icons type="pills" size="20"></uni-icons>
      <text class="title-text">药品状态</text>
    </view>
    <uni-list>
      <uni-list-item 
        v-for="medicine in medicines" 
        :key="medicine.id" 
        :title="medicine.name" 
        :note="'剩余量：'+ medicine.quantity +'片 | 有效期至：'+ medicine.expiryDate" 
      />
    </uni-list>
  </view>
</template>

<script>
export default {
  props: {
    medicines: Array
  }
}
</script>

<style scoped>
.section-title {
  display: flex;
  align-items: center;
  margin-bottom: 32rpx;
  
  .uni-icons {
    background: #409EFF;
    padding: 12rpx;
    border-radius: 8rpx;
    color: white;
  }
  
  .title-text {
    font-size: 34rpx;
    font-weight: 600;
    color: #303133;
    margin-left: 16rpx;
  }
}
</style>