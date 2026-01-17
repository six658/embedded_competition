# #coding:utf-8
# from ultralytics import YOLO
# import cv2

# # 所需加载的模型目录
# # path = 'models/best.pt'
# path = 'runs/detect/train/weights/best.pt'
# # 需要检测的图片地址
# img_path = "TestFiles/Riped tomato_8.jpeg"

# # 加载预训练模型
# # conf	0.25	object confidence threshold for detection
# # iou	0.7	intersection over union (IoU) threshold for NMS
# model = YOLO(path, task='detect')
# # model = YOLO(path, task='detect',conf=0.5)


# # 检测图片
# results = model(img_path)
# res = results[0].plot()
# # res = cv2.resize(res,dsize=None,fx=2,fy=2,interpolation=cv2.INTER_LINEAR)
# cv2.imshow("YOLOv8 Detection", res)
# cv2.waitKey(0)

#coding:utf-8
from ultralytics import YOLO
import cv2

# 所需加载的模型目录
# path = 'models/best.pt'
path = 'runs/detect/train27/weights/best.pt'
# 需要检测的图片地址
img_path = "./2_1.jpg"

# 加载预训练模型
model = YOLO(path, task='detect')

# 检测图片
results = model(img_path)

# 获取检测结果的框，置信度和类别
boxes = results[0].boxes.xyxy  # Get bounding box coordinates (x1, y1, x2, y2)
confs = results[0].boxes.conf  # Confidence scores
cls_ids = results[0].boxes.cls  # Class IDs

# 获取图片尺寸，用于坐标归一化
img = cv2.imread(img_path)
img_height, img_width, _ = img.shape

# Loop through all the detected boxes and convert to YOLOv8 format
for i in range(len(boxes)):
    x1, y1, x2, y2 = boxes[i]  # Coordinates of the bounding box
    conf = confs[i]  # Confidence of the bounding box
    cls_id = cls_ids[i]  # Class ID of the detected object

    # Convert to YOLOv8 format: center_x, center_y, width, height
    x_center = (x1 + x2) / 2.0 / img_width
    y_center = (y1 + y2) / 2.0 / img_height
    w = (x2 - x1) / img_width
    h = (y2 - y1) / img_height

    # Print the YOLOv8 format coordinates for each detected box
    print(f"Class ID: {cls_id}, Confidence: {conf:.2f}")
    print(f"YOLOv8 Coordinates: {x_center:.6f} {y_center:.6f} {w:.6f} {h:.6f}")

    # Visualize the bounding box and class label on the image
    label = f"{cls_id} {conf:.2f}"
    color = (0, 255, 0)  # Green color for the box (can be customized)
    cv2.rectangle(img, (int(x1), int(y1)), (int(x2), int(y2)), color, 2)
    cv2.putText(img, label, (int(x1), int(y1) - 10), cv2.FONT_HERSHEY_SIMPLEX, 0.5, color, 2)

# Display the annotated image
cv2.imshow("YOLOv8 Detection", img)
cv2.waitKey(0)
