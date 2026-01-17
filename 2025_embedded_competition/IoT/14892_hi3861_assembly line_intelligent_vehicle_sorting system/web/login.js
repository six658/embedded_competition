document.addEventListener('DOMContentLoaded', () => {
    const loginForm = document.getElementById('loginForm');
    const loginError = document.getElementById('loginError');
    
    // 检查是否已登录
    if (localStorage.getItem('isLoggedIn') === 'true') {
        window.location.href = 'dashboard.html';
        return;
    }
    
    loginForm.addEventListener('submit', (e) => {
        e.preventDefault();
        
        const username = document.getElementById('username').value;
        const password = document.getElementById('password').value;
        
        // 简单的身份验证 (admin/admin)
        if (username === 'admin' && password === 'admin') {
            // 存储登录状态
            localStorage.setItem('isLoggedIn', 'true');
            localStorage.setItem('username', username);
            
            // 重定向到控制面板
            window.location.href = 'dashboard.html';
        } else {
            // 显示错误信息
            loginError.style.display = 'block';
            
            // 3秒后隐藏错误信息
            setTimeout(() => {
                loginError.style.display = 'none';
            }, 3000);
        }
    });
}); 