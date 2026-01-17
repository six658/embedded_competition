import fetch from 'node-fetch';

const loginAndTest = async () => {
    try {
        // 清理
        console.log('1. 清理所有用户...');
        await fetch('http://localhost:3000/auth/clear-all-users', { method: 'GET' });
        console.log('   => 完成');

        // 注册
        console.log('2. 注册新用户 (testuser/password123)...');
        const registerRes = await fetch('http://localhost:3000/auth/register', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ username: 'testuser', password: 'password123' })
        });
        if (!registerRes.ok) {
            throw new Error(`注册失败: ${await registerRes.text()}`);
        }
        console.log('   => 完成');

        // 登录
        console.log('3. 登录...');
        const loginRes = await fetch('http://localhost:3000/auth/login', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ username: 'testuser', password: 'password123' })
        });
        if (!loginRes.ok) {
            throw new Error(`登录失败: ${await loginRes.text()}`);
        }
        const loginData = await loginRes.json();
        const token = loginData.data.token;
        console.log(`   => 获取 Token 成功: ${token.substring(0, 20)}...`);

        // 测试接口
        console.log('4. 调用 /device/properties 接口...');
        const deviceRes = await fetch('http://localhost:3000/devices/properties', {
            headers: { 'Authorization': `Bearer ${token}` }
        });

        const responseText = await deviceRes.text();
        
        console.log('5. 收到响应:');
        console.log(`   => 状态码: ${deviceRes.status}`);
        console.log(`   => 响应体: ${responseText}`);

        if (!deviceRes.ok) {
            throw new Error('设备属性接口调用失败!');
        }

        console.log('\n✅✅✅ 测试成功! ✅✅✅');

    } catch (error) {
        console.error('\n❌❌❌ 测试失败! ❌❌❌');
        console.error(error);
    }
};

loginAndTest(); 