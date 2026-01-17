<template>
	<view class="dashboard-container">
		<view class="header">
			<text class="title">智能生态缸</text>
		</view>

		<!-- 数据概览 -->
		<view class="overview-grid">
			<view class="grid-item">
				<image class="item-icon" src="@/static/temperature-icon.svg"></image>
				<text class="item-value">{{ deviceData.temperature || '--' }}°C</text>
				<text class="item-label">缸内温度</text>
			</view>
			<view class="grid-item">
				<image class="item-icon" src="@/static/humidity-icon.svg"></image>
				<text class="item-value">{{ deviceData.humidity || '--' }}%</text>
				<text class="item-label">环境湿度</text>
			</view>
			<view class="grid-item">
				<image class="item-icon" src="@/static/light-icon.svg"></image>
				<text class="item-value">{{ deviceData.light_intensity || '--' }}</text>
				<text class="item-label">光照强度</text>
			</view>
			<view class="grid-item">
				<image class="item-icon" src="@/static/soil-icon.svg"></image>
				<text class="item-value">{{ deviceData.soil_humidity || '--' }}</text>
				<text class="item-label">土壤湿度</text>
			</view>
			<view class="grid-item">
				<image class="item-icon" src="@/static/air-quality-icon.svg"></image>
				<text class="item-value">{{ deviceData.air_quality || '--' }}</text>
				<text class="item-label">空气质量</text>
			</view>
		</view>

		<!-- 控制面板 -->
		<view class="control-panel">
			<text class="panel-title">设备控制</text>
			<view class="control-grid">
				<view class="control-item">
					<image class="control-icon" src="@/static/light-control-icon.svg"></image>
					<text class="control-label">灯带</text>
					<switch :checked="controls.light" @change="handleControlChange('light', $event)" color="#42B983" />
				</view>
				<view class="control-item">
					<image class="control-icon" src="@/static/dehumidify-icon.svg"></image>
					<text class="control-label">雾化</text>
					<switch :checked="controls.dehumidify" @change="handleControlChange('dehumidify', $event)" color="#42B983" />
				</view>
				<view class="control-item">
					<image class="control-icon" src="@/static/ventilation-icon.svg"></image>
					<text class="control-label">换气</text>
					<switch :checked="controls.ventilate" @change="handleControlChange('ventilate', $event)" color="#42B983" />
				</view>
				<view class="control-item button-item" @click="onButtonClick('oxygen')">
					<image class="control-icon" src="@/static/ventilation-icon.svg"></image>
					<text class="control-label">一键充氧</text>
				</view>
			</view>
		</view>

		<button class="logout-btn" @click="logout">退出登录</button>
	</view>
</template>

<script>
import { getDeviceProperties, sendCommand } from '../../api/apiService.js';
import { clearUserInfo } from '@/utils/storage';

