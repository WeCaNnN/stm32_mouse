#include "wheel.h"
#include "user_config.h"
#include "stm32f1xx_hal.h"
#include "tim.h"

#define LOG_TAG     "wheel"
#include <elog.h>

#define WHEEL_COUNTS_PER_DETENT 2

#define WHEEL_CNT_MAX (127)
#define WHEEL_CNT_MIN (-127)

static int16_t cnt_last = 0; 
static int16_t cnt_now = 0; 
static int16_t wheel_acc = 0; 

/* 初始化硬件编码器 */
void wheel_init(void)
{
    HAL_TIM_Encoder_Start(&htim2, TIM_CHANNEL_ALL);
}

/* 滚轮扫描 */
void wheel_task(void)
{
    cnt_now = (int16_t)__HAL_TIM_GET_COUNTER(&htim2);
    wheel_acc += (int16_t)(cnt_now - cnt_last);
    cnt_last = cnt_now;

    #if WHEEL_DATA_DEBUG
    static int16_t last_wheel_acc = 0;
    if(last_wheel_acc != wheel_acc)
    {
        last_wheel_acc = wheel_acc;
        log_i("wheel_cnt = %d",  (int)wheel_acc);
    }
    #endif
}

/* 获取 wheel cnt  */
int8_t wheel_data_get(void)
{
    int8_t wheel_tmp = 0;

    wheel_tmp = wheel_acc/WHEEL_COUNTS_PER_DETENT;      //取整数
    wheel_acc -= wheel_tmp * WHEEL_COUNTS_PER_DETENT;   //余数继续保留，减掉了拿去的整数部分

    /* 做限位，避免溢出 */
    if(wheel_tmp > WHEEL_CNT_MAX)
        wheel_tmp = WHEEL_CNT_MAX;
    if(wheel_tmp < WHEEL_CNT_MIN)
        wheel_tmp = WHEEL_CNT_MIN;

    #if WHEEL_DATA_DEBUG
        log_i("wheel_tmp = %d",  (int8_t)wheel_tmp);
    #endif
    return wheel_tmp;
}

/* 处理本次来不及上报的数据 */
void wheel_data_acc(int8_t wheel_cnt)
{
    wheel_acc += wheel_cnt*WHEEL_COUNTS_PER_DETENT;
}
