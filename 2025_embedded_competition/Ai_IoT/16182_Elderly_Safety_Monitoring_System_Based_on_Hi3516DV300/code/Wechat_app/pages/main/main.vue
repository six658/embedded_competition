<template>
    <view class="body">
        <!-- 无设备时显示空状态 -->
        <u-empty text="无设备" mode="list" v-if="devices.length === 0"></u-empty>
        <!-- 有设备时显示滑动容器 -->
        <swiper class="swiper" v-else :current="current" @change="changeswiper">
            <swiper-item v-for="(item, index) in devices" :key="item.deviceId">
                <!-- 标题和摄像头图标容器 -->
                <view class="header-row">
                    <text class="page-title" style="color: #62D2A2;">老人卫士</text>
                    <view class="camera" @click="checkcamera">
                        <image src="/static/camera.png" class="camera-cion"></image>
                    </view>
                </view>
                <view class="page-container">
                    <!-- 头部天气信息 -->
                    <view class="header-container">
                        <view class="header-air">
                            <view>空气质量-良</view>
                            <view>河南-郑州市</view>
                        </view>
                        <view class="header-title">
                            <view>60</view>
                            <view>晴</view>
                        </view>
                        <view class="header-ad">今天天气真好</view>
                    </view>
                    <!-- 设备数据部分 -->
                    <view class="data-container">
                        <!-- 设备名称 -->
                        <view class="data-card">
                            <image class="data-card_icon" src="" />
                            <view>
                                <view class="data-card_title">设备名称:</view>
                                <view class="data-card_value">{{item.name}}</view>
                            </view>
                        </view>
                        <!-- 设备位置 -->
                        <view class="data-card">
                            <image class="data-card_icon" src="" />
                            <view>
                                <view class="data-card_title">设备位置:</view>
                                <view class="data-card_value2">{{item.pos}}</view>
                            </view>
                        </view>
                        <!-- 当前状态 -->
                        <view class="data-card">
                            <image class="data-card_icon" src="/static/status.png" />
                            <view>
                                <view class="data-card_title">当前状态:</view>
                                <!-- <view class="data-card_value">{{status}}</view> -->
								<view class="data-card_value">正常</view>
                            </view>
                        </view>
                        <!-- 温度 -->
                        <view class="data-card" @longpress='handleLongPress' data-name='longpress'>
                            <image class="data-card_icon" src="/static/warm.png" />
                            <view>
                                <view class="data-card_title">温度:</view>
                                <view class="data-card_value">{{temperature}}</view>
								<!-- <view class="data-card_value">26</view> -->
                            </view>
                        </view>
                        <!-- 有害气体 -->
                        <view class="data-card">
                            <image class="data-card_icon" src="/static/gas.png" />
                            <view>
                                <view class="data-card_title">有害气体:</view>
                                <view class="data-card_value">{{mq2}}</view>
								<!-- <view class="data-card_value">337</view> -->
                            </view>
                        </view>
                        <!-- 湿度 -->
                        <view class="data-card">
                            <image class="data-card_icon" src="/static/hum.png" />
                            <view>
                                <view class="data-card_title">湿度:</view>
                                <view class="data-card_value">{{humidity}}</view>
								<!-- <view class="data-card_value">38</view> -->
                            </view>
                        </view>
						
						<view class="data-card">
						    <image class="data-card_icon" src="/static/hum.png" />
						    <view>
						        <view class="data-card_title">心率:</view>
						        <view class="data-card_value">{{hr}}</view>
								<!-- <view class="data-card_value">38</view> -->
						    </view>
						</view>
						
						<view class="data-card">
						    <image class="data-card_icon" src="/static/hum.png" />
						    <view>
						        <view class="data-card_title">血氧:</view>
						        <view class="data-card_value">{{spo2}}</view>
								<!-- <view class="data-card_value">38</view> -->
						    </view>
						</view>
                    </view>
                </view>
            </swiper-item>
        </swiper>
    </view>
</template>

<script>
import card from '@/components/data/data.vue';
import { methods } from '../../uni_modules/uview-ui/libs/mixin/mixin';
const { baseUrl } = require('../../static/config.js');
let timer = '';

