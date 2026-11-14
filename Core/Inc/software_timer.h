#ifndef INC_SOFTWARE_TIMER_H_
#define INC_SOFTWARE_TIMER_H_

#include <stdint.h>

#define MAX_TIMERS              5U
#define TIMER_TICK_MS           10U

/* Quy ước chỉ số các bộ đếm thời gian phần mềm */
#define TIMER_TRAFFIC           0U  /* Đếm thời gian chuyển pha đèn tự động */
#define TIMER_SECOND            1U  /* Đếm nhịp 1 giây (1000 ms) để giảm số đếm ngược */
#define TIMER_BLINK             2U  /* Đếm nhịp chớp đèn/con trỏ ở chế độ chỉnh (250 ms) */
#define TIMER_MODE_TIMEOUT      3U  /* Timeout cảnh báo lỗi hoặc tự thoát */

extern uint8_t  timer_flag[MAX_TIMERS];
extern uint32_t timer_counter[MAX_TIMERS];

/* Đặt thời gian cho bộ đếm index (đơn vị: ms, tự động quy đổi sang tick 10 ms;
 * nếu truyền giá trị nhỏ < TIMER_TICK_MS thì hiểu trực tiếp là số tick) */
void setTimer(uint8_t index, uint32_t duration);
void clearTimer(uint8_t index);
void clearAllTimers(void);

/* Task cập nhật bộ đếm phần mềm (chạy chu kỳ 1 tick = 10 ms trên Scheduler) */
void timer_run(void);

#endif /* INC_SOFTWARE_TIMER_H_ */
```

## 5. File `Core/Src/software_timer.c` (Tạo thêm trong `Core/Src` để khớp với `software_timer.h`)

```c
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
