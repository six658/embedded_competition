import torch
import torch.nn as nn
import numpy as np
import torch.nn.functional as F
import numpy


class LGrayWorld(nn.Module):

    def __init__(self):
        super(LGrayWorld, self).__init__()

    def forward(self, x ):
        b,c,h,w = x.shape

        mean_rgb = torch.mean(x,[2,3],keepdim=True)
        mr,mg, mb = torch.split(mean_rgb, 1, dim=1)
        Drg = torch.pow(mr-mg,2)
        Drb = torch.pow(mr-mb,2)
        Dgb = torch.pow(mb-mg,2)
        k = torch.pow(torch.pow(Drg,2) + torch.pow(Drb,2) + torch.pow(Dgb,2),0.5)


        return k


class LExposure(nn.Module):
    def __init__(self, patch_size, mean_val):
        super().__init__()
        self.pool = nn.AvgPool2d(patch_size)

        self.mean_val = mean_val

    def forward(self, x):
        x = torch.mean(x, dim=1, keepdim=True)
        mean = self.pool(x)

        Le_out = torch.mean(torch.pow(mean - self.mean_val, 2))

        return Le_out


class LSpatialConsistency(nn.Module):
    def __init__(self, patch_size=4):
        super().__init__()

        self.kernel_left = torch.FloatTensor([[0,0,0],[-1,1,0],[0,0,0]])[None, None]
        self.kernel_right = torch.FloatTensor([[0, 0, 0], [0, 1, -1], [0, 0, 0]])[None, None]
        self.kernel_up = torch.FloatTensor([[0, -1, 0], [0, 1, 0], [0, 0, 0]])[None, None]
        self.kernel_down = torch.FloatTensor([[0, 0, 0], [0, 1, 0], [0, -1, 0]])[None, None]

        self.pool = nn.AvgPool2d(patch_size)

    def forward(self, origin, enhance):
        if self.kernel_left.device != origin.device:
            self.kernel_left = self.kernel_left.to(origin.device)
            self.kernel_right = self.kernel_right.to(origin.device)
            self.kernel_up = self.kernel_up.to(origin.device)
            self.kernel_down = self.kernel_down.to(origin.device)

        #start
        origin_mean = torch.mean(origin, dim=1, keepdim=True)
        enhance_mean = torch.mean(enhance, dim=1, keepdim=True)

        origin_pool = self.pool(origin_mean)
        enhance_pool = self.pool(enhance_mean)

        D_origin_left = F.conv2d(origin_pool, self.kernel_left, padding=1)
        D_origin_right = F.conv2d(origin_pool, self.kernel_right, padding=1)
        D_origin_up = F.conv2d(origin_pool, self.kernel_up, padding=1)
        D_origin_down = F.conv2d(origin_pool, self.kernel_down, padding=1)

        D_enhance_left = F.conv2d(enhance_pool, self.kernel_left, padding=1)
        D_enhance_right = F.conv2d(enhance_pool, self.kernel_right, padding=1)
        D_enhance_up = F.conv2d(enhance_pool, self.kernel_up, padding=1)
        D_enhance_down = F.conv2d(enhance_pool, self.kernel_down, padding=1)

        D_left = torch.pow(D_origin_left - D_enhance_left, 2)
        D_right = torch.pow(D_origin_right - D_enhance_right, 2)
        D_up = torch.pow(D_origin_up - D_enhance_up, 2)
        D_down = torch.pow(D_origin_down - D_enhance_down, 2)

        Ls_o = torch.mean(D_left + D_right + D_up +D_down)

        return Ls_o

        
class LTV(nn.Module):
    def __init__(self,TVLoss_weight=1):
        super().__init__()
        self.TVLoss_weight = TVLoss_weight

    def forward(self,x):
        batch_size = x.size()[0]
        h_x = x.size()[2]
        w_x = x.size()[3]
        count_h =  (x.size()[2]-1) * x.size()[3]
        count_w = x.size()[2] * (x.size()[3] - 1)
        h_tv = torch.pow((x[:,:,1:,:]-x[:,:,:h_x-1,:]),2).sum()
        w_tv = torch.pow((x[:,:,:,1:]-x[:,:,:,:w_x-1]),2).sum()
        return self.TVLoss_weight*2*(h_tv/count_h+w_tv/count_w)/batch_size
        
        
class EdgeLoss(nn.Module):
    def forward(self, input, output):
        grad_input = torch.abs(input[:, :, 1:, :] - input[:, :, :-1, :]) + \
                    torch.abs(input[:, :, :, 1:] - input[:, :, :, :-1])
        grad_output = torch.abs(output[:, :, 1:, :] - output[:, :, :-1, :]) + \
                     torch.abs(output[:, :, :, 1:] - output[:, :, :, :-1])
        return F.l1_loss(grad_output, grad_input)


