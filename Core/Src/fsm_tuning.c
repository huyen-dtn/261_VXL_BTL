#include "fsm_tuning.h"
#include <stdio.h>
#include "global.h"

static uint8_t blink_on = 1U;

/* Hàm giới hạn giá trị thời gian trong khoảng [TIME_MIN_SEC .. TIME_MAX_SEC] */
static uint8_t tune_increment(uint8_t val) {
    return (val >= TIME_MAX_SEC) ? TIME_MIN_SEC : (uint8_t)(val + 1U);
}

static uint8_t tune_decrement(uint8_t val) {
    return (val <= TIME_MIN_SEC) ? TIME_MAX_SEC : (uint8_t)(val - 1U);
}

/* Chớp tắt màu đèn đang chỉnh với tần số 2 Hz (chu kỳ 500 ms = 250 ms sáng + 250 ms tắt)
 * Lưu ý: với đèn XANH, chỉ chớp luân phiên Tuyến 1 và Tuyến 2 (không bao giờ bật XANH cả 2 tuyến!) */
static void tune_blink_lights(TrafficColor_t color) {
    if (timer_flag[TIMER_BLINK] == 1U) {
        setTimer(TIMER_BLINK, 250U);
        blink_on = (blink_on == 0U) ? 1U : 0U;
    }

    if (color == GREEN) {
        /* Đảm bảo tuyệt đối quy tắc an toàn: không bao giờ có 2 tuyến cùng XANH */
        if (blink_on != 0U) {
            traffic_set_both(GREEN, RED);
        } else {
            traffic_set_both(RED, GREEN);
        }
    } else {
        TrafficColor_t out = (blink_on != 0U) ? color : LIGHT_OFF;
        traffic_set_both(out, out);
    }
}

static void tune_update_lcd(const char *color_name, uint8_t cur_val, uint8_t new_val) {
    char line1[24];
    char line2[24];

    /* Dòng 1 (16 ký tự): "TUNE RED   C:05s" */
    (void)snprintf(line1, sizeof(line1), "TUNE %-5s C:%02us",
                   color_name, (unsigned int)(cur_val % 100U));
    /* Dòng 2 (16 ký tự): "New:05 R05Y02G03" */
    (void)snprintf(line2, sizeof(line2), "New:%02u R%02uY%02uG%02u",
                   (unsigned int)(new_val % 100U),
                   (unsigned int)(draft_red % 100U),
                   (unsigned int)(draft_amber % 100U),
                   (unsigned int)(draft_green % 100U));

    lcd_set_line(0U, line1);
    lcd_set_line(1U, line2);
}

