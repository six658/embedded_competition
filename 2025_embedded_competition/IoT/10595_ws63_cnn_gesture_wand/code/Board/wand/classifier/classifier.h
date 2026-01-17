#ifndef __CLASSIFIER_H__
#define __CLASSIFIER_H__

#include <stdint.h>

#define CLASSIFIER_NUM_CLASS 5
#define CLASSIFIER_THRECONF 0.9

int8_t classifier_init(void);
int8_t classifier_infer(float *conf, int8_t num_class);

int8_t classifier_feed_input(float *feed_data, int num_channel, int length_seq);
extern char *class_names[CLASSIFIER_NUM_CLASS];
#endif // __CLASSIFIER_H__