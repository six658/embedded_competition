<template>
    <view class="body">
        <!-- 添加包裹容器并继承背景色 -->
        <view class="content-container"> 
            <view class="video">
                <image src="../../static/floor.jpg"></image>
            </view>
            <view>
                <button class="check">查看摄像</button>
            </view>
        </view>
    </view>
</template>

<script>
    export default {
        data() {
            return {
                
            };
        },
        methods: {
            check() {
                
            }
        }
    }
</script>

<style lang="scss">
    .body {
        height: 100vh;
        width: 750rpx;
        background-color: #E8FFE8;
    }
    /* 新增容器样式，继承背景色 */
    .content-container {
        background-color: inherit; /* 继承 .body 背景色 */
        padding: 20rpx;
    }
    .video {
        width: 700rpx;
        height: 450rpx;
        border: 2px solid #24613b;
        border-radius: 25rpx;
        margin-top: 30rpx;
        display: flex;
        justify-content: center;
        align-items: center;
        margin-left: auto;
        margin-right: auto;
        image {
            max-width: 100%;
            max-height: 100%;
        }
    }
    .check {
        background-color: #9DF3C4;
        color: #000;
        border: none;
        border-radius: 20rpx;
        padding: 15rpx 30rpx;
        margin-top: 20rpx;
    }
</style>