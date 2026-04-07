#include "app_loop.h"
#include "hil_server.h"

#include <zephyr/kernel.h>
#include <zephyr/drivers/counter.h>
#include <zephyr/sys/atomic.h>

#include "threads_config.h"

#define LOOP_TX_TIMER_PERIOD_US 100U
#define LOOP_TX_EVENTS_PER_MESSAGE (2*USEC_PER_MSEC / LOOP_TX_TIMER_PERIOD_US)
#define LOOP_TX_TIMER_ALARM_CHANNEL 0

static const struct device *const loop_tx_timer = DEVICE_DT_GET(DT_INST(0, st_stm32_counter));
static struct counter_alarm_cfg loop_tx_alarm_cfg;
static atomic_t loop_tx_tick_count;

static void (*_loop_callback)(void) = NULL;

static void _loop_tx_timer_handler(const struct device *dev, uint8_t chan_id, uint32_t ticks, void *user_data)
{
    atomic_inc(&loop_tx_tick_count);
    
    if (loop_tx_tick_count == LOOP_TX_EVENTS_PER_MESSAGE)
    {
        if (_loop_callback != NULL)
        {
            _loop_callback();
        }
        atomic_set(&loop_tx_tick_count, 0);
    }
    counter_set_channel_alarm(dev, LOOP_TX_TIMER_ALARM_CHANNEL, &loop_tx_alarm_cfg);
}

static int _setup_loop_tx_timer(void)
{
    int ret;

    if (!device_is_ready(loop_tx_timer))
    {
        return -ENODEV;
    }

    atomic_set(&loop_tx_tick_count, 0);

    loop_tx_alarm_cfg.flags = 0;
    loop_tx_alarm_cfg.ticks = counter_us_to_ticks(loop_tx_timer, LOOP_TX_TIMER_PERIOD_US);
    loop_tx_alarm_cfg.callback = _loop_tx_timer_handler;
    loop_tx_alarm_cfg.user_data = NULL;

    ret = counter_start(loop_tx_timer);
    if (ret != 0)
    {
        return ret;
    }

    return counter_set_channel_alarm(loop_tx_timer, LOOP_TX_TIMER_ALARM_CHANNEL, &loop_tx_alarm_cfg);
}

void appLoopInit()
{
    if (_setup_loop_tx_timer() != 0)
    {
        printk("Failed to initialize HIL TX timer\n");
        return;
    }
}

void appLoopRegisterCallback(void (*callback)(void))
{
    _loop_callback = callback;
}