<template>
	<view class="body">
		
		<view class="content-box" >		
			<text>定时关闭设备</text>
			<view style="margin-right: 50rpx;"><u-switch v-model="checked1" active-color="#8FBF9F" inactive-color="#eee"></u-switch></view>
		</view>
		
		<view class="content-box" >
			<text>智能识别保护老人隐私</text>
			<view style="margin-right: 50rpx;"><u-switch v-model="checked3" active-color="#8FBF9F" inactive-color="#eee"></u-switch></view>
		</view>
		
		<view class="content-box" >
			<text>智能识别老人呼救</text>
			<view style="margin-right: 50rpx;"><u-switch v-model="checked4" active-color="#8FBF9F" inactive-color="#eee"></u-switch></view>
		</view>
	</view>
</template>

<script>
	export default {
		data() {
			return {
				checked1: false,
				checked2: false,
				checked3: false,
				checked4: false
			};
		},
	}
</script>

<style lang="scss" scoped>
.body{
	background-color: #E8FFE8;
	width: 750rpx;
	height: 100vh;
	padding-top: 30rpx;
	.content-box {
		color: #353535;
		width: 100%;
		height: 100rpx;
		display: flex;
		flex-direction: row;
		justify-content: space-between;
		align-items: center;
		background-color: #E8FFe2;
		border: 1px solid #f5f5f5;
	}
	
}
	

</style>
