import argparse
import torch
import torch.nn as nn
import torch.optim as opt
import os
import time

import enhance_model
import loss
import dataloader


def weights_init(m):
    classname = m.__class__.__name__
    if classname.find('Conv') != -1:
        m.weight.data.normal_(0.0, 0.02)
    elif classname.find('BatchNorm') != -1:
        m.weight.data.normal_(1.0, 0.02)
        m.bias.data.fill_(0)


def train(config):
    os.environ['CUDA_VISIBLE_DEVICES'] = '0'
    # model
    enhancer = enhance_model.EnhanceNet(num_fusion=5, return_curve=True, train_mode=True).cuda()
    enhancer.apply(weights_init)

    # 训练数据集
    train_loader = dataloader.load_dataset(config.lowlight_images_path,batch_size=config.batch_size,train=True)
    optimizer = opt.Adam(enhancer.parameters(), lr=config.lr, weight_decay=config.weight_decay)

    L_G = loss.LGrayWorld()
    L_spa = loss.LSpatialConsistency()
    L_exp = loss.LExposure(16, 0.7)
    L_tv = loss.LTV()
    L_edge = loss.MultiScaleEdgeLoss(scales=3, weights=[1.0, 0.5, 0.25])  # 新增边缘损失
    #L_multiscale = loss.MultiScaleLoss() #新增多尺度感知损失
    
    enhancer.train()
    for epoch in range(config.num_epochs):
        for iteration, img_low in enumerate(train_loader):
            img_low = img_low.cuda()
            A, enhanced_image = enhancer(img_low)

            # loss
            ltv = 800*L_tv(A)
            lspa = 1.5*L_spa(enhanced_image, img_low).mean()
            lg = 5*L_G(enhanced_image).mean()#!!!!
            lexp = 8*L_exp(enhanced_image).mean()
            ledge = 3 * L_edge(img_low, enhanced_image).mean()  # 新增边缘损失项
            #l_multiscale = 0.5 * L_multiscale(img_low, enhanced_image)  # 多尺度损失权重=2

            # total loss
            myloss = ltv + lexp + lg + ledge + lspa

            optimizer.zero_grad()
            myloss.backward()
            nn.utils.clip_grad_norm_(enhancer.parameters(), config.grad_clip_norm)
            optimizer.step()

            if ((iteration + 1) % config.display_iter) == 0:
                print('train_epochs :', epoch, myloss)
                print('-----------------------------------------')
                print("Loss at iteration", iteration + 1, ":", myloss.item())
            if ((iteration + 1) % config.snapshot_iter) == 0:
                torch.save(enhancer.state_dict(), config.snapshots_folder + "Epoch" + str(epoch) + ".pt")
                
    torch.save(enhancer.state_dict(), config.snapshots_folder + "enhance.pt")


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    # INPUT Parameters
    parser.add_argument('--lowlight_images_path', type=str, default='data/train_data/', help='path')
    parser.add_argument('--num_epochs', type=int, default=100)
    parser.add_argument('--lr', type=float, default=0.0001)
    parser.add_argument('--weight_decay', type=float, default=0.0001)
    parser.add_argument('--grad_clip_norm', type=float, default=0.1)
    parser.add_argument('--batch_size', type=int, default=8)
    parser.add_argument('--display_iter', type=int, default=10)
    parser.add_argument('--snapshot_iter', type=int, default=10)
    parser.add_argument('--snapshots_folder', type=str, default="snapshots_iterR8_0.8_800_1.5_3_5_8_epoch100/")
    parser.add_argument('--cuda', default=True, type=bool, help='Use CUDA to train model')

    config = parser.parse_args()

    if not os.path.exists(config.snapshots_folder):
        os.mkdir(config.snapshots_folder)

    train(config)
