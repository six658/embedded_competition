#include "recorder_includes.h"

extern fs_result_t result;
extern FIL wav_file;
extern wav_header_t wav_header;
extern uint32_t written, read;

errcode_t recorder_ready(void);
errcode_t recorder_end(void);