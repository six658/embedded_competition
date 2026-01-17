#ifndef BUJIN_GPIO_H
#define BUJIN_GPIO_H

void bujin_GPIO_Init(void);
int bujin_SetDir(char bujin_dir);
void bujin_step(uint32_t bujin_count);

#endif