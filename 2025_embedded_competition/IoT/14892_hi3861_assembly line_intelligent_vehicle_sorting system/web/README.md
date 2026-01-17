# 智能流水线云端控制系统 - 服务器

这是智能流水线云端控制系统的服务器部分，用于连接Web前端和嵌入式控制主机(ctl_host)。

## 功能

- 作为**TCP服务端**接受控制主机(ctl_host)的连接
- 提供**WebSocket服务端**(`/ws`)供Web前端连接
- 在Web前端和控制主机之间转换协议
- 支持多个控制主机同时连接
- 实时状态广播

## 架构

系统采用标准物联网架构：
- Python服务器作为TCP服务端，监听固定端口(8888)
- 控制主机(ctl_host)作为TCP客户端，主动连接服务器
- Web前端通过WebSocket与服务器通信

## 依赖项

- Python 3.7+
- FastAPI
- Uvicorn
- Websockets

## 安装

1. 克隆仓库
2. 安装依赖项:

```bash
pip install -r requirements.txt
```

## 配置

在`server.py`文件顶部修改以下配置变量:

```python
# 服务器配置
TCP_HOST = "0.0.0.0"     # 监听所有网络接口
TCP_PORT = 8888          # TCP服务器端口
WS_PORT = 8000           # WebSocket服务器端口
```

## 运行

```bash
# 开发模式
python server.py

# 或使用uvicorn直接运行
uvicorn server:app --host 0.0.0.0 --port 8000
```

服务器将在`http://localhost:8000`上运行，WebSocket端点为`ws://localhost:8000/ws`。
TCP服务器将在端口`8888`上监听来自控制主机的连接。

## API端点

- `GET /`: API根路径，返回欢迎信息
- `GET /status`: 返回服务器状态信息，包括TCP服务器状态和连接的客户端数量
- `WebSocket /ws`: WebSocket连接点

## 协议转换

服务器将Web前端发送的JSON消息转换为控制主机能识别的5字节命令，并将控制主机返回的数据转换为JSON格式发送给Web前端。

### JSON到TCP命令映射

详见`server.py`中的`json_to_tcp_command`函数。