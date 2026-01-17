import sys
from PyQt5.QtWidgets import QApplication
from gui import MainWindow
from websocket_client import WebSocketClient

if __name__ == "__main__":
    app = QApplication(sys.argv)
    window = MainWindow()
    window.show()

    # 启动 WebSocket 客户端，连接服务器地址（修改为你的服务器 IP 和端口）
    #ws_uri = "ws://120.77.172.237:8765"
    ws_uri = "ws://localhost:8766"

    ws_client = WebSocketClient(ws_uri, window)
    ws_client.start()

    sys.exit(app.exec_())
