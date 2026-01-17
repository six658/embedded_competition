#include "gnss.h"
#include "cmsis_os2.h"
extern int reportPeriod;
extern int reportFlag;
extern int interrupt;
extern struct RMC_DATA rmcData;
extern int readyread;
extern osMutexId_t locationUploadMutex;
extern char locationStr[32];
extern osMutexId_t peopleReadMutex;
extern int g_adults;
extern int g_children;
extern osMutexId_t co2ReadMutex;