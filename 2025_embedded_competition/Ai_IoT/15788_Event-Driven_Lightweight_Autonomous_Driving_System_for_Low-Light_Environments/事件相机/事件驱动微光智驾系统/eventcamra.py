import sys
import math
import socket
import numpy as np
import cv2
import queue
import threading
import time
import collections
from PyQt6.QtWidgets import QApplication, QMainWindow, QWidget
from PyQt6.QtCore import QTimer, QDateTime, Qt, QPropertyAnimation, QEasingCurve, pyqtSignal, QObject
from PyQt6.QtGui import QImage, QPixmap
from PyQt6.QtWidgets import QGraphicsOpacityEffect
import ui_rc
# 替换为您的实际UI模块名
from ui_wurenjiashi import Ui_Form


class VideoSignal(QObject):
    """信号类，用于在Qt主线程中更新图像"""
    image_updated = pyqtSignal(QImage)


class MainWindow(QMainWindow):
    def __init__(self):
        super().__init__()

        # UI初始化
        self.ui = Ui_Form()
        self.ui.setupUi(self)
        self.setWindowFlags(Qt.WindowType.FramelessWindowHint)

        # 初始化计时器
        self.timer = QTimer(self)
        self.timer.timeout.connect(self.update_labels)
        self.timer.start(1000)
        self.update_labels()

        # 初始化状态
        self.has_switched = False
        self.video_signal = VideoSignal()
        self.running = False  # 控制线程是否运行

        # 连接信号到槽
        if hasattr(self.ui, 'pushButton'):
            self.ui.pushButton.clicked.connect(self.switch_to_page2)
        self.ui.stackedWidget.setCurrentIndex(0)

        # 连接视频信号到更新函数
        self.video_signal.image_updated.connect(self.update_label14)

        # 设置label14属性
        self.ui.label_14.setAlignment(Qt.AlignmentFlag.AlignCenter)
        self.ui.label_14.setScaledContents(True)

    def switch_to_page2(self):
        """切换到第二个页面并启动摄像头处理线程"""
        self.ui.stackedWidget.setCurrentIndex(1)
        self.has_switched = True

        # 如果尚未启动摄像头，则启动
        if not self.running:
            self.start_camera()

    def start_camera(self):
        """启动摄像头处理线程"""
        self.running = True

        # 创建队列
        self.frame_queue = queue.Queue(maxsize=1024 * 100)
        self.img_queue = queue.Queue(maxsize=320 * 320 * 100)

        # 算法参数
        self.base_dt = 5000  # 初始时间窗口（微秒）
        self.decode_depth = 500  # 每次解码的事件包数量
        self.frame_count = 0
        self.display_fps = 0

        # 创建并启动线程
        self.t_get = threading.Thread(target=self.get_data, name='t_get', daemon=True)
        self.t_parse = threading.Thread(target=self.frame_parse, args=(self.frame_queue, self.img_queue),
                                        name='t_parse', daemon=True)
        self.t_display = threading.Thread(target=self.img_display, args=(self.img_queue,), name='t_display',
                                          daemon=True)

        self.t_get.start()
        self.t_parse.start()
        self.t_display.start()

        # 启动帧率统计
        self.timer_function()

    def update_labels(self):
        """更新时间、日期和上午/下午标签"""
        now = QDateTime.currentDateTime()

        # 更新时间 (显示在 label_6)
        time_text = now.toString("hh:mm:ss")
        self.ui.label_6.setText(time_text)
        self.ui.label_13.setText(time_text)

        # 更新日期 (显示在 label_7)
        date_text = now.toString("yyyy-MM-dd")
        self.ui.label_7.setText(date_text)

        # 更新上午/中午/下午 (显示在 label_8)
        hour = now.time().hour()
        if 6 <= hour < 12:
            period = "上午"
        elif 12 <= hour < 18:
            period = "下午"
        else:
            period = "晚上"
        self.ui.label_8.setText(period)

    def update_label14(self, qimage):
        """在label14上显示图像"""
        pixmap = QPixmap.fromImage(qimage)
        self.ui.label_14.setPixmap(pixmap)

    def timer_function(self):
        """定时更新帧率信息"""
        if hasattr(self, 'frame_count') and hasattr(self, 'display_fps') and self.running:
            fps = self.frame_count
            disp = self.display_fps
            self.frame_count = 0
            self.display_fps = 0
            print(f'decodes/s={fps}, disp/s={disp}, current_dt={self.base_dt}')

            # 每秒调用一次
            QTimer.singleShot(1000, self.timer_function)

    # ========== 事件相机处理函数 ==========
    def adaptive_time_window(self, prev_data, new_data, base_dt=5000, delta=1000):
        def decode_frame(data):
            img_r = np.zeros((320, 320), dtype=np.uint16)
            img_g = np.zeros((320, 320), dtype=np.uint16)

            data = np.frombuffer(data, dtype=np.uint32)
            cd_type = data >> 28
            x = (data >> 11) & 0x7FF
            y = data & 0x7FF

            valid = (x < 320) & (y < 320)
            x = x[valid]
            y = y[valid]
            cd_type = cd_type[valid]

            mask_p = (cd_type == 0)
            mask_n = (cd_type == 1)

            np.add.at(img_r, (y[mask_p], x[mask_p]), 10)
            np.add.at(img_g, (y[mask_n], x[mask_n]), 10)

            return img_r, img_g

        img_r2, img_g2 = decode_frame(new_data)
        yellow_mask = (img_r2 > 0) & (img_g2 > 0)
        Ne = np.sum(yellow_mask)

        lower_thresh = 100
        upper_thresh = 1000

        if Ne > upper_thresh:
            base_dt = max(1000, base_dt - delta)
        elif Ne < lower_thresh:
            base_dt = min(20000, base_dt + delta)

        return base_dt

    def get_data(self):
        """数据接收线程"""
        host = '192.168.3.3'
        port = 51234
        udp_socket = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        udp_socket.bind((host, port))

        frame_data = b''
        prev_data = None
        print('开始接收事件流...')
        pkg_cnt = 0

        while self.running:
            try:
                data, addr = udp_socket.recvfrom(1024)
                frame_data += data
                pkg_cnt += 1

                if pkg_cnt >= self.decode_depth:
                    pkg_cnt = 0
                    if prev_data is not None:
                        self.base_dt = self.adaptive_time_window(prev_data, frame_data, self.base_dt)
                    prev_data = frame_data
                    self.frame_queue.put(frame_data)
                    frame_data = b''

            except Exception as e:
                print(f"接收数据错误: {e}")
                break

        udp_socket.close()

    def evt20_decode(self, data):
        """图像生成函数"""
        img_r = np.zeros((320, 320), dtype=np.uint16)
        img_g = np.zeros((320, 320), dtype=np.uint16)

        data = np.frombuffer(data, dtype=np.uint32)
        cd_type = data >> 28
        x = (data >> 11) & 0x7FF
        y = data & 0x7FF

        valid = (x < 320) & (y < 320)
        x = x[valid]
        y = y[valid]
        cd_type = cd_type[valid]

        mask_p = (cd_type == 0)
        mask_n = (cd_type == 1)

        np.add.at(img_r, (y[mask_p], x[mask_p]), 10)
        np.add.at(img_g, (y[mask_n], x[mask_n]), 10)

        img_r = np.clip(img_r, 0, 255).astype(np.uint8)
        img_g = np.clip(img_g, 0, 255).astype(np.uint8)

        pseudo_img = np.zeros((320, 320, 3), dtype=np.uint8)
        pseudo_img[:, :, 2] = img_r
        pseudo_img[:, :, 1] = img_g

        pseudo_img = cv2.medianBlur(pseudo_img, 3)
        pseudo_img = cv2.convertScaleAbs(pseudo_img, alpha=2.5, beta=10)

        return pseudo_img

    def frame_parse(self, frame_queue, img_queue):
        """解码线程"""
        while self.running:
            try:
                frame = frame_queue.get(timeout=1)
                self.frame_count += 1
                img = self.evt20_decode(frame)
                img_queue.put(img)
            except queue.Empty:
                continue
            except Exception as e:
                print(f"解析错误: {e}")
                break

    # ========== 车道线检测模块 ==========
    class LaneController:
        def __init__(self, width=320, height=320):
            self.width = width
            self.height = height
            self.offset_history = collections.deque(maxlen=5)
            self.last_control_time = time.time()
            self.control_interval = 0.2
            self.sensitivity = 15
            self.prev_left_slope = 0.5
            self.prev_right_slope = -0.5
            self.steering_active = False
            self.steering_start_time = 0
            self.steering_duration = 0
            self.steering_direction = ""
            self.base_steering_time = 400

        def calculate_steering_time(self, offset):
            """计算转向时间（毫秒）"""
            max_offset = self.width // 2
            offset_ratio = min(abs(offset) / max_offset, 1.0)
            base_time = self.base_steering_time + 300 * offset_ratio
            time_factor = max(0.6, 1.5 - self.sensitivity / 30)
            return base_time * time_factor / 1000

        def update_steering_params(self, success):
            """根据转向结果更新参数"""
            if success:
                self.base_steering_time *= 0.97
            else:
                self.base_steering_time *= 1.05
            self.base_steering_time = max(200, min(800, self.base_steering_time))

        def event_based_lane_detection(self, img):
            """基于事件特征的车道检测"""
            r_channel = img[:, :, 2]
            g_channel = img[:, :, 1]
            yellow_mask = cv2.bitwise_and(r_channel, g_channel)
            _, yellow_mask = cv2.threshold(yellow_mask, 30, 255, cv2.THRESH_BINARY)
            lane_features = cv2.addWeighted(r_channel, 0.7, yellow_mask, 0.3, 0)
            mean_val = np.mean(lane_features[lane_features > 10])
            _, binary = cv2.threshold(lane_features, max(30, mean_val * 0.8), 255, cv2.THRESH_BINARY)
            kernel = np.ones((3, 3), np.uint8)
            processed = cv2.morphologyEx(binary, cv2.MORPH_CLOSE, kernel)
            return processed, yellow_mask

        def detect_lanes(self, processed, yellow_mask):
            """检测车道线并计算偏移量"""
            edges = cv2.Canny(processed, 50, 150)
            roi_vertices = np.array([[
                (0, int(self.height * 0.6)),
                (0, self.height),
                (self.width, self.height),
                (self.width, int(self.height * 0.6))
            ]], dtype=np.int32)
            mask = np.zeros_like(edges)
            cv2.fillPoly(mask, roi_vertices, 255)
            masked_edges = cv2.bitwise_and(edges, mask)
            lines = cv2.HoughLinesP(masked_edges, 1, np.pi / 180,
                                    threshold=25,
                                    minLineLength=30,
                                    maxLineGap=15)

            if lines is None:
                return None, None, 0

            left_lines = []
            right_lines = []

            for line in lines:
                x1, y1, x2, y2 = line[0]
                length = np.sqrt((x2 - x1) ** 2 + (y2 - y1) ** 2)
                mid_x = (x1 + x2) // 2
                mid_y = (y1 + y2) // 2
                weight = length * (2.0 if yellow_mask[mid_y, mid_x] > 0 else 1.0)
                slope = (y2 - y1) / (x2 - x1 + 1e-5)
                if abs(slope) > 0.3:
                    if slope < 0 and mid_x < self.width / 2:
                        left_lines.append((slope, weight, x1, y1, x2, y2))
                    elif slope > 0 and mid_x > self.width / 2:
                        right_lines.append((slope, weight, x1, y1, x2, y2))

            left_lane = self.fit_lane_line(left_lines, is_left=True)
            right_lane = self.fit_lane_line(right_lines, is_left=False)
            offset = self.calculate_lane_offset(left_lane, right_lane)
            return left_lane, right_lane, offset

        def fit_lane_line(self, lines, is_left=True):
            """拟合车道线，使用历史数据增强鲁棒性"""
            if not lines:
                if is_left:
                    return (self.prev_left_slope, self.height // 2, self.width // 4)
                else:
                    return (self.prev_right_slope, self.height // 2, 3 * self.width // 4)

            slopes = [slope for slope, _, _, _, _, _ in lines]
            weights = [weight for _, weight, _, _, _, _ in lines]
            avg_slope = np.average(slopes, weights=weights)

            points = []
            for slope, weight, x1, y1, x2, y2 in lines:
                points.append((x1, y1, weight))
                points.append((x2, y2, weight))

            total_weight = sum(weight for _, _, weight in points)
            ref_x = sum(x * weight for x, _, weight in points) / total_weight
            ref_y = sum(y * weight for _, y, weight in points) / total_weight

            if is_left:
                self.prev_left_slope = avg_slope
            else:
                self.prev_right_slope = avg_slope

            return (avg_slope, ref_y, ref_x)

        def calculate_lane_offset(self, left_lane, right_lane):
            """计算车道中心偏移"""
            left_slope, left_ref_y, left_ref_x = left_lane
            right_slope, right_ref_y, right_ref_x = right_lane

            if abs(left_slope) > 1e-5:
                left_bottom_x = left_ref_x + (self.height - left_ref_y) / left_slope
            else:
                left_bottom_x = self.width * 0.25

            if abs(right_slope) > 1e-5:
                right_bottom_x = right_ref_x + (self.height - right_ref_y) / right_slope
            else:
                right_bottom_x = self.width * 0.75

            lane_center = (left_bottom_x + right_bottom_x) / 2
            vehicle_center = self.width / 2
            offset = lane_center - vehicle_center
            return offset

        # 在MainWindow类中添加以下方法
        def send_control_command(self, cmd, duration=0):
            """发送控制指令给小车"""
            try:
                # 添加持续时间信息
                full_cmd = f"{cmd}:{duration:.3f}" if duration > 0 else cmd
                self.control_socket = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
                self.control_socket.sendto(full_cmd.encode(), (self.car_ip, self.car_port))
                print(f"Sent command: {full_cmd}")
            except Exception as e:
                print(f"Error sending command: {e}")

        # 在LaneController类中修改adjust_direction方法
        def adjust_direction(self, offset):
            current_time = time.time()

            # 转向中状态处理
            if self.steering_active:
                elapsed = current_time - self.steering_start_time
                if elapsed >= self.steering_duration:
                    self.send_control_command("FORWARD")  # 恢复直行
                    self.steering_active = False
                    # ... 后续评估代码 ...
                return

            # 控制频率限制
            if current_time - self.last_control_time < self.control_interval:
                return

            # 平滑偏移量
            self.offset_history.append(offset)
            smoothed_offset = sum(self.offset_history) / len(self.offset_history)

            # 动态灵敏度
            self.sensitivity = max(10, min(30, abs(smoothed_offset) * 0.5))

            # 偏移在阈值内直行
            if abs(smoothed_offset) < self.sensitivity:
                self.send_control_command("FORWARD")
                print(f"MAINTAIN: Straight | Offset: {smoothed_offset:.1f}px")
                self.last_control_time = current_time
                return

            # 计算转向时间并发送指令
            self.steering_duration = self.calculate_steering_time(smoothed_offset)
            self.steering_start_time = current_time
            self.steering_active = True

            if smoothed_offset < 0:  # 左转修正
                self.send_control_command("LEFT", self.steering_duration)
                self.steering_direction = "LEFT"
                print(f"ADJUST: Left | Duration: {self.steering_duration * 1000:.0f}ms")
            else:  # 右转修正
                self.send_control_command("RIGHT", self.steering_duration)
                self.steering_direction = "RIGHT"
                print(f"ADJUST: Right | Duration: {self.steering_duration * 1000:.0f}ms")

            self.last_control_time = current_time

    def img_display(self, img_queue):
        """图像显示处理线程"""
        lane_controller = self.LaneController()

        while self.running:
            try:
                img = img_queue.get(timeout=1)
                processed, yellow_mask = lane_controller.event_based_lane_detection(img)
                left_lane, right_lane, offset = lane_controller.detect_lanes(processed, yellow_mask)
                lane_controller.adjust_direction(offset)

                # 可视化处理
                display_img = img.copy()

                # 绘制ROI区域
                roi_vertices = np.array([[
                    (0, int(lane_controller.height * 0.6)),
                    (0, lane_controller.height),
                    (lane_controller.width, lane_controller.height),
                    (lane_controller.width, int(lane_controller.height * 0.6))
                ]], dtype=np.int32)
                cv2.polylines(display_img, [roi_vertices], True, (0, 255, 255), 1)

                # 绘制车道线
                if left_lane is not None:
                    slope, ref_y, ref_x = left_lane
                    if abs(slope) > 1e-5:
                        y1 = int(lane_controller.height * 0.6)
                        x1 = int(ref_x + (y1 - ref_y) / slope)
                        y2 = lane_controller.height
                        x2 = int(ref_x + (y2 - ref_y) / slope)
                        cv2.line(display_img, (x1, y1), (x2, y2), (0, 0, 255), 2)

                if right_lane is not None:
                    slope, ref_y, ref_x = right_lane
                    if abs(slope) > 1e-5:
                        y1 = int(lane_controller.height * 0.6)
                        x1 = int(ref_x + (y1 - ref_y) / slope)
                        y2 = lane_controller.height
                        x2 = int(ref_x + (y2 - ref_y) / slope)
                        cv2.line(display_img, (x1, y1), (x2, y2), (255, 0, 0), 2)

                # 绘制车道中心指示
                center_x = lane_controller.width // 2
                cv2.line(display_img, (center_x, 0), (center_x, lane_controller.height), (100, 100, 100), 1)
                cv2.circle(display_img, (center_x + int(offset), int(lane_controller.height * 0.7)), 5, (0, 255, 0), -1)
                cv2.line(display_img, (center_x, lane_controller.height),
                         (center_x + int(offset), int(lane_controller.height * 0.7)),
                         (0, 255, 0), 2)

                # 显示偏移量 - 字体调小
                cv2.putText(display_img, f"Offset: {offset:.1f}px", (10, 30),
                            cv2.FONT_HERSHEY_SIMPLEX, 0.5, (0, 255, 255), 1)

                # 显示当前控制状态 - 字体调小
                if lane_controller.steering_active:
                    status = f"{lane_controller.steering_direction} ({lane_controller.steering_duration * 1000:.0f}ms)"
                elif abs(offset) < lane_controller.sensitivity:
                    status = "FORWARD"
                else:
                    status = "LEFT" if offset < 0 else "RIGHT"
                cv2.putText(display_img, f"Status: {status}", (10, 50),
                            cv2.FONT_HERSHEY_SIMPLEX, 0.5, (0, 255, 0), 1)

                # 显示敏感度阈值 - 字体调小
                cv2.putText(display_img, f"Sensitivity: {lane_controller.sensitivity:.1f}px", (10, 70),
                            cv2.FONT_HERSHEY_SIMPLEX, 0.5, (200, 200, 0), 1)

                # 显示转向时间参数 - 字体调小
                cv2.putText(display_img, f"Steering: {lane_controller.base_steering_time:.0f}ms", (10, 90),
                            cv2.FONT_HERSHEY_SIMPLEX, 0.5, (200, 100, 0), 1)

                # 可视化高速运动区域
                yellow_overlay = np.zeros_like(display_img)
                yellow_overlay[:, :, 0] = 0
                yellow_overlay[:, :, 1] = 255
                yellow_overlay[:, :, 2] = 255
                yellow_overlay = cv2.bitwise_and(yellow_overlay, yellow_overlay, mask=yellow_mask)
                display_img = cv2.addWeighted(display_img, 0.7, yellow_overlay, 0.3, 0)

                # 关键修改：将图像缩放至640x640
                display_img = cv2.resize(display_img, (640, 640), interpolation=cv2.INTER_LINEAR)

                # 将OpenCV图像转换为Qt格式
                rgb_image = cv2.cvtColor(display_img, cv2.COLOR_BGR2RGB)
                h, w, ch = rgb_image.shape
                bytes_per_line = ch * w
                qimage = QImage(rgb_image.data, w, h, bytes_per_line, QImage.Format.Format_RGB888)

                # 通过信号发送图像到主线程
                self.video_signal.image_updated.emit(qimage)

            except queue.Empty:
                continue
            except Exception as e:
                print(f"显示错误: {e}")
                break

    def closeEvent(self, event):
        """窗口关闭时停止所有线程"""
        self.running = False
        super().closeEvent(event)


if __name__ == '__main__':
    app = QApplication(sys.argv)
    window = MainWindow()
    window.show()
    sys.exit(app.exec())