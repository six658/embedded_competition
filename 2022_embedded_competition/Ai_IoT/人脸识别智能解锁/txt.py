with open("J:\\pycharm_work\\txt\\test_train.txt","w") as f:
    for i in range(1,1202):
        f.write("/home/hs13972143171/data/face/test_dataset/JPEGImages/"+"swz_id_"+str('{:06d}'.format(i))+".png"+"\n")
