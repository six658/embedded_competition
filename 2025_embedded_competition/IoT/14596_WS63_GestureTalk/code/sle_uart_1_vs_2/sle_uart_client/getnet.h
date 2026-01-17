/* LSTM Inference Header */
#ifndef LSTM_INFERENCE_H
#define LSTM_INFERENCE_H

#define TIMESTEPS 20
#define INPUT_DIM 36
#define HIDDEN_DIM 64
#define NUM_LAYERS 3
#define FC1_OUT 32
#define NUM_CLASSES 6

#ifdef __cplusplus
extern "C" {
#endif

// 输入为 20 个时间步，每步包含 6 个 MPU，每个 MPU 6 维加速度
// 返回值为分类结果（0~5）
int lstm_inference(float raw_input[20][6][6]);

#ifdef __cplusplus
}
#endif

#endif // LSTM_INFERENCE_H
