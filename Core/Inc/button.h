#ifndef INC_BUTTON_H_
#define INC_BUTTON_H_

#include <stdint.h>

#define NUM_BUTTONS             4U

/* Chỉ số các nút nhấn trong hệ thống */
#define BTN_MODE                0U  /* D7  (PA8) - Chuyển chế độ: AUTO -> MAN -> TUNE_R -> TUNE_Y -> TUNE_G -> AUTO */
#define BTN_INC_MAN_SWITCH      1U  /* D8  (PA9) - MANUAL: Chuyển pha đèn; TUNING: Tăng thời gian (+1s) */
#define BTN_DEC_MAN_SUB         2U  /* D9  (PC7) - MANUAL: Chuyển đèn phụ/An toàn; TUNING: Giảm thời gian (-1s) */
#define BTN_CONFIRM             3U  /* D10 (PB6) - TUNING: Xác nhận lưu cấu hình; MANUAL: Về ngay AUTO */

/* Cấu hình mức logic khi nhấn nút (xác định ở Bước 3.3):
 * Mặc định dùng Pull-up nội của STM32 nên nhấn = GPIO_PIN_RESET (0).
 * Nếu module nút nhấn Grove xuất mức cao khi nhấn, đổi BUTTON_ACTIVE_LOW thành 0. */
#define BUTTON_ACTIVE_LOW       1

/* Cấu hình số tick (1 tick = 10 ms) để phát hiện nhấn giữ (100 tick = 1 giây)
 * và chu kỳ lặp tự động khi giữ nút (25 tick = 250 ms) */
#define BUTTON_LONG_PRESS_TICKS 100U
#define BUTTON_REPEAT_TICKS     25U

void    button_init(void);
void    button_read(void);                      /* Task đọc nút mỗi 10 ms */
uint8_t isButtonPressed(uint8_t index);         /* Trả về 1 đúng 1 lần khi nút được nhấn */
uint8_t isButtonLongPressed(uint8_t index);     /* Trả về 1 mỗi chu kỳ lặp khi nhấn giữ */
void    clearButtonFlags(void);                 /* Xóa toàn bộ cờ nút khi chuyển chế độ */

#endif /* INC_BUTTON_H_ */
