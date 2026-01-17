import { getToken, clearUserInfo } from '@/utils/storage';

const BASE_URL = 'https://jpmtctxgjgea.sealoshzh.site'; // 移除末尾的'/'，防止URL拼接出双斜杠

// 统一的请求函数
const request = (options) => {
	return new Promise((resolve, reject) => {
		const token = getToken();
		// V2 Auth: 如果是访问设备接口，且存在token，则添加认证头
		if (token && options.url.startsWith('/api/device/')) {
			if (!options.header) {
				options.header = {};
			}
			options.header['Authorization'] = `Bearer ${token}`;
		}

		// 统一所有平台的URL构建逻辑
		const requestUrl = process.env.UNI_PLATFORM === 'h5' 
			? options.url // H5平台直接使用url（例如 /api/auth/login），由vite proxy处理
			: BASE_URL + options.url; // 其他平台直接拼接完整URL

		uni.request({
			url: requestUrl,
			method: options.method || 'GET',
			data: options.data || {},
			header: options.header || {},
			success: (res) => {
				// 检查HTTP状态码
				if (res.statusCode >= 200 && res.statusCode < 300) {
					// 检查业务逻辑码
					if (res.data && (res.data.code === 0 || res.data.code === 200 || res.data.code === 201)) {
						// 业务成功，只返回 `data` 部分
						resolve(res.data);
					} else {
						// 业务失败，比如密码错误、用户不存在等
						reject({
							message: (res.data && res.data.message) || '操作失败，请稍后重试',
							...res.data
						});
					}
				} else {
					// 可以在此统一处理，比如token失效跳转登录页
					if (res.statusCode === 401) {
						clearUserInfo();
						uni.reLaunch({
							url: '/pages/login/login'
						});
						// 返回一个pending的promise，避免后续代码执行
						return new Promise(() => {});
					}

					// HTTP 状态码错误
					reject({
						message: (res.data && res.data.message) || `请求失败: ${res.statusCode}`,
						...res.data
					});
				}
			},
			fail: (err) => {
				reject({
					message: '网络请求异常',
					...err
				});
			}
		});
	});
};

// --- API 导出 ---

// 1. 用户注册 - 文档未提供，暂时保留
export const register = (username, password) => {
	return request({
		url: '/api/auth/register', // Re-add /api prefix
		method: 'POST',
		data: { username, password }
	});
};

// 2. 用户登录
export const login = (username, password) => {
	return request({
		url: '/api/auth/login', // Re-add /api prefix
		method: 'POST',
		data: { username, password }
	});
};

// 3. 获取设备影子
export const getDeviceProperties = () => {
	return request({
		url: '/api/device/shadow', // Re-add /api prefix
		method: 'GET'
	}).then(response => response.data); // 根据文档，数据在 'data' 字段中
};

// 4. 发送设备控制命令 (V2 API)
export const sendCommand = (command, value) => {
	return request({
		url: '/api/device/command', // Re-add /api prefix
		method: 'POST',
		data: {
			command, // 'atomize', 'light', 'oxygen', 'fan'
			value    // true or false
		}
	});
}; 