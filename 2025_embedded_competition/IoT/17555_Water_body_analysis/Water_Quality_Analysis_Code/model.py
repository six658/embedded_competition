import pandas as pd
import pymysql
from sklearn.svm import OneClassSVM
import joblib

def train_model():
    conn = pymysql.connect(host='localhost', user='ltbo99', password='hn123456Aa', database='mytest')
    df = pd.read_sql("SELECT PH, turbidity FROM watertest ORDER BY colltime ASC LIMIT 500", conn)
    conn.close()

    model = OneClassSVM(kernel='rbf', gamma='auto', nu=0.05)
    model.fit(df[['PH', 'turbidity']])
    joblib.dump(model, 'ocsvm_model.pkl')
    print("✅ 模型训练完毕并已保存 ocsvm_model.pkl")

if __name__ == "__main__":
    train_model()
