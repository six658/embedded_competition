import asyncio
import json
import logging
import os
from typing import Dict, List, Optional, Set

import uvicorn
from fastapi import FastAPI, WebSocket, WebSocketDisconnect
from fastapi.middleware.cors import CORSMiddleware
from fastapi.staticfiles import StaticFiles
from fastapi.responses import FileResponse

# 配置日志
logging.basicConfig(
    level=logging.INFO,
    format='%(asctime)s - %(name)s - %(levelname)s - %(message)s'
)
logger = logging.getLogger("server")

# 服务器配置
TCP_HOST = "0.0.0.0"     # 监听所有网络接口
TCP_PORT = 8888          # TCP服务器端口
WS_PORT = 8000           # WebSocket服务器端口

app = FastAPI(title="智能流水线云端控制系统")

# 添加CORS中间件
app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],  # 允许所有来源，生产环境应限制
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)

# 全局变量
connected_websockets: Set[WebSocket] = set()
tcp_clients: Dict[str, asyncio.StreamWriter] = {}  # 存储TCP客户端连接
tcp_server_running = False

# WebSocket连接管理器
class ConnectionManager:
    def __init__(self):
        self.active_connections: Set[WebSocket] = set()

    async def connect(self, websocket: WebSocket):
        await websocket.accept()
        self.active_connections.add(websocket)
        logger.info(f"WebSocket客户端已连接，当前连接数: {len(self.active_connections)}")

    def disconnect(self, websocket: WebSocket):
        self.active_connections.remove(websocket)
        logger.info(f"WebSocket客户端已断开，当前连接数: {len(self.active_connections)}")

    async def broadcast(self, message: dict):
        """向所有连接的WebSocket客户端广播消息"""
        if not self.active_connections:
            return
        
        for connection in self.active_connections:
            try:
                await connection.send_json(message)
            except Exception as e:
                logger.error(f"广播消息失败: {e}")
                # 不在这里移除连接，让websocket路由处理断开连接

manager = ConnectionManager()

async def handle_tcp_client(reader: asyncio.StreamReader, writer: asyncio.StreamWriter):
    """处理TCP客户端连接"""
    addr = writer.get_extra_info('peername')
    client_id = f"{addr[0]}:{addr[1]}"
    logger.info(f"新的TCP客户端连接: {client_id}")
    
    # 存储客户端连接
    tcp_clients[client_id] = writer
    
    # 广播连接状态
    await manager.broadcast({"event": "board_status", "status": "connected"})
    
    try:
        while True:
            # 读取一行数据（以\n结尾）
            data = await reader.readline()
            if not data:  # 连接已关闭
                break
            
            # 解码并去除尾部空白
            message = data.decode('utf-8', errors='replace').strip()
            logger.info(f"从TCP客户端 {client_id} 接收原始消息: {message!r}")
            
            # 处理不同类型的消息
            if message == "@alive":
                # 心跳包，可以忽略或用于维持连接状态判断
                pass
            elif message == "@ok":
                await manager.broadcast({"event": "server_response", "data": "ok"})
            elif message == "@err":
                await manager.broadcast({"event": "server_response", "data": "err"})
            elif message.startswith("C"):
                # 物品计数数据
                logger.info(f"接收到计数数据: {message!r}")
                try:
                    # 预处理消息：处理可能混合了@alive的情况
                    if "@alive" in message:
                        # 将消息分割成多个部分
                        parts = message.split("@alive")
                        message = "\n".join(part for part in parts if part)
                        logger.info(f"预处理后的消息: {message!r}")
                    
                    # 处理可能包含多行的消息（由换行符分隔）
                    message_lines = message.strip().split('\n')
                    for line in message_lines:
                        if not line.startswith('C'):
                            continue
                        
                        # 清理行，去除可能的非数字字符
                        clean_line = ''.join(c for c in line if c.isdigit() or c == 'C')
                        if not clean_line.startswith('C') or len(clean_line) < 4:
                            logger.warning(f"清理后的行格式不正确: {clean_line!r}")
                            continue
                            
                        logger.info(f"清理后的行: {clean_line!r}")
                        
                        # 解析格式：C0[ID][COUNT]，例如C001表示ID为0的物品计数为1
                        try:
                            # 从C0[ID][COUNT]格式中提取ID和计数值
                            item_id = int(clean_line[2])  # 第三个字符是物品ID
                            count = int(clean_line[3:])   # 从第四个字符开始是计数值
                            
                            logger.info(f"解析计数数据行: {clean_line!r}, ID={item_id}, 计数={count}")
                            
                            # 确保ID在有效范围内 (0-2)
                            if 0 <= item_id <= 2:
                                # 将ID转换为前端期望的格式 (C0, C1, C2)
                                formatted_message = f"C{item_id}{count:03d}"
                                logger.info(f"发送到前端的格式化消息: {formatted_message!r}")
                                await manager.broadcast({"event": "board_data", "data": formatted_message})
                            else:
                                logger.warning(f"无效的物品ID: {item_id}")
                        except ValueError as e:
                            logger.warning(f"无法解析行 {clean_line!r}: {e}")
                except ValueError as e:
                    logger.error(f"无法解析计数数据: {message}, 错误: {e}")
                    await manager.broadcast({"event": "server_response", "data": f"err: 无效的计数数据格式 {message}"})
            else:
                # 其他未知消息，记录但不处理
                logger.warning(f"收到未知消息: {message!r}")
    
    except (ConnectionResetError, ConnectionError, asyncio.IncompleteReadError) as e:
        logger.error(f"TCP客户端 {client_id} 连接错误: {e}")
    finally:
        # 关闭连接
        writer.close()
        await writer.wait_closed()
        
        # 移除客户端连接
        if client_id in tcp_clients:
            del tcp_clients[client_id]
        
        # 如果没有连接的客户端，广播断开状态
        if not tcp_clients:
            await manager.broadcast({"event": "board_status", "status": "disconnected"})
        
        logger.info(f"TCP客户端 {client_id} 已断开连接")

