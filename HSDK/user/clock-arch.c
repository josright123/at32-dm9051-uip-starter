/*
 * clock-arch.c — uIP 計時實作
 * SysTick 每 1 ms 中斷呼叫 clock_tick_1ms() 一次即可。
 */
#include "clock.h"

static volatile clock_time_t tick_ms;

void clock_init(void)
{
    tick_ms = 0;
}

clock_time_t clock_time(void)
{
    return tick_ms;
}

void clock_tick_1ms(void)
{
    tick_ms++;
}
