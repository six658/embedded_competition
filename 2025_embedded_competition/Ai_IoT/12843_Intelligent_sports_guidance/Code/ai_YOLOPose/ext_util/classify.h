#ifndef CLASSIFY_H
#define CLASSIFY_H
#include "ai_infer_process.h"

struct action_check {
  bool mark = false;
  int count = 0;
  int latency = 0;
};

int classify_and_count(int objKpts[][3], Pose3DInfo* objs_3d, int id);

#endif