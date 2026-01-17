import os
import sys
import torch
import numpy as np
import random
from torch.utils.data import Dataset, DataLoader
from torchvision import transforms, datasets
from PIL import Image


random.seed(1143)

class CustomDataset(Dataset):
    def __init__(self, root_dir, transform=None):
        self.dir = root_dir
        self.transform = transform
        self.images = []

        #loading all images
        for dirpath, _, filenames in os.walk(root_dir):
            for filename in filenames:
                if filename.endswith(('.png', '.bmp', '.jpeg', 'jpg')):
                    self.images.append(os.path.join(dirpath, filename))

    def __len__(self):
        return  len(self.images)

    def __getitem__(self, idx):
        img_path = self.images[idx]
        
        if not os.path.exists(img_path):
            raise FileNotFoundError(f"File not found: {img_path}")

        image = Image.open(img_path).convert('RGB')
        if self.transform:
            image = self.transform(image)
        
        return image


def load_dataset(root_dir, batch_size, train=True):
    transform = transforms.Compose([transforms.Resize((256,256)),
                                    transforms.ToTensor(),])

    if train:
        dataset = CustomDataset(root_dir=root_dir, transform=transform)
    else:
        print("train is False，look look it")

    data_loader = DataLoader(dataset, batch_size=batch_size, shuffle=True)

    return data_loader

