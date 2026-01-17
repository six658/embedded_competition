import os
import time
import json

import numpy as np
from PIL import Image, ImageFile
import matplotlib.pyplot as plt
import torch
from torchvision import transforms

from network_files import MaskRCNN
from backbone import resnet50_fpn_backbone
from draw_box_utils import draw_objs

class predictor:
    def __init__(self):
        self.num_classes = 1  # 不包含背景
        self.box_thresh = 0.8
        self.weights_path = r"Ebike2.pth"
        self.label_json_path = 'Electric_bike_includes.json'

        # get devices
        self.device = torch.device("cuda:0" if torch.cuda.is_available() else "cpu")
        print("using {} device.".format(self.device))

        # create model
        backbone = resnet50_fpn_backbone()
        self.model = MaskRCNN(backbone,
                     num_classes=self.num_classes+1,
                     rpn_score_thresh=self.box_thresh,
                     box_score_thresh=self.box_thresh)
    
        # load train weights
        assert os.path.exists(self.weights_path), "{} file dose not exist.".format(self.weights_path)
        self.weights_dict = torch.load(self.weights_path, map_location='cpu')
        self.weights_dict = self.weights_dict["model"] if "model" in self.weights_dict else self.weights_dict
        self.model.load_state_dict(self.weights_dict)
        self.model.to(self.device)


        self.model.eval()  
    
    def sort_masks_by_horizontal_position(self,masks: np.ndarray) -> np.ndarray:
        """
        masks: ndarray of shape [batch, h, w], with values 0 or 1
        返回：new_masks 按照目标从左到右排序后的 mask ndarray
        """
        batch_size, h, w = masks.shape

        # 创建列坐标权重：[w]
        col_weights = np.arange(w, dtype=np.float32)

        # 计算每个 mask 的平均列坐标（横向重心）
        col_sums = masks.sum(axis=1)            # [batch, w]
        total_per_mask = col_sums.sum(axis=1)   # [batch]
        weighted_col = (col_sums * col_weights).sum(axis=1)  # [batch]

        # 避免除以零
        epsilon = 1e-8
        mean_col = weighted_col / (total_per_mask + epsilon)

        # 根据 mean_col 排序，得到排序后的索引
        sorted_indices = np.argsort(mean_col)

        # 使用索引获取排序后的 mask
        new_masks = masks[sorted_indices]

        return new_masks

    def predict(self, original_img:ImageFile)-> np.ndarray:
        '''
        prama: original_img: PIL Image
        return: np.ndarray
        note : return mask[count, h, w],  count is the number of objects
        '''

        # from pil image to tensor, do not normalize image
        data_transform = transforms.Compose([transforms.ToTensor()])
        img = data_transform(original_img)

        # expand batch dimension
        img = torch.unsqueeze(img, dim=0)

        with torch.no_grad():
            # init
            img_height, img_width = img.shape[-2:]
            init_img = torch.zeros((1, 3, img_height, img_width), device=self.device)
            self.model(init_img)

            predictions = self.model(img.to(self.device))[0]


            predict_boxes = predictions["boxes"].to("cpu").numpy()
            predict_classes = predictions["labels"].to("cpu").numpy()
            predict_scores = predictions["scores"].to("cpu").numpy()
            predict_mask = predictions["masks"].to("cpu").numpy()
            predict_mask = np.squeeze(predict_mask, axis=1)
            # sort masks by horizontal position
            predict_mask = self.sort_masks_by_horizontal_position(predict_mask)

        return predict_mask
        



if __name__ == "__main__":
    maskj_rcnn = predictor()

    img_path = "./test5.jpg"
    original_img = Image.open(img_path).convert('RGB')

    result = maskj_rcnn.predict(original_img)
    print(result.shape)