/* LSTM 推理框架 - 基于 3 层 LSTM + FC 层 */
#include <math.h>
#include <string.h>
#include "model_weights.h"
#include "getnet.h"


// 激活函数
double sigmoid(double x) {
    return 1.0 / (1.0 + exp(-x));
}

double tanh_act(double x) {
    return tanh(x);
}

// 向量加法
void vec_add(const float *a, const float *b, float *out, int len) {
    for (int i = 0; i < len; i++) out[i] = a[i] + b[i];
}

// LSTM 单步（用于多层）
void lstm_cell(const float *x_t, float *h_t, float *c_t,
               const float *w_ih, const float *w_hh,
               const float *b_ih, const float *b_hh,
               int input_dim, int hidden_dim) {
    float gates[4 * HIDDEN_DIM] = {0};

    // input * W_ih
    for (int i = 0; i < 4 * hidden_dim; i++) {
        for (int j = 0; j < input_dim; j++) {
            gates[i] += x_t[j] * w_ih[i * input_dim + j];
        }
        gates[i] += b_ih[i];
    }

    // hidden * W_hh
    for (int i = 0; i < 4 * hidden_dim; i++) {
        for (int j = 0; j < hidden_dim; j++) {
            gates[i] += h_t[j] * w_hh[i * hidden_dim + j];
        }
        gates[i] += b_hh[i];
    }

    // gate分割
    float *i_gate = gates;
    float *f_gate = gates + hidden_dim;
    float *g_gate = gates + 2 * hidden_dim;
    float *o_gate = gates + 3 * hidden_dim;

    for (int i = 0; i < hidden_dim; i++) {
        i_gate[i] = sigmoid(i_gate[i]);
        f_gate[i] = sigmoid(f_gate[i]);
        g_gate[i] = tanh_act(g_gate[i]);
        o_gate[i] = sigmoid(o_gate[i]);

        c_t[i] = f_gate[i] * c_t[i] + i_gate[i] * g_gate[i];
        h_t[i] = o_gate[i] * tanh_act(c_t[i]);
    }
}

// LSTM 推理
void run_lstm(const float input[TIMESTEPS][INPUT_DIM], float output[HIDDEN_DIM]) {
    float h[NUM_LAYERS][HIDDEN_DIM] = {0};
    float c[NUM_LAYERS][HIDDEN_DIM] = {0};

    for (int t = 0; t < TIMESTEPS; t++) {
        float *x = (float *)input[t];

        for (int l = 0; l < NUM_LAYERS; l++) {
            const float *w_ih = l == 0 ? lstm_weight_ih_l0 :
                                 (l == 1 ? lstm_weight_ih_l1 : lstm_weight_ih_l2);
            const float *w_hh = l == 0 ? lstm_weight_hh_l0 :
                                 (l == 1 ? lstm_weight_hh_l1 : lstm_weight_hh_l2);
            const float *b_ih = l == 0 ? lstm_bias_ih_l0 :
                                 (l == 1 ? lstm_bias_ih_l1 : lstm_bias_ih_l2);
            const float *b_hh = l == 0 ? lstm_bias_hh_l0 :
                                 (l == 1 ? lstm_bias_hh_l1 : lstm_bias_hh_l2);

            lstm_cell(x, h[l], c[l], w_ih, w_hh, b_ih, b_hh,
                      l == 0 ? INPUT_DIM : HIDDEN_DIM, HIDDEN_DIM);

            x = h[l];  // 下一层输入是上一层的输出
        }
    }

    memcpy(output, h[NUM_LAYERS - 1], sizeof(float) * HIDDEN_DIM);
}

// 全连接 + softmax
int run_fc_softmax(const float input[HIDDEN_DIM]) {
    float fc1[FC1_OUT] = {0};
    float fc2[NUM_CLASSES] = {0};

    // FC1
    for (int i = 0; i < FC1_OUT; i++) {
        for (int j = 0; j < HIDDEN_DIM; j++) {
            fc1[i] += fc1_weight[i * HIDDEN_DIM + j] * input[j];
        }
        fc1[i] += fc1_bias[i];
    }

    // FC2
    for (int i = 0; i < NUM_CLASSES; i++) {
        for (int j = 0; j < FC1_OUT; j++) {
            fc2[i] += fc2_weight[i * FC1_OUT + j] * fc1[j];
        }
        fc2[i] += fc2_bias[i];
    }

    // Softmax + argmax
    float max_val = fc2[0];
    int max_idx = 0;
    for (int i = 1; i < NUM_CLASSES; i++) {
        if (fc2[i] > max_val) {
            max_val = fc2[i];
            max_idx = i;
        }
    }
    return max_idx;
}

// 主入口：输入为[20][6][6]，拼接为[20][36]
int lstm_inference(float raw_input[20][6][6]) {
    float input[20][36];
    for (int t = 0; t < 20; t++) {
        for (int i = 0; i < 6; i++) {
            for (int j = 0; j < 6; j++) {
                input[t][i * 6 + j] = raw_input[t][i][j];
            }
        }
    }

    float lstm_output[HIDDEN_DIM];
    run_lstm(input, lstm_output);

    int predicted_label = run_fc_softmax(lstm_output);
    return predicted_label;
}
