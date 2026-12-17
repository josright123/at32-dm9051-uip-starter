/*
 * clock-arch.h — uIP 計時介面（1 tick = 1 ms）
 */
#ifndef __CLOCK_ARCH_H__
#define __CLOCK_ARCH_H__

typedef unsigned int clock_time_t;
#define CLOCK_CONF_SECOND 1000

/* 在 SysTick 中斷（每 1 ms）呼叫一次 */
void clock_tick_1ms(void);

#endif /* __CLOCK_ARCH_H__ */
