<template>
	<view class="config-container">
		<!-- 步骤一：扫描和列表展示 -->
		<view v-if="step === 1">
			<view class="tip">
				<text>请选择要连接的Wi-Fi网络</text>
				<image class="refresh-icon" src="@/static/refresh-icon.svg" @click="scanWifi" :class="{'rotating': isScanning}"></image>
			</view>
			
			<view class="wifi-list" v-if="!isScanning">
				<view class="wifi-item" v-for="(wifi, index) in wifiList" :key="index" @click="selectWifi(wifi)">
					<text class="wifi-name">{{ wifi.name }}</text>
					<image v-if="wifi.secured" class="lock-icon" src="../../static/lock-icon.svg"></image>
				</view>
			</view>

			<view class="scanning-animation" v-if="isScanning">
				<view class="loader"></view>
				<text>正在扫描...</text>
			</view>
		</view>

		<!-- 步骤二：配网进度 -->
		<view class="progress-container" v-if="step === 2">
			<image class="logo" src="@/static/logo-icon.svg"></image>
			<text class="device-name">智能生态缸</text>

			<view class="progress-steps-vertical">
				<!-- Step 1 -->
				<view class="progress-step" :class="{'active': currentProgress >= 1}">
					<view class="icon-wrapper">
						<view class="step-icon" :class="{'done': currentProgress > 1}">
							<image v-if="currentProgress > 1" class="check-icon" src="@/static/check-icon.svg"></image>
							<text v-else>1</text>
						</view>
					</view>
					<view class="info">
						<text class="label">正在连接设备</text>
						<text class="status" v-if="currentProgress === 1">进行中...</text>
					</view>
				</view>
				<view class="line" :class="{'active': currentProgress > 1}"></view>

				<!-- Step 2 -->
				<view class="progress-step" :class="{'active': currentProgress >= 2}">
					<view class="icon-wrapper">
						<view class="step-icon" :class="{'done': currentProgress > 2}">
							<image v-if="currentProgress > 2" class="check-icon" src="@/static/check-icon.svg"></image>
							<text v-else>2</text>
						</view>
					</view>
					<view class="info">
						<text class="label">正在发送Wi-Fi信息</text>
						<text class="status" v-if="currentProgress === 2">进行中...</text>
					</view>
				</view>
				<view class="line" :class="{'active': currentProgress > 2}"></view>
				
				<!-- Step 3 -->
				<view class="progress-step" :class="{'active': currentProgress >= 3}">
					<view class="icon-wrapper">
						<view class="step-icon" :class="{'done': currentProgress > 3}">
							<image v-if="currentProgress > 3" class="check-icon" src="@/static/check-icon.svg"></image>
							<text v-else>3</text>
						</view>
					</view>
					<view class="info">
						<text class="label">设备正在连接网络</text>
						<text class="status" v-if="currentProgress === 3">进行中...</text>
					</view>
				</view>
				<view class="line" :class="{'active': currentProgress > 3}"></view>

				<!-- Step 4 -->
				<view class="progress-step" :class="{'active': currentProgress >= 4}">
					<view class="icon-wrapper">
						<view class="step-icon" :class="{'done': currentProgress > 4}">
							<image v-if="currentProgress > 4" class="check-icon" src="@/static/check-icon.svg"></image>
							<text v-else>4</text>
						</view>
					</view>
					<view class="info">
						<text class="label">配网成功</text>
						<text class="status" v-if="currentProgress >= 4">已完成</text>
					</view>
				</view>
			</view>
		</view>

		<!-- 密码输入弹窗 -->
		<view class="modal" v-if="showPasswordModal">
			<view class="modal-content">
				<text class="modal-title">连接到 {{ selectedWifi.name }}</text>
				<input class="modal-input" type="password" v-model="password" placeholder="请输入Wi-Fi密码" />
				<view class="modal-actions">
					<button class="cancel-btn" @click="showPasswordModal = false">取消</button>
					<button class="confirm-btn" @click="connectToWifi">连接</button>
				</view>
			</view>
		</view>
	</view>
</template>

<script>
export default {
	data() {
		return {
			isScanning: false,
			wifiList: [],
			step: 1,
			currentProgress: 0,
			showPasswordModal: false,
			selectedWifi: null,
			password: '',
		};
	},
	onLoad() {
		this.scanWifi();
	},
	methods: {
		scanWifi() {
			if (this.isScanning) return;
			this.isScanning = true;
			this.wifiList = [];
			
			setTimeout(() => {
				// H5环境下使用模拟数据，并增加更多样例
				this.wifiList = [
					{ name: 'Nefert', signal: 95, secured: true },
					{ name: 'xiaomi14', signal: 80, secured: true },
					{ name: 'TP-LINK_Office', signal: 65, secured: true },
					{ name: 'Starbucks_Free_WiFi', signal: 45, secured: false },
					{ name: 'ChinaNet-2.4G', signal: 25, secured: true },
					{ name: 'Airport-Free-WiFi', signal: 10, secured: false },
				].sort((a, b) => b.signal - a.signal);
				this.isScanning = false;
			}, 2000);
		},
		selectWifi(wifi) {
			this.selectedWifi = wifi;
			if (!wifi.secured) {
				this.password = '';
				this.connectToWifi();
			} else {
				this.password = '';
				this.showPasswordModal = true;
			}
		},
		connectToWifi() {
			this.showPasswordModal = false;
			this.step = 2;
			this.startProgress();
		},
		startProgress() {
			this.currentProgress = 1;
			const interval = setInterval(() => {
				this.currentProgress++;
				if (this.currentProgress > 4) {
					clearInterval(interval);
					setTimeout(() => {
						uni.reLaunch({ url: '/pages/main/main' });
					}, 1000);
				}
			}, 1500);
		}
	}
};
</script>

