#ifndef __KEY_SCAN__
#define __KEY_SCAN__

#include <stdint.h>

/* 按键编号掩码：bit0~bit3 对应 KEY_1~KEY_4（扫描表下标一致）
 * 注意与 CubeMX 引脚宏 KEY_x_Pin / KEY_x_GPIO_Port 是两回事 */
#define KEY_1 0x01U
#define KEY_2 0x02U
#define KEY_3 0x04U
#define KEY_4 0x08U


void key_scan_task(void);
uint8_t key_state_get(void);
uint8_t key_event_pop(void);

#endif