void fsm_tuning_run(void) {
    switch (status) {
        /* ====================================================================
         * BƯỚC 1: CHỈNH THỜI GIAN ĐÈN ĐỎ (TUNE_RED)
         * ==================================================================== */
        case TUNE_RED_INIT:
            clearButtonFlags();
            clearAllTimers();

            draft_red   = sec_red;
            draft_amber = sec_amber;
            draft_green = sec_green;
            blink_on    = 1U;

            traffic_set_both(RED, RED);
            setTimer(TIMER_BLINK, 250U);
            tune_update_lcd("RED", sec_red, draft_red);
            status = TUNE_RED;
            break;

        case TUNE_RED:
            tune_blink_lights(RED);

            /* Nút 2 (nhấn đơn hoặc nhấn giữ): Tăng draft_red */
            if ((isButtonPressed(BTN_INC_MAN_SWITCH) == 1U) ||
                (isButtonLongPressed(BTN_INC_MAN_SWITCH) == 1U)) {
                draft_red = tune_increment(draft_red);
                tune_update_lcd("RED", sec_red, draft_red);
            }
            /* Nút 3 (nhấn đơn hoặc nhấn giữ): Giảm draft_red */
            if ((isButtonPressed(BTN_DEC_MAN_SUB) == 1U) ||
                (isButtonLongPressed(BTN_DEC_MAN_SUB) == 1U)) {
                draft_red = tune_decrement(draft_red);
                tune_update_lcd("RED", sec_red, draft_red);
            }
            /* Nút 4 (CONFIRM) hoặc Nút 1 (MODE): Chuyển sang chỉnh đèn VÀNG */
            if ((isButtonPressed(BTN_CONFIRM) == 1U) ||
                (isButtonPressed(BTN_MODE) == 1U)) {
                status = TUNE_AMBER_INIT;
            }
            break;

        /* ====================================================================
         * BƯỚC 2: CHỈNH THỜI GIAN ĐÈN VÀNG (TUNE_AMBER)
         * ==================================================================== */
        case TUNE_AMBER_INIT:
            clearButtonFlags();
            blink_on = 1U;
            setTimer(TIMER_BLINK, 250U);
            tune_update_lcd("AMBER", sec_amber, draft_amber);
            status = TUNE_AMBER;
            break;

        case TUNE_AMBER:
            tune_blink_lights(AMBER);

            if ((isButtonPressed(BTN_INC_MAN_SWITCH) == 1U) ||
                (isButtonLongPressed(BTN_INC_MAN_SWITCH) == 1U)) {
                draft_amber = tune_increment(draft_amber);
                tune_update_lcd("AMBER", sec_amber, draft_amber);
            }
            if ((isButtonPressed(BTN_DEC_MAN_SUB) == 1U) ||
                (isButtonLongPressed(BTN_DEC_MAN_SUB) == 1U)) {
                draft_amber = tune_decrement(draft_amber);
                tune_update_lcd("AMBER", sec_amber, draft_amber);
            }
            if ((isButtonPressed(BTN_CONFIRM) == 1U) ||
                (isButtonPressed(BTN_MODE) == 1U)) {
                status = TUNE_GREEN_INIT;
            }
            break;

        /* ====================================================================
         * BƯỚC 3: CHỈNH THỜI GIAN ĐÈN XANH & KIỂM TRA RÀNG BUỘC (TUNE_GREEN)
         * ==================================================================== */
        case TUNE_GREEN_INIT:
            clearButtonFlags();
            blink_on = 1U;
            setTimer(TIMER_BLINK, 250U);
            tune_update_lcd("GREEN", sec_green, draft_green);
            status = TUNE_GREEN;
            break;

        case TUNE_GREEN:
            tune_blink_lights(GREEN);

            if ((isButtonPressed(BTN_INC_MAN_SWITCH) == 1U) ||
                (isButtonLongPressed(BTN_INC_MAN_SWITCH) == 1U)) {
                draft_green = tune_increment(draft_green);
                tune_update_lcd("GREEN", sec_green, draft_green);
            }
            if ((isButtonPressed(BTN_DEC_MAN_SUB) == 1U) ||
                (isButtonLongPressed(BTN_DEC_MAN_SUB) == 1U)) {
                draft_green = tune_decrement(draft_green);
                tune_update_lcd("GREEN", sec_green, draft_green);
            }

            /* Nút 1 (MODE): Hủy chỉnh sửa, quay về AUTO với thông số cũ */
            if (isButtonPressed(BTN_MODE) == 1U) {
                draft_red   = sec_red;
                draft_amber = sec_amber;
                draft_green = sec_green;
                status      = AUTO_INIT;
            }
            /* Nút 4 (CONFIRM): Kiểm tra ràng buộc hợp lệ trước khi áp dụng */
            else if (isButtonPressed(BTN_CONFIRM) == 1U) {
                /* Ràng buộc hợp lệ bắt buộc của ngã tư 2 tuyến:
                 * 1) Thời gian mỗi màu >= 1 giây, Đỏ >= 2 giây
                 * 2) Thời gian Đỏ phải bằng tổng thời gian Xanh + Vàng (R == G + Y) */
                if ((draft_red >= 2U) &&
                    (draft_green >= 1U) &&
                    (draft_amber >= 1U) &&
                    (draft_red == (uint8_t)(draft_green + draft_amber))) {
                    sec_red    = draft_red;
                    sec_amber  = draft_amber;
                    sec_green  = draft_green;
                    time_red   = (uint32_t)sec_red   * 1000U;
                    time_amber = (uint32_t)sec_amber * 1000U;
                    time_green = (uint32_t)sec_green * 1000U;
                    status     = AUTO_INIT;
                } else {
                    /* Khi người dùng nhập bộ thông số không hợp lệ (R != G + Y):
                     * Báo lỗi rõ ràng trên LCD trong 2 giây, khôi phục giá trị hợp lệ cũ */
                    traffic_set_both(RED, RED);
                    lcd_set_line(0U, "ERR: R != G + Y ");
                    lcd_set_line(1U, "Reverted to Safe");
                    setTimer(TIMER_MODE_TIMEOUT, 2000U);
                    status = TUNE_VALIDATE_ERROR;
                }
            }
            break;

        case TUNE_VALIDATE_ERROR:
            traffic_set_both(RED, RED);
            if ((timer_flag[TIMER_MODE_TIMEOUT] == 1U) ||
                (isButtonPressed(BTN_MODE) == 1U) ||
                (isButtonPressed(BTN_CONFIRM) == 1U)) {
                draft_red   = sec_red;
                draft_amber = sec_amber;
                draft_green = sec_green;
                status      = AUTO_INIT;
            }
            break;

        default:
            break;
    }
}
