# import asyncio
# import websockets
# import os
# import json
# import base64
# import io
# import numpy as np
# import open3d as o3d
# from PIL import Image
# from watchdog.observers import Observer
# from watchdog.events import FileSystemEventHandler

# # 配置部分
# WATCH_FOLDER = "/root/XiaoanDirectDocker_EmbeddedServer/assist/demo_out"  # 替换为你需要监听的文件夹路径
# SERVER_PORT = 8765
# CLIENTS = set()  # 存储当前连接的客户端

# '''
# 工具函数
# '''
# def encode_file_to_base64(path):
#     with open(path, "rb") as f:
#         return base64.b64encode(f.read()).decode('utf-8')

# def encode_numpy_to_base64(array):
#     buffer = io.BytesIO()
#     np.save(buffer, array)
#     return base64.b64encode(buffer.getvalue()).decode('utf-8')

# try:
#     resample = Image.Resampling.LANCZOS
# except AttributeError:
#     resample = Image.ANTIALIAS  # Pillow < 10

# def resize_and_encode_image(path, target_size=(4032, 3024)):
#     img = Image.open(path)
#     img = img.convert("RGB")
#     img = img.resize(target_size, resample)

#     buffer = io.BytesIO()
#     img.save(buffer, format="JPEG", quality=90)
#     return base64.b64encode(buffer.getvalue()).decode('utf-8')

# # 处理 WebSocket 连接
# async def handler(websocket, path):
#     print("Client connected.")
#     CLIENTS.add(websocket)
#     try:
#         await websocket.wait_closed()
#     finally:
#         CLIENTS.remove(websocket)
#         print("Client disconnected.")

# # 发送文件函数
# async def send_files(websocket, folder_path):
#     print(f"Sending files in {folder_path} to client...")
#     await asyncio.sleep(2)  # 延迟2秒

#     for root, dirs, files in os.walk(folder_path):
#         #发图
#         for file in files:
#             if file.endswith(".jpg"):
#                 file_path = os.path.join(root, file)
#                 rel_path = os.path.relpath(file_path, WATCH_FOLDER)
#                 print(f"Sending file: {rel_path}")

#                 try:
#                     img_b64 = resize_and_encode_image(file_path, target_size=(4032, 3024))

#                     # 先发送文件名和大小
#                     await websocket.send(json.dumps({
#                         "type": "image",
#                         "filename": file,
#                         "data": img_b64
#                     }))
#                 except Exception as e:
#                     print(f"Error sending {file}: {e}")
#         # 发点云
#         for file in files:
#             if file.endswith(".ply"):
#                 file_path = os.path.join(root, file)
#                 rel_path = os.path.relpath(file_path, WATCH_FOLDER)
#                 print(f"Sending file: {rel_path}")

#                 try:
#                     pcd = o3d.io.read_point_cloud(file_path)
#                     points = np.asarray(pcd.points).astype(np.float32)  # (N, 3)
#                     colors = np.asarray(pcd.colors).astype(np.float32)  # (N, 3)，范围为 [0.0, 1.0]
#                     pcd_array = np.hstack([points, colors])  # 每行为 [x, y, z, r, g, b]

#                     # 先发送文件名和大小
#                     await websocket.send(json.dumps({
#                         "type": "pointcloud",
#                         "filename": "cloud.ply",
#                         "data": encode_numpy_to_base64(pcd_array)
#                     }))
#                 except Exception as e:
#                     print(f"Error sending {file}: {e}")

#     # 发送结束标记
#     await websocket.send(json.dumps({"type": "done"}))

# # Watchdog 文件系统事件处理
# class FolderWatchHandler(FileSystemEventHandler):
#     def on_created(self, event):
#         if event.is_directory:
#             new_folder = event.src_path
#             print(f"New folder detected: {new_folder}")
#             for ws in CLIENTS:
#                 asyncio.create_task(send_files(ws, new_folder))

# # 启动 WebSocket 服务器
# start_server = websockets.serve(
#     handler,
#     "localhost",  # 监听本地地址
#     SERVER_PORT
# )

# # 启动 Watchdog 监听
# def start_watching():
#     event_handler = FolderWatchHandler()
#     observer = Observer()
#     observer.schedule(event_handler, path=WATCH_FOLDER, recursive=False)
#     observer.start()
#     print(f"Started watching folder: {WATCH_FOLDER}")
#     return observer

# # 主程序入口
# if __name__ == "__main__":
#     observer = start_watching()

#     # 启动 WebSocket 服务器
#     loop = asyncio.new_event_loop()
#     asyncio.set_event_loop(loop)

#     server_coroutine = websockets.serve(
#         handler,
#         "0.0.0.0",
#         SERVER_PORT
#     )
#     server = loop.run_until_complete(server_coroutine)

