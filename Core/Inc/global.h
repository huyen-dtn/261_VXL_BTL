#ifndef INC_GLOBAL_H_
#define INC_GLOBAL_H_

#include <stdint.h>
#include "software_timer.h"
#include "button.h"
#include "traffic_light.h"
#include "dht20.h"
#include "lcd.h"

/* ============================================================================
 * ĐỊNH NGHĨA CÁC TRẠNG THÁI CỦA HỆ THỐNG (3 MÁY TRẠNG THÁI)
 * ============================================================================ */
typedef enum {
    /* --- 1. Máy trạng thái Tự động (fsm_automatic) --- */
    AUTO_INIT           = 1,
    AUTO_RED1_GREEN2    = 2,
    AUTO_RED1_AMBER2    = 3,
    AUTO_GREEN1_RED2    = 4,
    AUTO_AMBER1_RED2    = 5,

    /* --- 2. Máy trạng thái Bằng tay (fsm_manual) --- */
    MAN_INIT            = 10,
    MAN_RED1_GREEN2     = 11,
    MAN_RED1_AMBER2     = 12,
    MAN_GREEN1_RED2     = 13,
    MAN_AMBER1_RED2     = 14,
    MAN_ALL_RED         = 15,

    /* --- 3. Máy trạng thái Chỉnh thời gian (fsm_tuning) --- */
    TUNE_RED_INIT       = 20,
    TUNE_RED            = 21,
    TUNE_AMBER_INIT     = 22,
    TUNE_AMBER          = 23,
    TUNE_GREEN_INIT     = 24,
    TUNE_GREEN          = 25,
    TUNE_VALIDATE_ERROR = 26
} SystemState_t;

/* Giới hạn hợp lệ khi cài đặt thời gian đèn (đơn vị: giây) */
#define TIME_MIN_SEC            1U
#define TIME_MAX_SEC            99U

/* Biến trạng thái toàn cục */
extern SystemState_t status;

/* Thời gian cài đặt chính thức đang áp dụng (đơn vị: ms và giây) */
extern uint32_t time_red;       /* Mặc định: 5000 ms */
extern uint32_t time_amber;     /* Mặc định: 2000 ms */
extern uint32_t time_green;     /* Mặc định: 3000 ms */

extern uint8_t  sec_red;        /* Mặc định: 5 giây */
extern uint8_t  sec_amber;      /* Mặc định: 2 giây */
extern uint8_t  sec_green;      /* Mặc định: 3 giây */

/* Biến đếm ngược số giây còn lại trên từng tuyến ở chế độ Tự động */
extern uint8_t  countdown_road1;
extern uint8_t  countdown_road2;

/* Biến tạm phục vụ chế độ Chỉnh thời gian (fsm_tuning) */
extern uint8_t  draft_red;
extern uint8_t  draft_amber;
extern uint8_t  draft_green;

/* Các hàm tiện ích dùng chung */
void global_init(void);
void global_update_lcd_env_line(void);  /* Cập nhật dòng 2 LCD với nhiệt độ & độ ẩm DHT20 */

#endif /* INC_GLOBAL_H_ */
