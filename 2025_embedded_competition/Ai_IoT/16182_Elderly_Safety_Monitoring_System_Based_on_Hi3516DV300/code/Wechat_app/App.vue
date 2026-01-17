<script>
	const { baseUrl } = require('./static/config.js');
	export default {
		onLaunch: function() {
			this.checkIfLogin()//检查登录状态  
		},
		onShow: function() {
			console.log('佑老安途,启动!')
		},
		onHide: function() {
			console.log('App Hide')
		},
		methods:{
			checkIfLogin(){
				//尝试查询内存中的token
				let tk = uni.getStorageSync('token');
				//如果不为空,则表示有用户登录状态
					if (tk) {
						uni.request({//校验token是否合法
							url: baseUrl+"/checkLogin",
							data:{token:tk},
							success(res) {
								if(res.data.code==200){//如果校验正确
								uni.request({
									url: baseUrl+"/getUserInfo",
									data:{
										token:tk,
									},
									success(res) {
										console.log(res.data)
										if(res.data.code==200)
											uni.setStorageSync("avatarUrl",res.data.data.avatarUrl)
											uni.setStorageSync("nickName",res.data.data.nickName)
									}})
									uni.switchTab({ 
										url:"/pages/main/main"
									})
								}else{//如果校验不正确
									uni.removeStorageSync('token')//清除错误的token
									uni.redirectTo({
										url:"/pages/login/login"
									})
								}
							},
							fail() {//校验token请求失败
								uni.removeStorageSync('token')//清除错误的token
								uni.redirectTo({
									url:"/pages/login/login"
								})
							}
						})
					}else{ //token不存在
						uni.redirectTo({
							url:"/pages/login/login"
						})
					}
			}
		}
	}
</script>

<style lang="scss">
	@import "@/uni_modules/uview-ui/index.scss";
</style>
