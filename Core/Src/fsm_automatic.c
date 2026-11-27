#include "fsm_automatic.h"
#include <stdio.h>
#include "global.h"

static void fsm_auto_update_lcd(const char *tag1, uint8_t c1, const char *tag2, uint8_t c2) {
    char line1[24];
    /* Format 16 ký tự: "AUTO R1:05 G2:03" */
    (void)snprintf(line1, sizeof(line1), "AUTO %s:%02u %s:%02u",
                   tag1, (unsigned int)(c1 % 100U), tag2, (unsigned int)(c2 % 100U));
    lcd_set_line(0U, line1);
    global_update_lcd_env_line();
}

void fsm_automatic_run(void) {
    switch (status) {
        case AUTO_INIT:
            /* Khởi tạo an toàn khi mới bật máy hoặc vừa chuyển từ chế độ khác về AUTO:
             * - Xóa toàn bộ cờ nút nhấn và bộ đếm cũ
             * - Đặt Tuyến 1 = ĐỎ (sec_red), Tuyến 2 = XANH (sec_green)
             * - Khởi tạo bộ đếm pha đèn (TIMER_TRAFFIC) và bộ đếm nhịp 1 giây (TIMER_SECOND) */
            clearButtonFlags();
            clearAllTimers();

            traffic_set(1U, RED);
            traffic_set(2U, GREEN);

            countdown_road1 = sec_red;
            countdown_road2 = sec_green;

            setTimer(TIMER_TRAFFIC, time_green);
            setTimer(TIMER_SECOND, 1000U);

            fsm_auto_update_lcd("R1", countdown_road1, "G2", countdown_road2);
            status = AUTO_RED1_GREEN2;
            break;

        case AUTO_RED1_GREEN2:
            traffic_set(1U, RED);
            traffic_set(2U, GREEN);

            /* Cập nhật đếm ngược mỗi 1 giây */
            if (timer_flag[TIMER_SECOND] == 1U) {
                setTimer(TIMER_SECOND, 1000U);
                if (countdown_road1 > 1U) countdown_road1--;
                if (countdown_road2 > 1U) countdown_road2--;
                fsm_auto_update_lcd("R1", countdown_road1, "G2", countdown_road2);
            }

            /* Khi hết thời gian Xanh tuyến 2 -> Chuyển sang Đỏ 1 - Vàng 2 */
            if (timer_flag[TIMER_TRAFFIC] == 1U) {
                status = AUTO_RED1_AMBER2;
                countdown_road1 = sec_amber;
                countdown_road2 = sec_amber;
                setTimer(TIMER_TRAFFIC, time_amber);
                setTimer(TIMER_SECOND, 1000U);
                fsm_auto_update_lcd("R1", countdown_road1, "Y2", countdown_road2);
            }

            /* Nhấn nút MODE (BTN_1) -> Chuyển sang chế độ Bằng tay (MAN_INIT) */
            if (isButtonPressed(BTN_MODE) == 1U) {
                status = MAN_INIT;
            }
            break;

        case AUTO_RED1_AMBER2:
            traffic_set(1U, RED);
            traffic_set(2U, AMBER);

            if (timer_flag[TIMER_SECOND] == 1U) {
                setTimer(TIMER_SECOND, 1000U);
                if (countdown_road1 > 1U) countdown_road1--;
                if (countdown_road2 > 1U) countdown_road2--;
                fsm_auto_update_lcd("R1", countdown_road1, "Y2", countdown_road2);
            }

            /* Khi hết thời gian Vàng tuyến 2 -> Chuyển sang Xanh 1 - Đỏ 2 */
            if (timer_flag[TIMER_TRAFFIC] == 1U) {
                status = AUTO_GREEN1_RED2;
                countdown_road1 = sec_green;
                countdown_road2 = sec_red;
                setTimer(TIMER_TRAFFIC, time_green);
                setTimer(TIMER_SECOND, 1000U);
                fsm_auto_update_lcd("G1", countdown_road1, "R2", countdown_road2);
            }

            if (isButtonPressed(BTN_MODE) == 1U) {
                status = MAN_INIT;
            }
            break;

        case AUTO_GREEN1_RED2:
            traffic_set(1U, GREEN);
            traffic_set(2U, RED);

            if (timer_flag[TIMER_SECOND] == 1U) {
                setTimer(TIMER_SECOND, 1000U);
                if (countdown_road1 > 1U) countdown_road1--;
                if (countdown_road2 > 1U) countdown_road2--;
                fsm_auto_update_lcd("G1", countdown_road1, "R2", countdown_road2);
            }

            /* Khi hết thời gian Xanh tuyến 1 -> Chuyển sang Vàng 1 - Đỏ 2 */
            if (timer_flag[TIMER_TRAFFIC] == 1U) {
                status = AUTO_AMBER1_RED2;
                countdown_road1 = sec_amber;
                countdown_road2 = sec_amber;
                setTimer(TIMER_TRAFFIC, time_amber);
                setTimer(TIMER_SECOND, 1000U);
                fsm_auto_update_lcd("Y1", countdown_road1, "R2", countdown_road2);
            }

            if (isButtonPressed(BTN_MODE) == 1U) {
                status = MAN_INIT;
            }
            break;

        case AUTO_AMBER1_RED2:
            traffic_set(1U, AMBER);
            traffic_set(2U, RED);

            if (timer_flag[TIMER_SECOND] == 1U) {
                setTimer(TIMER_SECOND, 1000U);
                if (countdown_road1 > 1U) countdown_road1--;
                if (countdown_road2 > 1U) countdown_road2--;
                fsm_auto_update_lcd("Y1", countdown_road1, "R2", countdown_road2);
            }

            /* Khi hết thời gian Vàng tuyến 1 -> Quay lại Đỏ 1 - Xanh 2 */
            if (timer_flag[TIMER_TRAFFIC] == 1U) {
                status = AUTO_RED1_GREEN2;
                countdown_road1 = sec_red;
                countdown_road2 = sec_green;
                setTimer(TIMER_TRAFFIC, time_green);
                setTimer(TIMER_SECOND, 1000U);
                fsm_auto_update_lcd("R1", countdown_road1, "G2", countdown_road2);
            }

            if (isButtonPressed(BTN_MODE) == 1U) {
                status = MAN_INIT;
            }
            break;

        default:
            break;
    }
}
