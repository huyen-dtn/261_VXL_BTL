#include "main.h"
#include "global.h"
#include "test.h"
#include <stdint.h>

/* 1. Dua lan luot 6 ngo ra len muc cao, cach nhau 250 ms.
 * Cac ngo ra truoc do van giu muc cao.
 */
void test_six_leds_sequentially(void)
{
    HAL_GPIO_WritePin(USER_LED1_GPIO_Port, USER_LED1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(TL1_A_GPIO_Port, TL1_A_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(TL1_B_GPIO_Port, TL1_B_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(TL2_A_GPIO_Port, TL2_A_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(TL2_B_GPIO_Port, TL2_B_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(USER_LED2_GPIO_Port, USER_LED2_Pin, GPIO_PIN_RESET);

    HAL_GPIO_WritePin(USER_LED1_GPIO_Port, USER_LED1_Pin, GPIO_PIN_SET);
    HAL_Delay(250U);

    HAL_GPIO_WritePin(TL1_A_GPIO_Port, TL1_A_Pin, GPIO_PIN_SET);
    HAL_Delay(250U);

    HAL_GPIO_WritePin(TL1_B_GPIO_Port, TL1_B_Pin, GPIO_PIN_SET);
    HAL_Delay(250U);

    HAL_GPIO_WritePin(TL2_A_GPIO_Port, TL2_A_Pin, GPIO_PIN_SET);
    HAL_Delay(250U);

    HAL_GPIO_WritePin(TL2_B_GPIO_Port, TL2_B_Pin, GPIO_PIN_SET);
    HAL_Delay(250U);

    HAL_GPIO_WritePin(USER_LED2_GPIO_Port, USER_LED2_Pin, GPIO_PIN_SET);
    HAL_Delay(250U);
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
}