export default {
	data() {
		return {
			deviceData: {
				temperature: '--',
				humidity: '--',
				light_intensity: '--',
				soil_humidity: '--',
				air_quality: '--'
			},
			controls: {
				light: false,
				dehumidify: false,
				ventilate: false
			},
			timer: null
		};
	},
	onLoad() {
		this.getDeviceData(); // Load data on component creation
		this.timer = setInterval(this.getDeviceData, 30000); // Poll every 30 seconds
	},
	onHide() {
		clearInterval(this.timer);
	},
	onUnload() {
		clearInterval(this.timer);
	},
	methods: {
		async getDeviceData() {
			try {
				const properties = await getDeviceProperties();
				
				// 严格按照用户提供的最新字段名进行解析
				if (properties && typeof properties.temperature !== 'undefined') {

					// 更新传感器读数
					this.deviceData.temperature = properties.temperature?.toFixed(1) ?? '--';
					this.deviceData.humidity = properties.humidity?.toFixed(1) ?? '--';
					this.deviceData.light_intensity = properties.light_intensity ?? '--';
					// V2 API 修正: 使用后台的 `soil_moisture` 字段
					this.deviceData.soil_humidity = properties.soil_moisture ?? '--'; 
					
					// V2 API 修正: 后端直接返回中文
					this.deviceData.air_quality = properties.air ?? '未知';

					// V2 API 中，设备影子不包含开关状态，注释掉以避免错误
					// this.controls.light = properties.light_switch === 1;
					// this.controls.dehumidify = properties.dehumidify_switch === 1;
					// this.controls.ventilate = properties.ventilate_switch === 1;

				} else {
					console.error('获取到的设备数据格式不正确或不完整:', properties);
					this.resetData();
					this.showToast('数据格式错误', 'none');
				}
			} catch (error) {
				console.error('获取设备数据失败:', error);
				this.showToast(error.message || '获取数据失败', 'none');
				this.resetData();
			}
		},
		async handleControlChange(controlName, event) {
			const value = event.detail.value;
			// V2 API: Map UI control names to API command names
			const commandMap = {
				'light': 'light',
				'dehumidify': 'atomize', // UI '雾化' -> API 'atomize'
				'ventilate': 'fan'      // UI '换气' -> API 'fan'
			};
			const command = commandMap[controlName];

			if (!command) {
				console.error('Unknown control name:', controlName);
				this.showToast('未知操作', 'none');
				return;
			}

			try {
				await sendCommand(command, value);
				this.controls[controlName] = value;
				this.showToast('操作成功', 'success');
			} catch (error) {
				console.error(`Failed to control ${controlName}:`, error);
				this.showToast(error.message || '操作失败', 'none');
				// Revert UI on failure
				this.controls[controlName] = !value;
			}
		},
		async onButtonClick(action) {
			// V2 API: '一键充氧' button sends a specific command
			if (action !== 'oxygen') {
				this.showToast('未知操作', 'none');
				return;
			}

			try {
				// According to the doc, this is a one-off command, so value is true
				await sendCommand('oxygen', true);
				this.showToast('操作成功', 'success');
			} catch (error) {
				console.error(`Failed to ${action}:`, error);
				this.showToast(error.message || '操作失败', 'none');
			}
		},
		logout() {
			clearUserInfo();
			this.redirectToLogin();
		},
		redirectToLogin() {
			uni.reLaunch({
				url: '/pages/login/login'
			});
		},
		showToast(title, icon) {
			uni.showToast({
				title: title,
				icon: icon
			});
		},
		resetData() {
			this.deviceData = {
				temperature: '--',
				humidity: '--',
				light_intensity: '--',
				soil_humidity: '--',
				air_quality: '--'
			};
			this.controls = {
				light: false,
				dehumidify: false,
				ventilate: false
			};
		}
	}
};
</script>

<style lang="scss">
.dashboard-container {
	padding: 30rpx;
	background-color: #f8f8f8;
	min-height: 100vh;
}
.header {
	display: flex;
	justify-content: space-between;
	align-items: center;
	margin-bottom: 40rpx;
	.title {
		font-size: 44rpx;
		font-weight: bold;
	}
}
.overview-grid {
	display: grid;
	grid-template-columns: repeat(3, 1fr);
	gap: 20rpx;
	margin-bottom: 40rpx;
}
.grid-item {
	background-color: #fff;
	border-radius: 20rpx;
	padding: 30rpx 20rpx;
	display: flex;
	flex-direction: column;
	align-items: center;
	.item-icon {
		width: 60rpx;
		height: 60rpx;
		margin-bottom: 15rpx;
	}
	.item-value {
		font-size: 36rpx;
		font-weight: bold;
		margin-bottom: 5rpx;
	}
	.item-label {
		font-size: 24rpx;
		color: #666;
	}
}
.control-panel {
	background-color: #fff;
	border-radius: 20rpx;
	padding: 30rpx;
	.panel-title {
		font-size: 34rpx;
		font-weight: bold;
		margin-bottom: 30rpx;
		display: block;
	}
}
.control-grid {
	display: grid;
	grid-template-columns: 1fr 1fr;
	gap: 40rpx;
}
.control-item {
	display: flex;
	align-items: center;
	.control-icon {
		width: 50rpx;
		height: 50rpx;
		margin-right: 20rpx;
	}
	.control-label {
		flex: 1;
		font-size: 30rpx;
	}
	&.button-item {
		padding: 20rpx;
		justify-content: center;
		flex-direction: column;
		background-color: #f7f7f7;
		border-radius: 16rpx;
		.control-icon { margin-right: 0; margin-bottom: 10rpx; }
	}
}
.logout-btn {
	margin-top: 60rpx;
	background-color: #ff5252;
	color: #fff;
}
</style> 