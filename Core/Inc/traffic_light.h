#ifndef INC_TRAFFIC_LIGHT_H_
#define INC_TRAFFIC_LIGHT_H_

#include <stdint.h>

/* Định nghĩa các trạng thái đèn của 1 tuyến đường */
typedef enum {
    LIGHT_OFF   = 0,
    GREEN       = 1,
    AMBER       = 2,
    RED         = 3
} TrafficColor_t;

/* ============================================================================
 * BẢNG TỔ HỢP TÍN HIỆU 2 CHÂN (A, B) CHO MODULE ĐÈN GIAO THÔNG (MỤC 3.2)
 * Mỗi tổ hợp 2 bit: bit 1 = Tín hiệu A, bit 0 = Tín hiệu B
 *   0b00 (A=0, B=0) : Tắt (LIGHT_OFF)
 *   0b01 (A=0, B=1) : Xanh (GREEN)
 *   0b10 (A=1, B=0) : Vàng (AMBER)
 *   0b11 (A=1, B=1) : Đỏ (RED)
 * Lưu ý: Nếu thực nghiệm ở Bước 3.2 trên phần cứng thực tế có thứ tự khác,
 * chỉ cần đổi giá trị 4 hằng số dưới đây.
 * ============================================================================ */
#define TL_CODE_OFF             0x00U   /* A = 0, B = 0 */
#define TL_CODE_GREEN           0x02U   /* A = 1, B = 0 */
#define TL_CODE_AMBER           0x01U   /* A = 0, B = 1 */
#define TL_CODE_RED             0x03U   /* A = 1, B = 1 */

/* Khởi tạo phần cứng đèn (mặc định đặt cả 2 tuyến ở trạng thái Đỏ an toàn) */
void traffic_init(void);

/* Đặt trạng thái cho từng tuyến: road = 1 hoặc 2; color = LIGHT_OFF, GREEN, AMBER, RED
 * Có khóa liên động an toàn (interlock): không bao giờ cho phép cả 2 tuyến cùng GREEN */
void traffic_set(uint8_t road, TrafficColor_t color);

/* Đặt đồng thời trạng thái cho cả 2 tuyến với kiểm tra an toàn */
void traffic_set_both(TrafficColor_t road1_color, TrafficColor_t road2_color);

/* Chớp đồng thời hai đèn Xanh khi demo chỉnh thời gian trên mô hình. */
void traffic_set_tuning_green(uint8_t on);

/* Đọc trạng thái hiện tại của một tuyến (1 hoặc 2) */
TrafficColor_t traffic_get(uint8_t road);


#endif /* INC_TRAFFIC_LIGHT_H_ */
