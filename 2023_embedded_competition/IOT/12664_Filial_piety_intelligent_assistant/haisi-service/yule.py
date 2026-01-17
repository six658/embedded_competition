import os



def delete_files_by_name(directory, file_name):
    """
根据文件名到指定的目录中寻找，找到后删除文件
    :param directory: 文件目录路径
    :param file_name: 要删除的文件的名称（不带后缀）
    """
    # 使用os.listdir()函数获取目录下所有文件和文件夹的名称
    items = os.listdir(directory)
    for item in items:
        # 使用os.path.join()函数构造文件的绝对路径
        file_path = os.path.join(directory, item)
        # 使用os.path.isfile()函数判断是否是文件
        if os.path.isfile(file_path):
            # 使用os.path.splitext()函数获取文件名的基本部分（不带后缀）
            base_name = os.path.splitext(item)[0]
            # 检查文件名是否匹配指定的文件名
            if base_name == file_name:
                # 删除文件
                os.remove(file_path)
            else:
                print("没有找到这个音乐文件")
# # 指定目录路径
# directory_path = './test'
# # 指定要删除的文件名（不带后缀）
# file_name = '富士山'
# # 调用函数删除指定文件名的文件
# delete_files_by_name(directory_path, file_name)


def get_filenames(directory):
    """
获取指定目录下的所有文件名（不带后缀）
    :param directory:文件目录的路径
    :return:返回一个列表，里面每个元素为文件名
    """
    file_names = []
    # 使用os.listdir()函数获取目录下所有文件和文件夹的名称
    items = os.listdir(directory)
    for item in items:
        # 使用os.path.join()函数构造文件的绝对路径
        file_path = os.path.join(directory, item)
        # 使用os.path.isfile()函数判断是否是文件
        if os.path.isfile(file_path):
            # 使用os.path.splitext()函数获取文件名的基本部分（不带后缀）
            file_name = os.path.splitext(item)[0]
            file_names.append(file_name)
    return file_names

import os

def open_files_in_directory(directory):
    # 使用os.listdir()函数获取目录下所有文件和文件夹的名称
    items = os.listdir(directory)
    for item in items:
        # 使用os.path.join()函数构造文件的绝对路径
        file_path = os.path.join(directory, item)
        # 使用os.path.isfile()函数判断是否是文件
        if os.path.isfile(file_path):
            # 打开文件
            with open(file_path, 'r') as file:
                # # 读取文件内容
                # content = file.read()
                # # 在这里可以对文件内容进行进一步处理
                # # 例如，打印文件内容
                # print(content)
                print("test")


