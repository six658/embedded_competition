import pymysql
import pandas as pd
import joblib

model = joblib.load("ocsvm_model.pkl")
last_id = 0

def predict_new_data():
    global last_id
    conn = pymysql.connect(host='localhost', user='ltbo99', password='hn123456Aa', database='mytest')
    query = f"SELECT * FROM watertest WHERE id > {last_id} ORDER BY id ASC"
    df = pd.read_sql(query, conn)
    conn.close()

    if df.empty:
        return None

    last_id = df['id'].max()
    preds = model.predict(df[['PH', 'turbidity']])
    df['status'] = ['异常' if p == -1 else '正常' for p in preds]
    return df.tail(1).to_dict(orient='records')[0]
