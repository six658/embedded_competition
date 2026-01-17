import torch
import pytorch_to_caffe

import enhance_model


num_fusion = 5
if __name__ == '__main__':
    name = 'EnhanceNet'
    enhancer = enhance_model.EnhanceNet(num_fusion, number_f=32, bias=True, niter=8, return_curve=False, train_mode=False)
    checkpoint = torch.load('./enhance.pt', map_location='cpu')
    # 由于网络的设计，网络在训练和测试阶段（参数train_mode）有一些网络层的不同，所以加载时使用strict=False
    enhancer.load_state_dict(checkpoint, strict=False)
    enhancer.eval()
    input = [torch.ones([1,3,480,800]) for _ in range(num_fusion)]
    pytorch_to_caffe.trans_net(enhancer, input, name)
    pytorch_to_caffe.save_prototxt('{}.prototxt'.format(name))
    pytorch_to_caffe.save_caffemodel('{}.caffemodel'.format(name))
