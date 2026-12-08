#ifndef __WHEEL__
#define __WHEEL__

#include <stdint.h>

void wheel_init(void);
void wheel_task(void);
int8_t wheel_data_get(void);
void wheel_data_acc(int8_t wheel_cnt);
#endif