<style lang="scss">
.config-container {
	padding: 30rpx;
	background-color: #f7f7f7;
	min-height: 100vh;
}

.tip {
	display: flex;
	justify-content: space-between;
	align-items: center;
	font-size: 28rpx;
	color: #666;
	margin-bottom: 40rpx;
}

.refresh-icon {
	width: 40rpx;
	height: 40rpx;
	&.rotating {
		animation: rotate 1.5s linear infinite;
	}
}

@keyframes rotate {
	from { transform: rotate(0deg); }
	to { transform: rotate(360deg); }
}

.scanning-animation {
	display: flex;
	flex-direction: column;
	align-items: center;
	justify-content: center;
	padding-top: 100rpx;
	.loader {
		border: 8rpx solid #f3f3f3;
		border-top: 8rpx solid #42B983;
		border-radius: 50%;
		width: 80rpx;
		height: 80rpx;
		animation: spin 1s linear infinite;
	}
	text {
		margin-top: 20rpx;
		color: #666;
	}
}

@keyframes spin {
	0% { transform: rotate(0deg); }
	100% { transform: rotate(360deg); }
}

.wifi-list {
	background-color: #fff;
	border-radius: 16rpx;
	overflow: hidden;
}

.wifi-item {
	display: flex;
	align-items: center;
	padding: 30rpx;
	border-bottom: 1rpx solid #f0f0f0;
	&:last-child {
		border-bottom: none;
	}
	.wifi-name {
		flex: 1;
		font-size: 32rpx;
		margin-right: 20rpx;
	}
	.lock-icon {
		width: 36rpx;
		height: 36rpx;
		opacity: 0.5;
	}
}

.modal {
	position: fixed;
	top: 0;
	left: 0;
	right: 0;
	bottom: 0;
	background-color: rgba(0,0,0,0.5);
	display: flex;
	align-items: center;
	justify-content: center;
	.modal-content {
		background-color: #fff;
		width: 80%;
		border-radius: 20rpx;
		padding: 40rpx;
		.modal-title {
			font-size: 34rpx;
			font-weight: 500;
			text-align: center;
			display: block;
			margin-bottom: 40rpx;
		}
		.modal-input {
			border: 1rpx solid #ddd;
			border-radius: 10rpx;
			padding: 20rpx;
			font-size: 30rpx;
			margin-bottom: 40rpx;
		}
		.modal-actions {
			display: flex;
			justify-content: space-between;
			button {
				flex: 1;
				height: 80rpx;
				line-height: 80rpx;
				font-size: 30rpx;
				margin: 0 10rpx;
			}
			.cancel-btn {
				background-color: #f0f0f0;
				color: #333;
			}
			.confirm-btn {
				background-color: #42B983;
				color: #fff;
			}
		}
	}
}

.progress-container {
	display: flex;
	flex-direction: column;
	align-items: center;
	padding-top: 8vh;
	.logo {
		width: 150rpx;
		height: 150rpx;
	}
	.device-name {
		font-size: 36rpx;
		color: #333;
		margin-top: 20rpx;
		margin-bottom: 60rpx;
	}
}

.progress-steps-vertical {
	display: flex;
	flex-direction: column;
	align-items: flex-start;
	width: 80%;
}

.progress-step {
	display: flex;
	align-items: center;
	width: 100%;
	opacity: 0.5;
	transition: opacity 0.3s ease;

	&.active {
		opacity: 1;
	}

	.icon-wrapper {
		display: flex;
		align-items: center;
		margin-right: 30rpx;
	}

	.step-icon {
		width: 60rpx;
		height: 60rpx;
		border-radius: 50%;
		background-color: #ccc;
		color: #fff;
		display: flex;
		align-items: center;
		justify-content: center;
		font-size: 32rpx;
		transition: background-color 0.3s ease;
	}
	
	.check-icon {
		width: 30rpx;
		height: 30rpx;
	}

	&.active .step-icon {
		background-color: #42B983;
	}
	
	.info {
		display: flex;
		flex-direction: column;
	}

	.label {
		font-size: 30rpx;
		color: #333;
	}
	
	.status {
		font-size: 24rpx;
		color: #999;
		margin-top: 5rpx;
	}
}

.line {
	height: 80rpx;
	width: 4rpx;
	background-color: #ccc;
	margin-left: 28rpx; /* (60rpx - 4rpx) / 2 */
	transition: background-color 0.3s ease;

	&.active {
		background-color: #42B983;
	}
}
</style> 