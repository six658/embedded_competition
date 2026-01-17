import os
import numpy as np
import cv2
import torch
import enhance_model


enhancer = enhance_model.EnhanceNet(num_fusion=5, number_f=32, bias=True, niter=8, return_curve=False, train_mode=False)
checkpoint = torch.load('./enhance.pt')
enhancer.load_state_dict(checkpoint, strict=False)
enhancer.eval()
root = 'data/train_data/'
with torch.no_grad():
    for f in os.listdir(root):
        img = cv2.imread(os.path.join(root, f)).astype(np.float32) / 255
        img_tensor = torch.from_numpy(img.transpose([2, 0, 1])[::-1].copy())[None]
        result = enhancer([img_tensor.clone() for _ in range(5)])
        cv2.imshow('img', img)
        cv2.imshow('result', result[0].cpu().numpy()[::-1].transpose([1, 2, 0]))
        cv2.waitKey()
        cv2.destroyAllWindows()