async def start_tcp_server():
    """启动TCP服务器"""
    global tcp_server_running
    
    try:
        server = await asyncio.start_server(
            handle_tcp_client, TCP_HOST, TCP_PORT
        )
        
        tcp_server_running = True
        logger.info(f"TCP服务器启动在 {TCP_HOST}:{TCP_PORT}")
        
        async with server:
            await server.serve_forever()
    except Exception as e:
        tcp_server_running = False
        logger.error(f"TCP服务器启动失败: {e}")

async def send_to_tcp_clients(command: bytes):
    """向所有TCP客户端发送命令"""
    if not tcp_clients:
        logger.error("无法发送命令: 没有连接的TCP客户端")
        return False
    
    success = False
    for client_id, writer in list(tcp_clients.items()):
        try:
            writer.write(command)
            await writer.drain()
            logger.info(f"发送到TCP客户端 {client_id}: {command.hex(':')}")
            success = True
        except Exception as e:
            logger.error(f"发送到TCP客户端 {client_id} 失败: {e}")
            # 移除失败的客户端
            if client_id in tcp_clients:
                del tcp_clients[client_id]
    
    # 如果所有客户端都发送失败，广播断开状态
    if not tcp_clients:
        await manager.broadcast({"event": "board_status", "status": "disconnected"})
    
    return success

def create_command(op_code: str, data_value: int = 0) -> bytes:
    """创建标准格式的命令
    
    Args:
        op_code: 操作码，单个字符
        data_value: 数据值，默认为0
        
    Returns:
        格式化的命令字节串
    """
    # 确保数据值是一个3位的字符串
    data_str = f"{data_value:03d}"
    return b'\xff' + op_code.encode('ascii') + data_str.encode('ascii')

