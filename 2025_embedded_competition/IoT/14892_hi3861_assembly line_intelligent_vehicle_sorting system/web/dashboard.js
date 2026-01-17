document.addEventListener('DOMContentLoaded', () => {
    // 检查登录状态
    if (localStorage.getItem('isLoggedIn') !== 'true') {
        window.location.href = 'index.html';
        return;
    }

    // --- 元素获取 ---
    const serverStatus = document.getElementById('server-status');
    const boardStatus = document.getElementById('board-status');

    const count0 = document.getElementById('count-0');
    const count1 = document.getElementById('count-1');
    const count2 = document.getElementById('count-2');

    // 获取Toast元素
    const toastEl = document.getElementById('operationToast');
    const toastMessage = document.getElementById('toastMessage');
    const toast = new bootstrap.Toast(toastEl, { delay: 3000 });

    let ws;
    let currentMode = 'auto'; // 初始模式假定为'auto'

    // --- WebSocket 连接 ---
    function connectWebSocket() {
        // !!!重要: 请将 'localhost:8000' 替换为你的后端服务器IP和端口
        ws = new WebSocket('ws://localhost:8000/ws');

        ws.onopen = () => {
            console.log('WebSocket connection established.');
            serverStatus.className = 'status-dot status-ok';
            showToast('服务器连接成功');
        };

        ws.onclose = () => {
            console.log('WebSocket connection closed. Reconnecting in 5 seconds...');
            serverStatus.className = 'status-dot status-error';
            boardStatus.className = 'status-dot status-error';
            setTimeout(connectWebSocket, 5000);
        };

        ws.onerror = (error) => {
            console.error('WebSocket error:', error);
            serverStatus.className = 'status-dot status-error';
            boardStatus.className = 'status-dot status-error';
            ws.close(); // 会触发 onclose 里的重连逻辑
        };

        ws.onmessage = (event) => {
            console.log('Message from server:', event.data);
            try {
                const msg = JSON.parse(event.data);
                handleMessage(msg);
            } catch (e) {
                console.error('Failed to parse JSON message:', e);
            }
        };
    }

    // --- 消息处理 ---
    function handleMessage(msg) {
        switch (msg.event) {
            case 'board_status':
                boardStatus.className = msg.status === 'connected' ? 'status-dot status-ok' : 'status-dot status-error';
                break;
            case 'board_data':
                // 示例: 'C0015' -> C0, 015
                const type = msg.data.substring(0, 2);
                const value = parseInt(msg.data.substring(2), 10);
                if (type === 'C0') {
                    count0.textContent = `${value}个`;
                } else if (type === 'C1') {
                    count1.textContent = `${value}个`;
                } else if (type === 'C2') {
                    count2.textContent = `${value}个`;
                }
                break;
            case 'server_response':
                console.log('Server response:', msg.data);
                showToast(`服务器响应: ${msg.data}`);
                break;
        }
    }

    // --- 指令发送 ---
    function sendCommand(command) {
        if (ws && ws.readyState === WebSocket.OPEN) {
            ws.send(JSON.stringify(command));
            console.log('Sent command:', command);
            showToast('命令已发送');
        } else {
            console.error('WebSocket is not connected.');
            showToast('发送失败: 服务器未连接', 'error');
        }
    }

    // --- 显示提示 ---
    function showToast(message, type = 'success') {
        toastMessage.textContent = message;
        if (type === 'error') {
            toastEl.classList.add('bg-danger', 'text-white');
        } else {
            toastEl.classList.remove('bg-danger', 'text-white');
        }
        toast.show();
    }

    // --- 事件绑定 ---
    // 退出登录
    document.getElementById('btn-logout').addEventListener('click', () => {
        localStorage.removeItem('isLoggedIn');
        localStorage.removeItem('username');
        window.location.href = 'index.html';
    });

    // 刷新和清空
    document.getElementById('btn-refresh').addEventListener('click', () => {
        sendCommand({ event: 'refresh_data' });
    });
    
    document.getElementById('btn-clear').addEventListener('click', () => {
        sendCommand({ event: 'clear_data' });
        count0.textContent = '0个';
        count1.textContent = '0个';
        count2.textContent = '0个';
    });

    // 模式切换
    document.getElementById('btn-mode-toggle').addEventListener('click', () => {
        currentMode = currentMode === 'auto' ? 'manual' : 'auto';
        sendCommand({ event: 'set_mode', data: currentMode });
        showToast(`已切换到 ${currentMode === 'auto' ? '自动' : '手动'} 模式`);
    });

    // 动作机构
    document.getElementById('btn-gate0-on').addEventListener('click', () => sendCommand({ event: 'actuator', target: 'gate0', action: 'on' }));
    document.getElementById('btn-gate0-off').addEventListener('click', () => sendCommand({ event: 'actuator', target: 'gate0', action: 'off' }));
    document.getElementById('btn-gate1-on').addEventListener('click', () => sendCommand({ event: 'actuator', target: 'gate1', action: 'on' }));
    document.getElementById('btn-gate1-off').addEventListener('click', () => sendCommand({ event: 'actuator', target: 'gate1', action: 'off' }));
    document.getElementById('btn-blocker-on').addEventListener('click', () => sendCommand({ event: 'actuator', target: 'blocker', action: 'on' }));
    document.getElementById('btn-blocker-off').addEventListener('click', () => sendCommand({ event: 'actuator', target: 'blocker', action: 'off' }));
    document.getElementById('btn-arm-down').addEventListener('click', () => sendCommand({ event: 'macro', data: 'robot_down' }));
    document.getElementById('btn-arm-up').addEventListener('click', () => sendCommand({ event: 'macro', data: 'robot_up' }));

    // 传送带调速
    document.getElementById('btn-speed-stop').addEventListener('click', () => sendCommand({ event: 'set_speed', data: 'stop' }));
    document.getElementById('btn-speed-low').addEventListener('click', () => sendCommand({ event: 'set_speed', data: 'low' }));
    document.getElementById('btn-speed-medium').addEventListener('click', () => sendCommand({ event: 'set_speed', data: 'medium' }));
    document.getElementById('btn-speed-high').addEventListener('click', () => sendCommand({ event: 'set_speed', data: 'high' }));

    // 使用印章
    document.getElementById('btn-stamp-0').addEventListener('click', () => sendCommand({ event: 'set_stamp', data: 0 }));
    document.getElementById('btn-stamp-1').addEventListener('click', () => sendCommand({ event: 'set_stamp', data: 1 }));
    document.getElementById('btn-stamp-2').addEventListener('click', () => sendCommand({ event: 'set_stamp', data: 2 }));

    // 机械臂姿态设置
    document.getElementById('form-pose-down').addEventListener('submit', (e) => {
        e.preventDefault();
        sendCommand({ event: 'servo_pwm', data: { id: 0, value: parseInt(document.getElementById('pose-down-0').value) } });
        sendCommand({ event: 'servo_pwm', data: { id: 1, value: parseInt(document.getElementById('pose-down-1').value) } });
        sendCommand({ event: 'servo_pwm', data: { id: 2, value: parseInt(document.getElementById('pose-down-2').value) } });
        showToast('下压姿态已设置');
    });

    document.getElementById('form-pose-up').addEventListener('submit', (e) => {
        e.preventDefault();
        sendCommand({ event: 'servo_pwm', data: { id: 0, value: parseInt(document.getElementById('pose-up-0').value) } });
        sendCommand({ event: 'servo_pwm', data: { id: 1, value: parseInt(document.getElementById('pose-up-1').value) } });
        sendCommand({ event: 'servo_pwm', data: { id: 2, value: parseInt(document.getElementById('pose-up-2').value) } });
        showToast('抬起姿态已设置');
    });

    // --- 启动连接 ---
    connectWebSocket();

    // --- 定时轮询 ---
    setInterval(() => {
        if (ws && ws.readyState === WebSocket.OPEN) {
            sendCommand({ event: 'poll_data' });
        }
    }, 5000); // 每5秒轮询一次
}); 