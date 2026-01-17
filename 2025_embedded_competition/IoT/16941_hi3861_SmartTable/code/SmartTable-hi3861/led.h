#ifndef __LED_H
#define __LED_H

#define RED     1
#define GREEN   2
#define YELLOW  3

#define LEDINIT     1
#define LEDDEINIT   0

int LedInit(void);
void LedLight(int colour);
void LedExit(int colour);
int LedDeinit(void);

#endif