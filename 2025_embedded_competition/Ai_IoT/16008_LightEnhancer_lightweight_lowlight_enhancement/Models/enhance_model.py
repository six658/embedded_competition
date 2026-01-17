import numpy as np

import torch
import torch.nn as nn
import torch.nn.functional as F


# 用转置卷积模拟双线性上采样
def get_bilinear_filter(filter_shape, upscale_factor):
        # filter_shape is [c, k]
        kernel_size = 2*upscale_factor - upscale_factor%2
        if kernel_size % 2 == 1:
            centre_location = upscale_factor - 1
        else:
            centre_location = upscale_factor - 0.5
            
        bilinear = np.zeros([filter_shape[0], 1, filter_shape[1], filter_shape[1]], dtype='float32')
        for x in range(filter_shape[1]):
            for y in range(filter_shape[1]):
                value = (1 - abs((x - centre_location)/ upscale_factor)) * (1 - abs((y - centre_location)/ upscale_factor))
                bilinear[:, 0, x, y] = value
                
        return bilinear


class BilinearUpsample(nn.Module):
    def __init__(self, c):
        super().__init__()
        self.up = nn.ConvTranspose2d(c, c, 4, 2, 1, groups=c, bias=False)
        self.up.weight.data = torch.from_numpy(get_bilinear_filter([c, 4], 2))
        self.up.weight.requires_grad = False
    
    def forward(self, x):
        return self.up(x)


class EnhanceNet(nn.Module):
    def __init__(self, num_fusion, number_f=32, bias=True, niter=8, return_curve=False, train_mode=False):
        super().__init__()
        
        self.number_f = number_f
        self.niter = niter
        self.return_curve = return_curve
        self.train_mode = train_mode
        
        # ==================== 编码器 ====================
        self.encoder1 = nn.Sequential(
            nn.Conv2d(3, number_f, 3, 1, 1, bias=bias),
            nn.ReLU(inplace=True)
        )
        self.encoder2 = nn.Sequential(
            nn.MaxPool2d(2),
            nn.Conv2d(number_f, number_f*2, 3, 1, 1, bias=bias),
            nn.ReLU(inplace=True)
        )
        self.encoder3 = nn.Sequential(
            nn.MaxPool2d(2),
            nn.Conv2d(number_f*2, number_f*4, 3, 1, 1, bias=bias),
            nn.ReLU(inplace=True)
        )
        
        # ==================== FPN横向连接 ====================
        self.lat1 = nn.Conv2d(number_f*4, number_f, 1, bias=bias)
        self.lat2 = nn.Conv2d(number_f*2, number_f, 1, bias=bias)
        
        # ==================== 参数预测头 ====================
        self.curve_head = nn.Sequential(
            nn.Conv2d(number_f, number_f, 3, 1, 1, bias=bias),
            nn.ReLU(inplace=True),
            nn.Conv2d(number_f, 3*niter, 3, 1, 1, bias=bias)
        )
        
        self.up = BilinearUpsample(number_f) if not train_mode else nn.UpsamplingBilinear2d(scale_factor=2)
        self.dn = nn.AvgPool2d(2)
        self.up_curve_map = BilinearUpsample(3*niter) if not train_mode else nn.UpsamplingBilinear2d(scale_factor=2)
        
        if not train_mode:
            self.fusion = nn.Conv2d(3, 3, 1, groups=3, bias=False)
            self.fusion.weight.data = torch.ones_like(self.fusion.weight.data) / num_fusion
            self.fusion.weight.requires_grad = False

    def forward(self, x):
        # ----------------- 多帧融合 -----------------
        if not self.train_mode:
            x = sum(x)
            x = self.fusion(x)
        
        xd = self.dn(x)            
        # ----------------- 编码 -----------------
        e1 = self.encoder1(xd)
        e2 = self.encoder2(e1)
        e3 = self.encoder3(e2)
        # ----------------- FPN融合 -----------------
        p3 = self.lat1(e3)
        p2 = self.lat2(e2)
        
        p3_to_p2 = self.up(p3) # F.interpolate(p3, scale_factor=2) # 没用F.interpolate是因为转caffe量化时报错了，不知道原因，所以用转置卷积模拟了双线性上采样
        fused_p2 = p2 + p3_to_p2
        final_feature = self.up(fused_p2) # F.interpolate(fused_p2, scale_factor=2)
        # ----------------- 参数预测 -----------------
        x_r = F.tanh(self.curve_head(final_feature))
        x_r = self.up_curve_map(x_r)
        rs = torch.split(x_r, 3, dim=1)
        # ----------------- 迭代增强 -----------------
        for i in range(self.niter):
            x = x + rs[i] * (x * x - x)
        
        return x if not self.return_curve else (x_r, x)


if __name__ == "__main__":
    # 测试代码是否能正常运行
    m = EnhanceNet(num_fusion=5, number_f=32, bias=True, niter=8, return_curve=False, train_mode=False)
    m([torch.ones([1,3,480,800]) for _ in range(5)])
    
    