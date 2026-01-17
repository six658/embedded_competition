#include "classifier.h"

#include "nnom.h"
#include "weights.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#ifdef NNOM_USING_STATIC_MEMORY
static uint8_t static_buf[1024 * 10];
#endif // NNOM_USING_STATIC_MEMORY

static char msg_buf[256] = {0};
static nnom_model_t *model = NULL;
char *class_names[CLASSIFIER_NUM_CLASS] = {"alpha", "beta", "gamma", "epsilon",
                                           "delta"};

static int8_t classifier_fetch_output(float *confs, int num_class);

int8_t classifier_init(void) {
  nnom_set_static_buf(static_buf, sizeof(static_buf));
  model = nnom_model_create();
  if (model == NULL) {
    printf("failed to init classifier!\n");
    return -1;
  }
  printf("success to init classifier.\n");
  return 0;
}

int8_t classifier_infer(float *confs, int8_t num_class) {
  if (model == NULL) {
    printf("you need to init classifier!\n");
    return -2;
  }
  printf(">> classifier inference running...\n");
  model_run(model);
  int top_class = classifier_fetch_output(confs, num_class);
  for (int i = 0; i < num_class; i++) {
    snprintf(msg_buf, sizeof(msg_buf), "[%c] %8s | %8.2f\n",
             top_class == i ? '*' : ' ', class_names[i], confs[i]);
    printf(msg_buf);
    memset(msg_buf, 0, sizeof(msg_buf));
  }
  printf(">> classifier inference result above.\n");
  return top_class;
}

static int8_t classifier_fetch_output(float *confs, int num_class) {
  if (model == NULL) {
    printf("you need to init classifier!\n");
    return -2;
  }
  int8_t max_class = -1;
  float max_conf = 0.0;
  for (int i = 0; i < num_class; i++) {
    confs[i] = nnom_output_data[i] / 127.0 * 100;
    if (confs[i] > max_conf) {
      max_conf = confs[i];
      max_class = i;
    }
  }
  printf("success to fetch output.\n");
  return max_class;
}

int8_t classifier_feed_input(float *feed_data, int num_channel,
                             int length_seq) {
  if (model == NULL) {
    printf("you need to init classifier!\n");
    return -2;
  }
  float quantization_scale = pow(2, tensor_input_2_dec[0]);
  for (int i = 0; i < length_seq; ++i) {
    for (int j = 0; j < num_channel; ++j) {
      nnom_input_data[num_channel * i + j] =
          (int8_t)(feed_data[num_channel * i + j] * quantization_scale);
    }
  }
  printf("success to feed input.\n");
  return 0;
}
