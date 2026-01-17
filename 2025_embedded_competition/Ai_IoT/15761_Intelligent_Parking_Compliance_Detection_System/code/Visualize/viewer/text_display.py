
from PyQt5.QtWidgets import QLabel
from PyQt5.QtCore import Qt

class TextDisplay(QLabel):
    def __init__(self):
        super().__init__()
        self.setAlignment(Qt.AlignTop | Qt.AlignLeft)
        self.setStyleSheet("background-color: #f5f5f5; font-size: 14px; padding: 10px;")
        self.setWordWrap(True)
        self.setText("等待文字...")

    def update_text(self, text):
        #print(f"🖋️ 正在更新文本显示区域:\n{text}")
        try:
            self.setText(text)
        except Exception as e:
            print(f"❌ QLabel 设置文本失败: {e}")

