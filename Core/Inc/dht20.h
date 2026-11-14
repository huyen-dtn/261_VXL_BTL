#ifndef INC_DHT20_H_
#define INC_DHT20_H_

#include <stdint.h>

/* Địa chỉ I2C 7-bit của cảm biến DHT20 theo datasheet là 0x38 */
#define DHT20_I2C_ADDR_7BIT     0x38U
#define DHT20_I2C_ADDR_8BIT     (DHT20_I2C_ADDR_7BIT << 1U)

typedef struct {
    float    temperature;       /* Nhiệt độ (độ C) */
    float    humidity;          /* Độ ẩm tương đối (%) */
    int16_t  temp_x10;          /* Nhiệt độ nhân 10 (ví dụ 285 = 28.5 C) tiện in LCD */
    int16_t  humi_x10;          /* Độ ẩm nhân 10 (ví dụ 654 = 65.4 %) */
    uint8_t  is_valid;          /* 1 nếu đọc thành công, 0 nếu lỗi kết nối */
} DHT20_Data_t;

void dht20_init(void);

/* Task đọc cảm biến DHT20 theo cơ chế bất đồng bộ 2 pha (không dùng HAL_Delay):
 * - Lần gọi chẵn: gửi lệnh kích hoạt đo (0xAC, 0x33, 0x00)
 * - Lần gọi lẻ (sau >= 100 ms): đọc 7 byte dữ liệu và tính nhiệt độ/độ ẩm */
void dht20_read_task(void);

DHT20_Data_t dht20_get_data(void);

#endif /* INC_DHT20_H_ */
