export function request(url, method, data = {}, headers = {}, timeout = 1000) {
    return new Promise((resolve, reject) => {
        // 生产环境替换本地地址
        if (process.env.NODE_ENV === 'production') {
        //    url = url.replace('http://localhost', 'https://your-production-domain.com');
            url = url.replace('127.0.0.1', '192.168.56.1');
        }
        
        uni.request({
            url,
            method,
            data,
            header: {
                ...headers,
                'Content-Type': 'application/json',
                'Cache-Control': 'no-cache',
                'Pragma': 'no-cache'
            },
            timeout,
            success: (res) => {
                if (res.statusCode >= 200 && res.statusCode < 300) {
                    resolve(res);
                } else if (res.statusCode === 401) {
                    reject(new Error('认证失效，请重新登录'));
                } else {
                    reject(new Error(`请求失败，状态码: ${res.statusCode}`));
                }
            },
            fail: (err) => {
                if (err.errMsg.includes('timeout')) {
                    reject(new Error('请求超时，请检查网络连接'));
                } else if (err.errMsg.includes('request:fail')) {
                    reject(new Error('网络连接失败，请检查网络设置'));
                } else {
                    reject(err);
                }
            }
        });
    });
}