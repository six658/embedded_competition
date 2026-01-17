#ifndef MODEL_WEIGHTS_H
#define MODEL_WEIGHTS_H

#define LSTM_WEIGHT_IH_L0_SHAPE {256,36}
extern const float lstm_weight_ih_l0[];

#define LSTM_WEIGHT_HH_L0_SHAPE {256,64}
extern const float lstm_weight_hh_l0[];

#define LSTM_BIAS_IH_L0_SHAPE {256}
extern const float lstm_bias_ih_l0[];

#define LSTM_BIAS_HH_L0_SHAPE {256}
extern const float lstm_bias_hh_l0[];

#define LSTM_WEIGHT_IH_L1_SHAPE {256,64}
extern const float lstm_weight_ih_l1[];

#define LSTM_WEIGHT_HH_L1_SHAPE {256,64}
extern const float lstm_weight_hh_l1[];

#define LSTM_BIAS_IH_L1_SHAPE {256}
extern const float lstm_bias_ih_l1[];

#define LSTM_BIAS_HH_L1_SHAPE {256}
extern const float lstm_bias_hh_l1[];

#define LSTM_WEIGHT_IH_L2_SHAPE {256,64}
extern const float lstm_weight_ih_l2[];

#define LSTM_WEIGHT_HH_L2_SHAPE {256,64}
extern const float lstm_weight_hh_l2[];

#define LSTM_BIAS_IH_L2_SHAPE {256}
extern const float lstm_bias_ih_l2[];

#define LSTM_BIAS_HH_L2_SHAPE {256}
extern const float lstm_bias_hh_l2[];

#define FC1_WEIGHT_SHAPE {32,64}
extern const float fc1_weight[];

#define FC1_BIAS_SHAPE {32}
extern const float fc1_bias[];

#define FC2_WEIGHT_SHAPE {6,32}
extern const float fc2_weight[];

#define FC2_BIAS_SHAPE {6}
extern const float fc2_bias[];

#endif