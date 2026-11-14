#ifndef INC_LCD_H_
#define INC_LCD_H_

#include <stdint.h>

/* Các địa chỉ I2C 7-bit phổ biến của module LCD 16x2 I2C:
 * - Module Grove LCD RGB / AIP31068L: 0x3E (hoặc 0x20..0x27)
 * - Module PCF8574T: 0x27
 * - Module PCF8574AT: 0x3F
 * Hàm lcd_init() sẽ tự động quét I2C để nhận diện loại module và địa chỉ! */
#define LCD_DEFAULT_ADDR_PCF1   0x27U
#define LCD_DEFAULT_ADDR_PCF2   0x3FU
#define LCD_DEFAULT_ADDR_GROVE  0x3EU

void    lcd_init(void);
void    lcd_clear(void);
void    lcd_goto_XY(uint8_t row, uint8_t col);
void    lcd_send_string(const char *str);
void    lcd_send_number(int32_t num);

/* Ghi nội dung vào bộ đệm 2 dòng 16 ký tự và chỉ truyền I2C khi có thay đổi
 * giúp tránh hiện tượng nhấp nháy màn hình và giảm thời gian giữ bus I2C */
void    lcd_set_line(uint8_t row, const char *text);
void    lcd_refresh_task(void);
uint8_t lcd_get_detected_addr(void);

#endif /* INC_LCD_H_ */
