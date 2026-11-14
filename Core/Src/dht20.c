#include "dht20.h"
#include "main.h"

#ifdef HAL_I2C_MODULE_ENABLED
extern I2C_HandleTypeDef hi2c1;
#else
/* Giao tiếp I2C qua GPIO PB8 (SCL) / PB9 (SDA) khi chưa bật HAL_I2C_MODULE_ENABLED trong .ioc */
static void sw_i2c_delay(void) {
    for (volatile uint32_t i = 0U; i < 40U; i++) { __NOP(); }
}
static void sw_i2c_init_pins(void) {
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    __HAL_RCC_GPIOB_CLK_ENABLE();
    HAL_GPIO_WritePin(GPIOB, I2C_SCL_Pin | I2C_SDA_Pin, GPIO_PIN_SET);
    GPIO_InitStruct.Pin = I2C_SCL_Pin | I2C_SDA_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}
static void sw_i2c_start(void) {
    HAL_GPIO_WritePin(GPIOB, I2C_SDA_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOB, I2C_SCL_Pin, GPIO_PIN_SET);
    sw_i2c_delay();
    HAL_GPIO_WritePin(GPIOB, I2C_SDA_Pin, GPIO_PIN_RESET);
    sw_i2c_delay();
    HAL_GPIO_WritePin(GPIOB, I2C_SCL_Pin, GPIO_PIN_RESET);
}
static void sw_i2c_stop(void) {
    HAL_GPIO_WritePin(GPIOB, I2C_SDA_Pin, GPIO_PIN_RESET);
    sw_i2c_delay();
    HAL_GPIO_WritePin(GPIOB, I2C_SCL_Pin, GPIO_PIN_SET);
    sw_i2c_delay();
    HAL_GPIO_WritePin(GPIOB, I2C_SDA_Pin, GPIO_PIN_SET);
    sw_i2c_delay();
}
static uint8_t sw_i2c_write_byte(uint8_t b) {
    for (uint8_t i = 0U; i < 8U; i++) {
        HAL_GPIO_WritePin(GPIOB, I2C_SDA_Pin, ((b & 0x80U) != 0U) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        b <<= 1U;
        sw_i2c_delay();
        HAL_GPIO_WritePin(GPIOB, I2C_SCL_Pin, GPIO_PIN_SET);
        sw_i2c_delay();
        HAL_GPIO_WritePin(GPIOB, I2C_SCL_Pin, GPIO_PIN_RESET);
    }
    HAL_GPIO_WritePin(GPIOB, I2C_SDA_Pin, GPIO_PIN_SET);
    sw_i2c_delay();
    HAL_GPIO_WritePin(GPIOB, I2C_SCL_Pin, GPIO_PIN_SET);
    sw_i2c_delay();
    uint8_t ack = (HAL_GPIO_ReadPin(GPIOB, I2C_SDA_Pin) == GPIO_PIN_RESET) ? 1U : 0U;
    HAL_GPIO_WritePin(GPIOB, I2C_SCL_Pin, GPIO_PIN_RESET);
    return ack;
}
static uint8_t sw_i2c_read_byte(uint8_t send_ack) {
    uint8_t b = 0U;
    HAL_GPIO_WritePin(GPIOB, I2C_SDA_Pin, GPIO_PIN_SET);
    for (uint8_t i = 0U; i < 8U; i++) {
        b <<= 1U;
        sw_i2c_delay();
        HAL_GPIO_WritePin(GPIOB, I2C_SCL_Pin, GPIO_PIN_SET);
        sw_i2c_delay();
        if (HAL_GPIO_ReadPin(GPIOB, I2C_SDA_Pin) == GPIO_PIN_SET) {
            b |= 1U;
        }
        HAL_GPIO_WritePin(GPIOB, I2C_SCL_Pin, GPIO_PIN_RESET);
    }
    HAL_GPIO_WritePin(GPIOB, I2C_SDA_Pin, (send_ack != 0U) ? GPIO_PIN_RESET : GPIO_PIN_SET);
    sw_i2c_delay();
    HAL_GPIO_WritePin(GPIOB, I2C_SCL_Pin, GPIO_PIN_SET);
    sw_i2c_delay();
    HAL_GPIO_WritePin(GPIOB, I2C_SCL_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, I2C_SDA_Pin, GPIO_PIN_SET);
    return b;
}
#endif

static HAL_StatusTypeDef dht20_i2c_tx(uint8_t *pData, uint16_t Size) {
#ifdef HAL_I2C_MODULE_ENABLED
    return HAL_I2C_Master_Transmit(&hi2c1, DHT20_I2C_ADDR_8BIT, pData, Size, 20U);
#else
    sw_i2c_start();
    if (sw_i2c_write_byte(DHT20_I2C_ADDR_8BIT) == 0U) { sw_i2c_stop(); return HAL_ERROR; }
    for (uint16_t i = 0U; i < Size; i++) {
        if (sw_i2c_write_byte(pData[i]) == 0U) { sw_i2c_stop(); return HAL_ERROR; }
    }
    sw_i2c_stop();
    return HAL_OK;
#endif
}

static HAL_StatusTypeDef dht20_i2c_rx(uint8_t *pData, uint16_t Size) {
#ifdef HAL_I2C_MODULE_ENABLED
    return HAL_I2C_Master_Receive(&hi2c1, DHT20_I2C_ADDR_8BIT, pData, Size, 20U);
#else
    sw_i2c_start();
    if (sw_i2c_write_byte((uint8_t)(DHT20_I2C_ADDR_8BIT | 0x01U)) == 0U) { sw_i2c_stop(); return HAL_ERROR; }
    for (uint16_t i = 0U; i < Size; i++) {
        pData[i] = sw_i2c_read_byte(((i + 1U) < Size) ? 1U : 0U);
    }
    sw_i2c_stop();
    return HAL_OK;
#endif
}

typedef enum {
    DHT20_STATE_TRIGGER = 0,
    DHT20_STATE_READ    = 1
} DHT20_Phase_t;

static DHT20_Phase_t dht20_phase = DHT20_STATE_TRIGGER;
static DHT20_Data_t  sensor_data = {25.0f, 60.0f, 250, 600, 0U};

static uint8_t dht20_calc_crc8(const uint8_t *buf, uint8_t len) {
    uint8_t crc = 0xFFU;
    for (uint8_t i = 0U; i < len; i++) {
        crc ^= buf[i];
        for (uint8_t b = 0U; b < 8U; b++) {
            if ((crc & 0x80U) != 0U) {
                crc = (uint8_t)((crc << 1U) ^ 0x31U);
            } else {
                crc = (uint8_t)(crc << 1U);
            }
        }
    }
    return crc;
}

void dht20_init(void) {
#ifndef HAL_I2C_MODULE_ENABLED
    sw_i2c_init_pins();
#endif
    dht20_phase = DHT20_STATE_TRIGGER;
    uint8_t status_cmd = 0x71U;
    uint8_t status_val = 0U;
    if (dht20_i2c_tx(&status_cmd, 1U) == HAL_OK) {
        if (dht20_i2c_rx(&status_val, 1U) == HAL_OK) {
            sensor_data.is_valid = 1U;
        }
    }
}

void dht20_read_task(void) {
    if (dht20_phase == DHT20_STATE_TRIGGER) {
        uint8_t cmd[3] = {0xACU, 0x33U, 0x00U};
        if (dht20_i2c_tx(cmd, 3U) == HAL_OK) {
            dht20_phase = DHT20_STATE_READ;
        } else {
            sensor_data.is_valid = 0U;
        }
    } else {
        uint8_t rx_buf[7] = {0U};
        if (dht20_i2c_rx(rx_buf, 7U) == HAL_OK) {
            if (((rx_buf[0] & 0x80U) == 0U) && (dht20_calc_crc8(rx_buf, 6U) == rx_buf[6])) {
                uint32_t raw_humi = ((uint32_t)rx_buf[1] << 12U) |
                                    ((uint32_t)rx_buf[2] << 4U)  |
                                    ((uint32_t)(rx_buf[3] >> 4U) & 0x0FU);

                uint32_t raw_temp = (((uint32_t)rx_buf[3] & 0x0FU) << 16U) |
                                    ((uint32_t)rx_buf[4] << 8U)           |
                                    ((uint32_t)rx_buf[5]);

                sensor_data.humidity    = ((float)raw_humi * 100.0f) / 1048576.0f;
                sensor_data.temperature = ((float)raw_temp * 200.0f) / 1048576.0f - 50.0f;

                sensor_data.humi_x10 = (int16_t)(sensor_data.humidity * 10.0f + 0.5f);
                sensor_data.temp_x10 = (int16_t)(sensor_data.temperature * 10.0f + 0.5f);
                sensor_data.is_valid = 1U;
            }
        } else {
            sensor_data.is_valid = 0U;
        }
        dht20_phase = DHT20_STATE_TRIGGER;
    }
}

DHT20_Data_t dht20_get_data(void) {
    return sensor_data;
}
