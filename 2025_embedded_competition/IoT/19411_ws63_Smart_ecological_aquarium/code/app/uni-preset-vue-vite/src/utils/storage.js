// 存储相关的工具函数

// 保存用户信息 (包含token)
export const saveUserInfo = (userInfo) => {
	try {
		uni.setStorageSync('userInfo', JSON.stringify(userInfo));
	} catch (e) {
		console.error('保存用户信息失败:', e);
	}
};

// 获取用户信息
export const getUserInfo = () => {
	try {
		const userInfo = uni.getStorageSync('userInfo');
		return userInfo ? JSON.parse(userInfo) : null;
	} catch (e) {
		console.error('获取用户信息失败:', e);
		return null;
	}
};

// 获取Token
export const getToken = () => {
	const userInfo = getUserInfo();
	return userInfo ? userInfo.token : null;
};

// 清除用户信息
export const clearUserInfo = () => {
	try {
		uni.removeStorageSync('userInfo');
	} catch (e) {
		console.error('清除用户信息失败:', e);
	}
};

// 保存记住密码信息
export const saveRememberPassword = (username, password) => {
	try {
		uni.setStorageSync('rememberPassword', JSON.stringify({ username, password }));
	} catch (e) {
		console.error('保存记住密码失败:', e);
	}
};

// 获取记住密码信息
export const getRememberPassword = () => {
	try {
		const info = uni.getStorageSync('rememberPassword');
		return info ? JSON.parse(info) : null;
	} catch (e) {
		console.error('获取记住密码失败:', e);
		return null;
	}
};

// 清除记住密码信息
export const clearRememberPassword = () => {
	try {
		uni.removeStorageSync('rememberPassword');
	} catch (e) {
		console.error('清除记住密码失败:', e);
	}
}; 