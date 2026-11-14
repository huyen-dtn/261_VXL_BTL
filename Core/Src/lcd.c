#include "lcd.h"
#include "main.h"
#include <stdio.h>
#include <string.h>

#ifdef HAL_I2C_MODULE_ENABLED
extern I2C_HandleTypeDef hi2c1;
#else
static void lcd_sw_delay(void) {
    for (volatile uint32_t i = 0U; i < 40U; i++) { __NOP(); }
}
static void lcd_sw_start(void) {
    HAL_GPIO_WritePin(GPIOB, I2C_SDA_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOB, I2C_SCL_Pin, GPIO_PIN_SET);
    lcd_sw_delay();
    HAL_GPIO_WritePin(GPIOB, I2C_SDA_Pin, GPIO_PIN_RESET);
    lcd_sw_delay();
    HAL_GPIO_WritePin(GPIOB, I2C_SCL_Pin, GPIO_PIN_RESET);
}
static void lcd_sw_stop(void) {
    HAL_GPIO_WritePin(GPIOB, I2C_SDA_Pin, GPIO_PIN_RESET);
    lcd_sw_delay();
    HAL_GPIO_WritePin(GPIOB, I2C_SCL_Pin, GPIO_PIN_SET);
    lcd_sw_delay();
    HAL_GPIO_WritePin(GPIOB, I2C_SDA_Pin, GPIO_PIN_SET);
    lcd_sw_delay();
}
static uint8_t lcd_sw_write_byte(uint8_t b) {
    for (uint8_t i = 0U; i < 8U; i++) {
        HAL_GPIO_WritePin(GPIOB, I2C_SDA_Pin, ((b & 0x80U) != 0U) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        b <<= 1U;
        lcd_sw_delay();
        HAL_GPIO_WritePin(GPIOB, I2C_SCL_Pin, GPIO_PIN_SET);
        lcd_sw_delay();
        HAL_GPIO_WritePin(GPIOB, I2C_SCL_Pin, GPIO_PIN_RESET);
    }
    HAL_GPIO_WritePin(GPIOB, I2C_SDA_Pin, GPIO_PIN_SET);
    lcd_sw_delay();
    HAL_GPIO_WritePin(GPIOB, I2C_SCL_Pin, GPIO_PIN_SET);
    lcd_sw_delay();
    uint8_t ack = (HAL_GPIO_ReadPin(GPIOB, I2C_SDA_Pin) == GPIO_PIN_RESET) ? 1U : 0U;
    HAL_GPIO_WritePin(GPIOB, I2C_SCL_Pin, GPIO_PIN_RESET);
    return ack;
}
#endif

static HAL_StatusTypeDef lcd_i2c_ready(uint16_t DevAddress) {
#ifdef HAL_I2C_MODULE_ENABLED
    return HAL_I2C_IsDeviceReady(&hi2c1, DevAddress, 2U, 10U);
#else
    lcd_sw_start();
    uint8_t ack = lcd_sw_write_byte((uint8_t)DevAddress);
    lcd_sw_stop();
    return (ack != 0U) ? HAL_OK : HAL_ERROR;
#endif
}

static HAL_StatusTypeDef lcd_i2c_tx(uint16_t DevAddress, uint8_t *pData, uint16_t Size) {
#ifdef HAL_I2C_MODULE_ENABLED
    return HAL_I2C_Master_Transmit(&hi2c1, DevAddress, pData, Size, 10U);
#else
    lcd_sw_start();
    if (lcd_sw_write_byte((uint8_t)DevAddress) == 0U) { lcd_sw_stop(); return HAL_ERROR; }
    for (uint16_t i = 0U; i < Size; i++) {
        if (lcd_sw_write_byte(pData[i]) == 0U) { lcd_sw_stop(); return HAL_ERROR; }
    }
    lcd_sw_stop();
    return HAL_OK;
#endif
}

typedef enum {
    LCD_DRIVER_PCF8574 = 0,
    LCD_DRIVER_AIP31068
} LCD_DriverType_t;

static uint8_t          lcd_addr_8bit = (LCD_DEFAULT_ADDR_PCF1 << 1U);
static uint8_t          lcd_addr_7bit = LCD_DEFAULT_ADDR_PCF1;
static LCD_DriverType_t lcd_driver    = LCD_DRIVER_PCF8574;

static char    lcd_buffer[2][17];
static char    lcd_shadow[2][17];
static uint8_t lcd_dirty = 1U;

static void lcd_send_cmd(uint8_t cmd) {
    if (lcd_driver == LCD_DRIVER_AIP31068) {
        uint8_t buf[2] = {0x80U, cmd};
        (void)lcd_i2c_tx(lcd_addr_8bit, buf, 2U);
    } else {
        uint8_t data_u = (uint8_t)(cmd & 0xF0U);
        uint8_t data_l = (uint8_t)((cmd << 4U) & 0xF0U);
        uint8_t data_t[4];
        data_t[0] = data_u | 0x0CU;
        data_t[1] = data_u | 0x08U;
        data_t[2] = data_l | 0x0CU;
        data_t[3] = data_l | 0x08U;
        (void)lcd_i2c_tx(lcd_addr_8bit, data_t, 4U);
    }
}

static void lcd_send_data(uint8_t data) {
    if (lcd_driver == LCD_DRIVER_AIP31068) {
        uint8_t buf[2] = {0x40U, data};
        (void)lcd_i2c_tx(lcd_addr_8bit, buf, 2U);
    } else {
        uint8_t data_u = (uint8_t)(data & 0xF0U);
        uint8_t data_l = (uint8_t)((data << 4U) & 0xF0U);
        uint8_t data_t[4];
        data_t[0] = data_u | 0x0DU;
        data_t[1] = data_u | 0x09U;
        data_t[2] = data_l | 0x0DU;
        data_t[3] = data_l | 0x09U;
        (void)lcd_i2c_tx(lcd_addr_8bit, data_t, 4U);
    }
}

static void lcd_autodetect_address(void) {
    const uint8_t preferred[] = {
        LCD_DEFAULT_ADDR_PCF1,
        LCD_DEFAULT_ADDR_PCF2,
        LCD_DEFAULT_ADDR_GROVE
    };

    for (uint8_t i = 0U; i < sizeof(preferred); i++) {
        uint8_t addr = preferred[i];
        if (lcd_i2c_ready((uint16_t)(addr << 1U)) == HAL_OK) {
            lcd_addr_7bit = addr;
            lcd_addr_8bit = (uint8_t)(addr << 1U);
            lcd_driver = (addr == LCD_DEFAULT_ADDR_GROVE) ? LCD_DRIVER_AIP31068 : LCD_DRIVER_PCF8574;
            return;
        }
    }

    for (uint8_t addr = 0x08U; addr < 0x78U; addr++) {
        if (addr == 0x38U) {
            continue;
        }
        if (lcd_i2c_ready((uint16_t)(addr << 1U)) == HAL_OK) {
            lcd_addr_7bit = addr;
            lcd_addr_8bit = (uint8_t)(addr << 1U);
            lcd_driver = (addr == LCD_DEFAULT_ADDR_GROVE) ? LCD_DRIVER_AIP31068 : LCD_DRIVER_PCF8574;
            return;
        }
    }
}

void lcd_init(void) {
    lcd_autodetect_address();

    if (lcd_driver == LCD_DRIVER_AIP31068) {
        lcd_send_cmd(0x38U);
        lcd_send_cmd(0x0CU);
        lcd_send_cmd(0x01U);
        lcd_send_cmd(0x06U);
    } else {
        lcd_send_cmd(0x33U);
        lcd_send_cmd(0x32U);
        lcd_send_cmd(0x28U);
        lcd_send_cmd(0x0CU);
        lcd_send_cmd(0x06U);
        lcd_send_cmd(0x01U);
    }

    for (uint8_t r = 0U; r < 2U; r++) {
        memset(lcd_buffer[r], ' ', 16U);
        lcd_buffer[r][16] = '\0';
        memset(lcd_shadow[r], 0, sizeof(lcd_shadow[r]));
    }
    lcd_dirty = 1U;
}

void lcd_clear(void) {
    for (uint8_t r = 0U; r < 2U; r++) {
        memset(lcd_buffer[r], ' ', 16U);
        lcd_buffer[r][16] = '\0';
    }
    lcd_dirty = 1U;
}

void lcd_goto_XY(uint8_t row, uint8_t col) {
    if (col > 15U) {
        col = 15U;
    }
    uint8_t address = (row == 0U) ? (uint8_t)(0x80U + col) : (uint8_t)(0xC0U + col);
    lcd_send_cmd(address);
}

void lcd_send_string(const char *str) {
    if (str == NULL) {
        return;
    }
    while (*str != '\0') {
        lcd_send_data((uint8_t)(*str));
        str++;
    }
}

void lcd_send_number(int32_t num) {
    char buf[12];
    (void)snprintf(buf, sizeof(buf), "%ld", (long)num);
    lcd_send_string(buf);
}

void lcd_set_line(uint8_t row, const char *text) {
    if ((row >= 2U) || (text == NULL)) {
        return;
    }
    char formatted[17];
    size_t len = strlen(text);
    for (uint8_t i = 0U; i < 16U; i++) {
        formatted[i] = (i < len) ? text[i] : ' ';
    }
    formatted[16] = '\0';

    if (strncmp(lcd_buffer[row], formatted, 16U) != 0) {
        memcpy(lcd_buffer[row], formatted, 17U);
        lcd_dirty = 1U;
    }
}

void lcd_refresh_task(void) {
    if (lcd_dirty == 0U) {
        return;
    }
    for (uint8_t r = 0U; r < 2U; r++) {
        if (strncmp(lcd_buffer[r], lcd_shadow[r], 16U) != 0) {
            lcd_goto_XY(r, 0U);
            lcd_send_string(lcd_buffer[r]);
            memcpy(lcd_shadow[r], lcd_buffer[r], 17U);
        }
    }
    lcd_dirty = 0U;
}

uint8_t lcd_get_detected_addr(void) {
    return lcd_addr_7bit;
}
