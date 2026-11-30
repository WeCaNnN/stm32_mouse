#include "key_scan.h"
#include "user_config.h"
#include "main.h"
#include <stdbool.h>

#define LOG_TAG     "key_scan"
#include <elog.h>

#define KEY_NUM     4
#define KEY_DEFAULT 0xff
#define KEY_PRESS       0
#define KEY_RELEASE     1

#define KEY_CONFIRM_PRESS       0x00
#define KEY_CONFIRM_RELEASE     0xFF

static uint8_t key_history[KEY_NUM] = {KEY_DEFAULT, KEY_DEFAULT, KEY_DEFAULT, KEY_DEFAULT};
static bool key_stable[KEY_NUM] =   {false,false,false,false,};
static bool key_now_pressed[KEY_NUM] = {false, false, false, false};   

static GPIO_TypeDef *const key_port[KEY_NUM] = {
    KEY_1_GPIO_Port,
    KEY_2_GPIO_Port,
    KEY_3_GPIO_Port,
    KEY_4_GPIO_Port,
};
static const uint16_t key_pin[KEY_NUM] = {
    KEY_1_Pin,
    KEY_2_Pin,
    KEY_3_Pin,
    KEY_4_Pin,
};

static uint8_t key_event_mask = 0; //BIT0-BIT3 对应 KEY_1 - KEY_4
static uint8_t key_mask = 0;

/**
 * @brief 按键扫描任务 5ms
 * @return 无
 */
void key_scan_task(void)
{
    for(uint8_t i=0;i < KEY_NUM;i ++)
    {
        uint8_t level_state = (HAL_GPIO_ReadPin(key_port[i], key_pin[i]) == GPIO_PIN_SET) ? KEY_RELEASE : KEY_PRESS;

        key_history[i] = (uint8_t)( (key_history[i]  << 1)| level_state);

        if(key_history[i] == KEY_CONFIRM_PRESS)        //连续8个0 - 确认按下
        {
            key_now_pressed[i] = true;
        }
        else if(key_history[i] == KEY_CONFIRM_RELEASE) //连续8个1 - 确认松开
        {
            key_now_pressed[i] = false;
        }
        else
        {
            key_now_pressed[i] = key_stable[i]; //还在扫描期间维持上一次的状态
        }

        /* 边沿检测 */
        if ((key_now_pressed[i] != false) && (key_stable[i] == false)) //上次松开后又有新的按下
        {
            key_event_mask |= (uint8_t)(1U << i);
        }

        key_stable[i] = key_now_pressed[i]; ////更新按键状态
    }

    key_mask = (uint8_t)((key_now_pressed[0] ? KEY_1 : 0U) |
    (key_now_pressed[1] ? KEY_2 : 0U) |
    (key_now_pressed[2] ? KEY_3 : 0U) |
    (key_now_pressed[3] ? KEY_4 : 0U));
}

/**
 * @brief 获取按键稳态掩码（非破坏性：长按期间每次读都是 1）
 *
 * @return 位或组合 KEY_1~KEY_4，按住=1；
 */
uint8_t key_state_get(void)
{
    return key_mask;
}

/**
 * @brief 取走累积的按下沿事件（破坏性：读后清零，防重复消费）
 *
 * @return 自上次调用以来新发生的按下沿，位或组合 KEY_1~KEY_4；
 */
uint8_t key_event_pop(void)
{
    uint8_t events = key_event_mask;
    key_event_mask = 0U;
    return events;
}
