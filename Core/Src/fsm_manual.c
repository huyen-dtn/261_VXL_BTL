#include "fsm_manual.h"
#include <stdio.h>
#include "global.h"

static void fsm_manual_update_lcd(const char *state_desc) {
    lcd_set_line(0U, state_desc);
    global_update_lcd_env_line();
}

void fsm_manual_run(void) {
    switch (status) {
        case MAN_INIT:
            /* Chuyển từ AUTO sang MANUAL một cách an toàn:
             * - Xóa toàn bộ cờ nút nhấn cũ và dừng các timer tự động
             * - Kiểm tra trạng thái đèn thực tế đang sáng ở 2 tuyến:
             *   + Nếu Tuyến 1 đang Xanh hoặc Vàng -> giữ pha tương ứng bên MANUAL
             *   + Ngược lại -> vào MAN_RED1_GREEN2 (Đỏ 1 - Xanh 2)
             * Nhờ vậy không bao giờ xảy ra xung đột 2 tuyến cùng Xanh hoặc đổi đột ngột */
            clearButtonFlags();
            clearAllTimers();
            setTimer(TIMER_SECOND, 500U); /* Cập nhật nhiệt độ/độ ẩm định kỳ mỗi 0.5s */

            if (traffic_get(1U) == GREEN) {
                status = MAN_GREEN1_RED2;
                fsm_manual_update_lcd("MAN: G1 - R2    ");
            } else if (traffic_get(1U) == AMBER) {
                status = MAN_AMBER1_RED2;
                fsm_manual_update_lcd("MAN: Y1 - R2    ");
            } else if (traffic_get(2U) == AMBER) {
                status = MAN_RED1_AMBER2;
                fsm_manual_update_lcd("MAN: R1 - Y2    ");
            } else {
                status = MAN_RED1_GREEN2;
                fsm_manual_update_lcd("MAN: R1 - G2    ");
            }
            break;

        case MAN_RED1_GREEN2:
            traffic_set_both(RED, GREEN);
            if (timer_flag[TIMER_SECOND] == 1U) {
                setTimer(TIMER_SECOND, 500U);
                fsm_manual_update_lcd("MAN: R1 - G2    ");
            }

            /* Nút 1 (MODE): sang chế độ Chỉnh thời gian (TUNE_RED_INIT) */
            if (isButtonPressed(BTN_MODE) == 1U) {
                status = TUNE_RED_INIT;
            }
            /* Nút 2 (SWITCH): chuyển sang pha trung gian Đỏ 1 - Vàng 2 (an toàn giao thông) */
            else if (isButtonPressed(BTN_INC_MAN_SWITCH) == 1U) {
                status = MAN_RED1_AMBER2;
                fsm_manual_update_lcd("MAN: R1 - Y2    ");
            }
            /* Nút 3 (ALL RED): bật khẩn cấp Đỏ cả 2 tuyến */
            else if (isButtonPressed(BTN_DEC_MAN_SUB) == 1U) {
                status = MAN_ALL_RED;
                fsm_manual_update_lcd("MAN: R1 - R2 (!) ");
            }
            /* Nút 4 (CONFIRM): quay về ngay chế độ Tự động */
            else if (isButtonPressed(BTN_CONFIRM) == 1U) {
                status = AUTO_INIT;
            }
            break;

        case MAN_RED1_AMBER2:
            traffic_set_both(RED, AMBER);
            if (timer_flag[TIMER_SECOND] == 1U) {
                setTimer(TIMER_SECOND, 500U);
                fsm_manual_update_lcd("MAN: R1 - Y2    ");
            }

            if (isButtonPressed(BTN_MODE) == 1U) {
                status = TUNE_RED_INIT;
            } else if (isButtonPressed(BTN_INC_MAN_SWITCH) == 1U) {
                status = MAN_GREEN1_RED2;
                fsm_manual_update_lcd("MAN: G1 - R2    ");
            } else if (isButtonPressed(BTN_DEC_MAN_SUB) == 1U) {
                status = MAN_ALL_RED;
                fsm_manual_update_lcd("MAN: R1 - R2 (!) ");
            } else if (isButtonPressed(BTN_CONFIRM) == 1U) {
                status = AUTO_INIT;
            }
            break;

        case MAN_GREEN1_RED2:
            traffic_set_both(GREEN, RED);
            if (timer_flag[TIMER_SECOND] == 1U) {
                setTimer(TIMER_SECOND, 500U);
                fsm_manual_update_lcd("MAN: G1 - R2    ");
            }

            if (isButtonPressed(BTN_MODE) == 1U) {
                status = TUNE_RED_INIT;
            } else if (isButtonPressed(BTN_INC_MAN_SWITCH) == 1U) {
                status = MAN_AMBER1_RED2;
                fsm_manual_update_lcd("MAN: Y1 - R2    ");
            } else if (isButtonPressed(BTN_DEC_MAN_SUB) == 1U) {
                status = MAN_ALL_RED;
                fsm_manual_update_lcd("MAN: R1 - R2 (!) ");
            } else if (isButtonPressed(BTN_CONFIRM) == 1U) {
                status = AUTO_INIT;
            }
            break;

        case MAN_AMBER1_RED2:
            traffic_set_both(AMBER, RED);
            if (timer_flag[TIMER_SECOND] == 1U) {
                setTimer(TIMER_SECOND, 500U);
                fsm_manual_update_lcd("MAN: Y1 - R2    ");
            }

            if (isButtonPressed(BTN_MODE) == 1U) {
                status = TUNE_RED_INIT;
            } else if (isButtonPressed(BTN_INC_MAN_SWITCH) == 1U) {
                status = MAN_RED1_GREEN2;
                fsm_manual_update_lcd("MAN: R1 - G2    ");
            } else if (isButtonPressed(BTN_DEC_MAN_SUB) == 1U) {
                status = MAN_ALL_RED;
                fsm_manual_update_lcd("MAN: R1 - R2 (!) ");
            } else if (isButtonPressed(BTN_CONFIRM) == 1U) {
                status = AUTO_INIT;
            }
            break;

        case MAN_ALL_RED:
            traffic_set_both(RED, RED);
            if (timer_flag[TIMER_SECOND] == 1U) {
                setTimer(TIMER_SECOND, 500U);
                fsm_manual_update_lcd("MAN: R1 - R2 (!) ");
            }

            if (isButtonPressed(BTN_MODE) == 1U) {
                status = TUNE_RED_INIT;
            } else if ((isButtonPressed(BTN_INC_MAN_SWITCH) == 1U) ||
                       (isButtonPressed(BTN_DEC_MAN_SUB) == 1U)) {
                status = MAN_RED1_GREEN2;
                fsm_manual_update_lcd("MAN: R1 - G2    ");
            } else if (isButtonPressed(BTN_CONFIRM) == 1U) {
                status = AUTO_INIT;
            }
            break;

        default:
            break;
    }
}
