<template>
	<view class="container">
				<form>
						<view class="uni-form-item uni-column">
							<view class="title">系统问题</view>
							<radio-group name="radio">
								<label>
									<radio value="radio1" /><text>系统经常死机</text>
								</label>
								<label>
									<radio value="radio2" /><text>功能不完善</text>
								</label>
							</radio-group>
						</view>
						
						<view class="uni-form-item uni-column">
							<view class="title">满意程度</view>
							<slider value="50" name="slider" show-value></slider>
						</view>
						<view class="uni-form-item uni-column">
							<view class="title">其他</view>
							<input class="uni-input" name="input" placeholder="请在这里补充问题" />
						</view>
						<view class="uni-btn-v">
							<button form-type="submit">提交</button>
							<button type="default" form-type="reset">重置</button>
						</view>
					</form>
	</view>
</template>

<script>
	export default {
		data() {
			return {
				value: '',
				type: 'textarea',
				border: true,
				height: 100,
				autoHeight: true,
			};
		}
	}
</script>

<style >
.container{
	width: 100%;
	height: 100vh;
	background-color:  wheat;
}
.uni-form-item .title {
		padding: 20rpx 0;
	}
</style>
