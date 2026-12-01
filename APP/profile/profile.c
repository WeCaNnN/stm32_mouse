#include "user_config.h"
#include "sensor.h"
#include "profile.h"
#include "key_scan.h"

#define LOG_TAG     "profile"
#include <elog.h>

/**
 * @brief 加载鼠标的一些默认参数
 */
void mouse_param_init(void)
{
    sensor_dpi_config(DEFAULT_DPI);
}

static const uint16_t dpi_table[4] = {400,800,1200,1600};
static uint8_t  dpi_change_cnt = 2; //默认1200

/**
 * @brief 处理mouse dpi切换
 */
void profile_dpi_task(void)
{
    uint8_t dpi_key_event = key_event_pop();

    if(dpi_key_event & KEY_1)
    {
        dpi_change_cnt = (dpi_change_cnt + 1) % 4;   
        sensor_dpi_config(dpi_table[dpi_change_cnt]);
        #if DPI_EVENT_DEBUG
        log_i("current dpi %d",dpi_table[dpi_change_cnt]);
        #endif
    }
}