def json_to_tcp_command(json_msg: dict) -> Optional[bytes]:
    """将JSON消息转换为TCP命令"""
    try:
        event = json_msg.get("event")
        
        # 处理不同类型的事件
        if event == "set_mode":
            # 模式设置
            return create_command('M')
        
        elif event == "actuator":
            # 动作机构控制
            target = json_msg.get("target")
            action = json_msg.get("action")
            
            if target == "gate0" and action == "on":
                return create_command('A')
            elif target == "gate0" and action == "off":
                return create_command('B')
            elif target == "gate1" and action == "on":
                return create_command('C')
            elif target == "gate1" and action == "off":
                return create_command('D')
            elif target == "blocker" and action == "on":
                return create_command('F')
            elif target == "blocker" and action == "off":
                return create_command('E')
        
        elif event == "macro":
            # 宏命令
            data = json_msg.get("data")
            
            if data == "robot_down":
                return create_command('G')
            elif data == "robot_up":
                return create_command('H')
        
        elif event == "set_speed":
            # 传送带速度设置
            data = json_msg.get("data")
            
            if data == "stop":
                return create_command('I')
            elif data == "low":
                return create_command('J')
            elif data == "medium":
                return create_command('K')
            elif data == "high":
                return create_command('L')
        
        elif event == "set_stamp":
            # 印章选择
            data = json_msg.get("data")
            
            if data == 0:
                return create_command('R')
            elif data == 1:
                return create_command('S')
            elif data == 2:
                return create_command('T')
        
        elif event == "servo_pwm":
            # 舵机PWM控制 - 修正的逻辑
            data = json_msg.get("data", {})
            servo_id = data.get("id")
            value = data.get("value")
            
            try:
                if value is None:
                    logger.warning("舵机PWM命令中缺少 'value'")
                    return None
                
                # 确保值是整数
                value = int(value)
            except (ValueError, TypeError) as e:
                logger.error(f"无效的舵机PWM值: {value}, 错误: {e}")
                return None
            
            # 根据舵机ID选择正确的操作码
            if servo_id == 0:
                op_code = 'U'  # 底部舵机
            elif servo_id == 1:
                op_code = 'V'  # 中部舵机
            elif servo_id == 2:
                op_code = 'W'  # 前部舵机
            else:
                logger.warning(f"未知的舵机ID: {servo_id}")
                return None
            
            # 使用通用命令创建函数
            return create_command(op_code, value)
        
        elif event == "clear_data" or event == "clear_count":
            # 清空计数
            return create_command('N')
        
        elif event == "poll_data" or event == "refresh_data":
            # 轮询数据，这里可以发送一个特定命令或者不做任何操作
            # 在这个例子中，我们不发送任何命令，因为假设控制主机会定期发送数据
            pass
        
        logger.warning(f"未知的JSON命令: {json_msg}")
        return None
    
    except Exception as e:
        logger.error(f"解析JSON命令失败: {e}")
        return None

@app.websocket("/ws")
async def websocket_endpoint(websocket: WebSocket):
    await manager.connect(websocket)
    
    # 发送当前TCP连接状态
    await websocket.send_json({
        "event": "board_status", 
        "status": "connected" if tcp_clients else "disconnected"
    })
    
    try:
        while True:
            # 接收WebSocket消息
            data = await websocket.receive_text()
            logger.info(f"从WebSocket接收: {data}")
            
            try:
                json_msg = json.loads(data)
                tcp_command = json_to_tcp_command(json_msg)
                
                if tcp_command:
                    # 发送TCP命令到所有连接的TCP客户端
                    success = await send_to_tcp_clients(tcp_command)
                    if not success:
                        await websocket.send_json({
                            "event": "server_response", 
                            "data": "err: 没有连接的TCP客户端"
                        })
                else:
                    # 某些命令可能不需要发送到TCP，或者是无效命令
                    logger.info(f"跳过TCP命令发送: {json_msg}")
            
            except json.JSONDecodeError:
                logger.error(f"无效的JSON: {data}")
                await websocket.send_json({
                    "event": "server_response", 
                    "data": "err: 无效的JSON格式"
                })
            
    except WebSocketDisconnect:
        manager.disconnect(websocket)
    except Exception as e:
        logger.error(f"WebSocket错误: {e}")
        manager.disconnect(websocket)

# 添加静态文件服务
# 检查当前目录是否有前端文件
if os.path.exists('index.html'):
    # 直接从当前目录提供静态文件
    app.mount("/", StaticFiles(directory=".", html=True), name="static")
    logger.info("已从当前目录挂载静态文件")
else:
    logger.warning("当前目录中未找到index.html，无法提供前端页面")

@app.get("/")
async def root():
    """API根路径"""
    # 如果存在index.html，则直接返回它
    if os.path.exists('index.html'):
        return FileResponse('index.html')
    # 否则返回API信息
    return {"message": "智能流水线云端控制系统 API"}

@app.get("/status")
async def status():
    """服务器状态"""
    return {
        "tcp_server_running": tcp_server_running,
        "tcp_clients": len(tcp_clients),
        "websocket_clients": len(manager.active_connections)
    }

@app.on_event("startup")
async def startup_event():
    """服务器启动时执行"""
    # 启动TCP服务器
    asyncio.create_task(start_tcp_server())

if __name__ == "__main__":
    uvicorn.run("server:app", host="0.0.0.0", port=WS_PORT, reload=True) 