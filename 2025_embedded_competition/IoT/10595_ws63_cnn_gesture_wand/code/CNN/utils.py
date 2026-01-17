import pandas as pd
import loguru
import re
import os


def split_train_valid(dataset_x: np.ndarray, dataset_y: np.ndarray, valid_ratio=0.25, test_ratio=0.05):
    x_train, x_test, y_train, y_test = train_test_split(
        dataset_x, dataset_y, test_size=test_ratio, train_size=1 - test_ratio, random_state=31
    )

    x_train, x_valid, y_train, y_valid = train_test_split(
        x_train, y_train, test_size=valid_ratio, train_size=1 - valid_ratio, random_state=32
    )

    size_train = len(x_train)
    size_valid = len(x_valid)
    size_test = len(x_test)
    result = {
        'x_train': x_train,
        'y_train': y_train,
        'x_valid': x_valid,
        'y_valid': y_valid,
        'x_test': x_test,
        'y_test': y_test,
    }
    loguru.logger.info(
        f'划分数据集 {size_train}/{size_valid}/{size_test}')
    # loguru.logger.info(f'{result}')

    return result


def read_dataset_directory(dataset_dir: str, target_columns: list):
    """读取数据集目录

    Args:
        dataset_dir (str): 数据集所在的目录
        target_columns (list): 读取指定列的数据

    Returns:
        tuple: 
    """
    dataset_x = []
    dataset_y = []
    loguru.logger.info(f'加载数据集 {dataset_dir}')
    for file in os.listdir(dataset_dir):
        if file.endswith('.txt'):
            match = re.match(
                r'^(\w+)_imu_data_\d+\.txt$', file)
            if not match:
                label = 'None'
                loguru.logger.error(
                    f'failed to get label from \"{file}\", fallback to \"None\"')
            else:
                label = match.group(1)
            try:
                df = pd.read_csv(f'{dataset_dir}/{file}',
                                 skipinitialspace=True)
            except Exception as e:
                loguru.logger.warning(f'跳过项 {e}')
                continue
            df = df[target_columns]
            dataset_y.append(label)
            dataset_x.append(df.to_numpy())
            loguru.logger.info(f'加载项 {file}')
    return dataset_x, dataset_y
