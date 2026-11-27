#include "main.h"
#include "global.h"
#include "test.h"
#include <stdint.h>
#include <stdio.h>

/* 1. Bat LED1, sau do thu Do, Vang, Xanh, Tat tren tung tuyen. */
void test_six_leds_sequentially(void)
{
    static const TrafficColor_t colors[] = {RED, AMBER, GREEN, LIGHT_OFF};

    HAL_GPIO_WritePin(USER_LED1_GPIO_Port, USER_LED1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(USER_LED2_GPIO_Port, USER_LED2_Pin, GPIO_PIN_RESET);
    traffic_set_both(LIGHT_OFF, LIGHT_OFF);

    HAL_GPIO_WritePin(USER_LED1_GPIO_Port, USER_LED1_Pin, GPIO_PIN_SET);
    HAL_Delay(250U);

    for (uint8_t road = 1U; road <= 2U; road++) {
        for (uint8_t i = 0U; i < sizeof(colors) / sizeof(colors[0]); i++) {
            traffic_set(road, colors[i]);
            HAL_Delay(1000U);
        }
    }
}

/* 2. Kiem tra 4 to hop (0,0), (0,1), (1,0), (1,1) cua module den 1.
 * Moi to hop duoc giu trong 2 giay.
 */
void test_traffic_light_1(void)
{
    for (uint8_t i = 0U; i < 4U; i++)
    {
        HAL_GPIO_WritePin(TL1_A_GPIO_Port, TL1_A_Pin,
                         (i & 0x02U) ? GPIO_PIN_SET : GPIO_PIN_RESET);

        HAL_GPIO_WritePin(TL1_B_GPIO_Port, TL1_B_Pin,
                         (i & 0x01U) ? GPIO_PIN_SET : GPIO_PIN_RESET);

        HAL_Delay(2000U);
    }

    HAL_GPIO_WritePin(TL1_A_GPIO_Port, TL1_A_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(TL1_B_GPIO_Port, TL1_B_Pin, GPIO_PIN_RESET);
}

/* 3. Kiem tra 4 to hop (0,0), (0,1), (1,0), (1,1) cua module den 2.
 * Moi to hop duoc giu trong 2 giay.
 */
void test_traffic_light_2(void)
{
    for (uint8_t i = 0U; i < 4U; i++)
    {
        HAL_GPIO_WritePin(TL2_A_GPIO_Port, TL2_A_Pin,
                         (i & 0x02U) ? GPIO_PIN_SET : GPIO_PIN_RESET);

        HAL_GPIO_WritePin(TL2_B_GPIO_Port, TL2_B_Pin,
                         (i & 0x01U) ? GPIO_PIN_SET : GPIO_PIN_RESET);

        HAL_Delay(2000U);
    }

    HAL_GPIO_WritePin(TL2_A_GPIO_Port, TL2_A_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(TL2_B_GPIO_Port, TL2_B_Pin, GPIO_PIN_RESET);
}

void led_user1_toggle(void)
{
    HAL_GPIO_TogglePin(USER_LED1_GPIO_Port, USER_LED1_Pin);
}

void led_user2_toggle(void)
{
    HAL_GPIO_TogglePin(USER_LED2_GPIO_Port, USER_LED2_Pin);
}

uint8_t i2c_found[8];
uint8_t i2c_found_count = 0U;

void I2C_Scan(void)
{
    uint8_t addr;

    i2c_found_count = 0U;

    for (addr = 1U; addr < 128U; addr++)
    {
        if (HAL_I2C_IsDeviceReady(&hi2c1,
                                  (uint16_t)(addr << 1),
                                  1U,
                                  10U) == HAL_OK)
        {
            if (i2c_found_count < 8U)
            {
                i2c_found[i2c_found_count] = addr;
                i2c_found_count++;
            }
        }
    }

    char lines[2][17] = {{0}};
    uint8_t row = 0U;
    size_t used = (size_t)snprintf(lines[0], sizeof(lines[0]), "I2C %u:",
                                   (unsigned)i2c_found_count);

    /* Dòng 1 chứa tối đa 3 địa chỉ, dòng 2 chứa 5 địa chỉ còn lại. */
    for (uint8_t i = 0U; i < i2c_found_count; i++) {
        if (i == 3U) {
            row = 1U;
            used = 0U;
        }
        used += (size_t)snprintf(lines[row] + used, sizeof(lines[row]) - used,
                                 " %02X", (unsigned)i2c_found[i]);
    }

    lcd_set_line(0U, lines[0]);
    lcd_set_line(1U, i2c_found_count == 0U ? "No response" : lines[1]);
    lcd_refresh_task();
}
