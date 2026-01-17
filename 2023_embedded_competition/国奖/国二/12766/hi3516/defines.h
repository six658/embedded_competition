#ifndef __DEFINES_H
#define __DEFINES_H

#include <stdio.h>

#define SUCCESS 0
#define FAILED (-1)

#define LOG(fmt...) \
    do { \
        printf(fmt); \
    } while (0)

#endif // __DEFINES_H
