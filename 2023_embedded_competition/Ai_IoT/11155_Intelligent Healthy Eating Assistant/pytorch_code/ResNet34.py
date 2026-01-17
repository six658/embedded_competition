import torch
import torch.nn as nn
import torchvision.models as models


class ResNet34(nn.Module):
    def __init__(self, num_classes):
        super(ResNet34, self).__init__()
        self.resnet = models.resnet34(pretrained=True)
        self.resnet.classifier = nn.Linear(512, num_classes)

    def forward(self, x):
        x = self.resnet(x)

        return x