export default {
    components: {
        card
    },
    data() {
        return {
            tk: '',
            devices: [],
            current: 0,
            temperature: '',
            humidity: '',
            mq2: '',
			hr: '',
			spo2: '',
            status: '正常'
        };
    },
    computed: {
        // devices() {
        //     return this.$store.state.devices;
        // }
    },
    methods: {
        // 滑动切换设备时更新当前索引
        changeswiper(e) {
            this.current = e.detail.current;
        },
        // 点击摄像头图标跳转页面
        checkcamera() {
            uni.navigateTo({
                url: '/pages/camera/checkCamera',
            });
        },
		handleLongPress: function(e) {
			console.log("进入图表");
			uni.navigateTo({
			    url: '/pages/checkData/checkTData',
			});
		}
    },
    onLoad() {
        // 获取本地存储的 token
        let Token = uni.getStorageSync('token');
        let that = this;
        // 监听 'update' 事件更新设备列表
        uni.$on('update', (data) => {
            console.log(data.msg);
            that.devices = [];
            setTimeout(() => {
                that.devices = data.msg;
                console.log('bian');
            }, 1000);
        });
        // 请求设备列表
        uni.request({
            url: baseUrl + '/getDevices',
            data: {
                token: Token
            },
            success(res) {
                that.$store.commit('refresh', res.data);
            }
        });
    },
    onShow() {
        let that = this;
        setTimeout(() => { }, 1000);
        // 定时请求设备数据
        timer = setInterval(() => {
            if (this.$store.state.devices.length > 0) {
                var DeviceId = this.$store.state.devices[that.current].deviceId;
                uni.request({
                    url: baseUrl + '/getDeviceData',
                    data: {
                        deviceId: DeviceId
                    },
                    success(res) {
                        console.log(res.data.data.temperature);
                        that.temperature = res.data.data.temperature;
                        that.humidity = res.data.data.humidity;
                        that.mq2 = res.data.data.mq2;
						that.hr = res.data.data.hr;
						that.spo2 = res.data.data.spo2;
						that.status=res.data.data.status;
                    }
                });
            } else {
                console.log('设备数量为 0');
            }
        }, 1000);
    },
    onHide() {
        // 页面隐藏时清除定时器
        clearInterval(timer);
    }
};
</script>

<style lang="scss">
.body {
    width: 750rpx;
    height: 100vh;
    background-color: #e8ffe8;
}

.swiper {
    display: flex;
    flex-direction: column;
    align-items: center;
    width: 100%;
    height: 100vh;

    swiper-item {
        overflow: scroll;
        display: flex;
        flex-direction: column;
    }

    text {
        display: flex;
        flex-direction: row;
        justify-content: center;
        font-size: 50rpx;
    }
}

.open {
    height: 80rpx;
    width: 250rpx;
    box-shadow: #d6d6d6 0 0 8rpx;
    border-radius: 36rpx;
    display: flex;
    justify-content: center;
}

.page-container {
    padding: 36rpx;
}

.header-container {
    background-color: #9df3c4;
    color: #000;
    border-radius: 36rpx;
    padding: 36rpx 64rpx;
}

.header-container .header-air {
    display: flex;
    justify-content: space-between;
    font-size: 28rpx;
}

.header-container .header-title {
    display: flex;
    justify-content: space-between;
    font-size: 64rpx;
}

.header-container .header-ad {
    margin-top: 36rpx;
    font-size: 24rpx;
}

.data-container {
    margin-top: 36rpx;
    display: grid;
    justify-content: center;
    grid-template-columns: repeat(auto-fill, 300rpx);
    grid-gap: 36rpx;
}

.data-container .data-card {
    background-color: #d7fbe8;
    height: 160rpx;
    box-shadow: #d6d6d6 0 0 8rpx;
    border-radius: 36rpx;
    display: flex;
    justify-content: space-between;
    padding: 24rpx 36rpx;
}

.data-container .data-card .data-card_icon {
    height: 82rpx;
    width: 82rpx;
}

.data-container .data-card .data-card_title {
    font-size: 28rpx;
    color: #7f7f7f;
}

.data-container .data-card .data-card_value {
    font-size: 46rpx;
    font-weight: bold;
    color: #575555;
}

.data-container .data-card .data-card_value2 {
    font-size: 32rpx;
    font-weight: bold;
    color: #575555;
}

.header-row {
    display: flex;
    justify-content: space-between;
    align-items: center;
    padding: 26rpx;
}

.page-title {
    font-size: 50rpx;
    color: #353535;
}

.camera {
    cursor: pointer;
}

.camera-cion {
    background-color: #62D2A2;
    height: 80rpx;
    width: 80rpx;
    border-radius: 50%;
    object-fit: cover;
}
</style>     