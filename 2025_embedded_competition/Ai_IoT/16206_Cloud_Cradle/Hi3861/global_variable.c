#include "gnss.h"
#include "global_variable.h"
int reportPeriod = 800;
int reportFlag = 1;
int interrupt = 0;
struct RMC_DATA rmcData;
int readyread = 0;
#include "cmsis_os2.h"
osMutexId_t locationUploadMutex = NULL;
char locationStr[32];
osMutexId_t peopleReadMutex = NULL;
osMutexId_t co2ReadMutex = NULL;
int g_adults = 0;
int g_children = 0;