#pragma once
#include <signal.h>

#define HZ 10

extern volatile unsigned long g_ticks;

void timer_init(void);
void timer_arm_quantum(void);
void timer_disarm_quantum(void);
void timer_disable(void);
void timer_enable(void);

void timer_mask(sigset_t *set);
void timer_unmask(sigset_t *set);

