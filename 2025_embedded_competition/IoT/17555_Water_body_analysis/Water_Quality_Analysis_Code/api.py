from flask import Flask, jsonify
from predictor import predict_new_data

app = Flask(__name__)

@app.route('/predict', methods=['GET'])
def predict():
    result = predict_new_data()
    if result:
        return jsonify(result)
    else:
        return jsonify({'message': '暂无新数据'})