#     print(f"WebSocket server started on port {SERVER_PORT}")
#     try:
#         loop.run_forever()
#     except KeyboardInterrupt:
#         observer.stop()
#         observer.join()
#         server.close()
#         print("Server stopped.")
import asyncio
import websockets
import os
import json
import base64
import io
import numpy as np
import open3d as o3d
from PIL import Image
from watchdog.observers import Observer
from watchdog.events import FileSystemEventHandler

# 配置部分
os.environ["PY_SSIZE_T_CLEAN"] = "1"
WATCH_FOLDER = "/root/XiaoanDirectDocker_EmbeddedServer/assist/demo_out"  # 替换为你需要监听的文件夹路径
SERVER_PORT = 8766
CLIENTS = set()  # 存储当前连接的客户端

'''
工具函数
'''
def encode_file_to_base64(path):
    with open(path, "rb") as f:
        return base64.b64encode(f.read()).decode('utf-8')

def encode_numpy_to_base64(array):
    buffer = io.BytesIO()
    np.save(buffer, array)
    return base64.b64encode(buffer.getvalue()).decode('utf-8')

try:
    resample = Image.Resampling.LANCZOS
except AttributeError:
    resample = Image.ANTIALIAS  # Pillow < 10

def resize_and_encode_image(path, target_size=(4032*2, 3024*2)):
    img = Image.open(path)
    img = img.convert("RGB")
    img = img.resize(target_size, resample)

    buffer = io.BytesIO()
    img.save(buffer, format="JPEG", quality=90)
    return base64.b64encode(buffer.getvalue()).decode('utf-8')


# 处理 WebSocket 连接
async def handler(websocket):
    print("Client connected.")
    CLIENTS.add(websocket)
    try:
        await websocket.wait_closed()
    finally:
        CLIENTS.remove(websocket)
        print("Client disconnected.")


# 发送文件函数
async def send_files(websocket, folder_path):
    print(f"Sending files in {folder_path} to client...")
    await asyncio.sleep(2)  # 延迟2秒

    for root, dirs, files in os.walk(folder_path):
        # 发图
        for file in files:
            if file=="raw_image.jpg" or file=="bike_mask.jpg":
                file_path = os.path.join(root, file)
                rel_path = os.path.relpath(file_path, WATCH_FOLDER)
                print(f"Sending file: {rel_path}")

                try:
                    img_b64 = resize_and_encode_image(file_path, target_size=(4032*2, 3024*2))

                    # 先发送文件名和大小
                    await websocket.send(json.dumps({
                        "type": "image",
                        "filename": file,
                        "data": img_b64
                    }))
                except Exception as e:
                    print(f"Error sending {file}: {e}")

        # 发点云
        for file in files:
            if file.endswith(".ply"):
                file_path = os.path.join(root, file)
                rel_path = os.path.relpath(file_path, WATCH_FOLDER)
                print(f"Sending file: {rel_path}")

                try:
                    pcd = o3d.io.read_point_cloud(file_path)
                    points = np.asarray(pcd.points).astype(np.float32)  # (N, 3)
                    colors = np.asarray(pcd.colors).astype(np.float32)  # (N, 3)，范围为 [0.0, 1.0]
                    pcd_array = np.hstack([points, colors])  # 每行为 [x, y, z, r, g, b]

                    # 先发送文件名和大小
                    await websocket.send(json.dumps({
                        "type": "pointcloud",
                        "filename": "cloud.ply",
                        "data": encode_numpy_to_base64(pcd_array)
                    }))
                except Exception as e:
                    print(f"Error sending {file}: {e}")

    # 发送结束标记
    await websocket.send(json.dumps({"type": "done"}))


# Watchdog 文件系统事件处理
class FolderWatchHandler(FileSystemEventHandler):
    def on_created(self, event):
        if event.is_directory:
            new_folder = event.src_path
            print(f"New folder detected: {new_folder}")
            for ws in CLIENTS:
                # 使用 asyncio.run_coroutine_threadsafe 提交协程到主线程的事件循环
                asyncio.run_coroutine_threadsafe(send_files(ws, new_folder), ws.loop)
                # 这段代码是在 Watchdog 的监听线程（Thread-1）中执行的，而 asyncio.create_task() 必须在有 正在运行的事件循环 的线程中使用。然而，默认情况下只有主线程有一个事件循环，并且默认是不运行的（除非你主动启动了它）。
                #asyncio.create_task(send_files(ws, new_folder))


# 启动 Watchdog 监听
def start_watching():
    event_handler = FolderWatchHandler()
    observer = Observer()
    observer.schedule(event_handler, path=WATCH_FOLDER, recursive=False)
    observer.start()
    print(f"Started watching folder: {WATCH_FOLDER}")
    return observer


# 主程序入口
if __name__ == "__main__":
    observer = start_watching()

    async def main():
        # 每隔30秒发送一次ping,等待pong最多60秒
        async with websockets.serve(handler, "0.0.0.0", SERVER_PORT,ping_interval=20):
            print(f"WebSocket server started on port {SERVER_PORT}")
            await asyncio.Future()  # run forever

    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        print("Stopping server...")
        observer.stop()
        observer.join()
        print("Server stopped.")