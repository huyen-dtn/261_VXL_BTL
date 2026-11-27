#include "software_timer.h"

uint8_t  timer_flag[MAX_TIMERS]    = {0U};
uint32_t timer_counter[MAX_TIMERS] = {0U};

void setTimer(uint8_t index, uint32_t duration) {
    if (index >= MAX_TIMERS) {
        return;
    }
    /* Hỗ trợ truyền theo mili-giây (ví dụ 3000 ms -> 300 tick) hoặc truyền trực tiếp số tick */
    if (duration >= TIMER_TICK_MS) {
        timer_counter[index] = duration / TIMER_TICK_MS;
    } else {
        timer_counter[index] = duration;
    }
    timer_flag[index] = (timer_counter[index] == 0U) ? 1U : 0U;
}

void clearTimer(uint8_t index) {
    if (index >= MAX_TIMERS) {
        return;
    }
    timer_counter[index] = 0U;
    timer_flag[index]    = 0U;
}

void clearAllTimers(void) {
    for (uint8_t i = 0U; i < MAX_TIMERS; i++) {
        timer_counter[i] = 0U;
        timer_flag[i]    = 0U;
    }
}

void timer_run(void) {
    for (uint8_t i = 0U; i < MAX_TIMERS; i++) {
        if (timer_counter[i] > 0U) {
            timer_counter[i]--;
            if (timer_counter[i] == 0U) {
                timer_flag[i] = 1U;
            }
        }
    }
}