class LEdge(nn.Module):
    def __init__(self):
        super(LEdge, self).__init__()

    def forward(self, input, enhanced):
        # 计算输入和增强图像的梯度
        grad_input_x = torch.abs(input[:, :, :, :-1] - input[:, :, :, 1:])  # 水平梯度
        grad_input_y = torch.abs(input[:, :, :-1, :] - input[:, :, 1:, :])  # 垂直梯度
        
        grad_enhanced_x = torch.abs(enhanced[:, :, :, :-1] - enhanced[:, :, :, 1:])
        grad_enhanced_y = torch.abs(enhanced[:, :, :-1, :] - enhanced[:, :, 1:, :])
        
        # L1损失约束梯度一致性
        loss = F.l1_loss(grad_enhanced_x, grad_input_x) + F.l1_loss(grad_enhanced_y, grad_input_y)
        return loss


class MultiScaleEdgeLoss(nn.Module):
    def __init__(self, scales=3, weights=None):
        super(MultiScaleEdgeLoss, self).__init__()
        self.scales = scales
        self.weights = weights or [1.0, 0.5, 0.25]  # 多尺度权重（高层级权重更高）

    def gaussian_pyramid(self, img, scales):
        pyramid = []
        current = img
        for _ in range(scales):
            pyramid.append(current)
            current = F.avg_pool2d(current, kernel_size=2, stride=2)  # 下采样
        return pyramid

    def gradient_loss(self, input, enhanced):
        grad_input_x = torch.abs(input[:, :, :, :-1] - input[:, :, :, 1:])
        grad_input_y = torch.abs(input[:, :, :-1, :] - input[:, :, 1:, :])
        grad_enhanced_x = torch.abs(enhanced[:, :, :, :-1] - enhanced[:, :, :, 1:])
        grad_enhanced_y = torch.abs(enhanced[:, :, :-1, :] - enhanced[:, :, 1:, :])
        return F.l1_loss(grad_enhanced_x, grad_input_x) + F.l1_loss(grad_enhanced_y, grad_input_y)

    def forward(self, input, enhanced):
        # 生成高斯金字塔
        input_pyramid = self.gaussian_pyramid(input, self.scales)
        enhanced_pyramid = self.gaussian_pyramid(enhanced, self.scales)
        
        total_loss = 0.0
        for scale, (input_scale, enhanced_scale) in enumerate(zip(input_pyramid, enhanced_pyramid)):
            loss = self.gradient_loss(input_scale, enhanced_scale)
            total_loss += self.weights[scale] * loss
        return total_loss


class MultiScaleLoss(nn.Module):
    def __init__(self):
        super().__init__()
        # 定义支持多通道的Sobel核 [out_channels=1, in_channels=3, H, W]
        self.sobel_x = torch.tensor(
            [[[-1, 0, 1], [-2, 0, 2], [-1, 0, 1]] for _ in range(3)],  # 每个输入通道复用相同的Sobel核
            dtype=torch.float32
        ).view(3, 1, 3, 3)  # 输出通道=1，输入通道=3

        self.sobel_y = torch.tensor(
            [[[-1, -2, -1], [0, 0, 0], [1, 2, 1]] for _ in range(3)],  # 每个输入通道复用相同的Sobel核
            dtype=torch.float32
        ).view(3, 1, 3, 3)  # 输出通道=1，输入通道=3

    def forward(self, input, enhanced):
        loss = 0
        for scale in [1, 2]:
            if scale > 1:
                input_ = F.avg_pool2d(input, scale)
                enhanced_ = F.avg_pool2d(enhanced, scale)
            else:
                input_, enhanced_ = input, enhanced

            # 计算梯度（多通道输入）
            grad_input_x = F.conv2d(input_, self.sobel_x.to(input_.device), padding=1, groups=3)
            grad_input_y = F.conv2d(input_, self.sobel_y.to(input_.device), padding=1, groups=3)
            grad_enhanced_x = F.conv2d(enhanced_, self.sobel_x.to(input_.device), padding=1, groups=3)
            grad_enhanced_y = F.conv2d(enhanced_, self.sobel_y.to(input_.device), padding=1, groups=3)

            # 多通道梯度取均值，得到单通道梯度图
            grad_input_x = grad_input_x.mean(dim=1, keepdim=True)
            grad_input_y = grad_input_y.mean(dim=1, keepdim=True)
            grad_enhanced_x = grad_enhanced_x.mean(dim=1, keepdim=True)
            grad_enhanced_y = grad_enhanced_y.mean(dim=1, keepdim=True)

            loss += F.l1_loss(grad_enhanced_x, grad_input_x) + F.l1_loss(grad_enhanced_y, grad_input_y)
        return loss

