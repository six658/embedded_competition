<template>
	<view>
		<view class="container">
			<view class="uni-form-item uni-column" >
				<view class="title">新姓名:</view>
				<input class="uni-input" focus  style="background-color: aliceblue;"/>
			</view>
			<view class="uni-form-item uni-column">
				<view class="title">新的个性签名:</view>
				<input class="uni-input" confirm-type="search"/>
			</view>
			<view style="margin-top: 20px ;">
				<button form-type="submit" type="primary">提交</button>
			</view>
		</view>
	</view>
</template>

<script>
	export default { 
		data() {
			return {
				
			}
		},
		methods: {
			
		}
	}
</script>

<style>
.container{
	width: 100%;
	height: 100vh;
	background-color:  wheat;
}

.uni-input{
			height: 70rpx;
			margin-top: 15rpx;
			padding-left: 15rpx;
			background-color: white;
		}
</style>
