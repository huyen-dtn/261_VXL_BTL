#include "global.h"
#include <stdio.h>

SystemState_t status = AUTO_INIT;

uint8_t  sec_red   = 5U;
uint8_t  sec_amber = 2U;
uint8_t  sec_green = 3U;

uint32_t time_red   = 5000U;
uint32_t time_amber = 2000U;
uint32_t time_green = 3000U;

uint8_t  countdown_road1 = 5U;
uint8_t  countdown_road2 = 3U;

uint8_t  draft_red   = 5U;
uint8_t  draft_amber = 2U;
uint8_t  draft_green = 3U;

void global_init(void) {
    status    = AUTO_INIT;
    sec_red   = 5U;
    sec_amber = 2U;
    sec_green = 3U;

    time_red   = (uint32_t)sec_red   * 1000U;
    time_amber = (uint32_t)sec_amber * 1000U;
    time_green = (uint32_t)sec_green * 1000U;

    draft_red   = sec_red;
    draft_amber = sec_amber;
    draft_green = sec_green;
}

void global_update_lcd_env_line(void) {
    DHT20_Data_t env = dht20_get_data();
    char line2[24];

    if (env.is_valid != 0U) {
        int16_t t_int = env.temp_x10 / 10;
        int16_t t_dec = (env.temp_x10 >= 0) ? (env.temp_x10 % 10) : (-env.temp_x10 % 10);
        int16_t h_int = env.humi_x10 / 10;
        int16_t h_dec = env.humi_x10 % 10;
        /* Format 16 ký tự: "T:28.5C H:65.4% " */
        (void)snprintf(line2, sizeof(line2), "T:%2d.%1dC H:%2d.%1d%%",
                       (int)t_int, (int)t_dec, (int)h_int, (int)h_dec);
    } else {
        (void)snprintf(line2, sizeof(line2), "DHT20: Scanning ");
    }
    lcd_set_line(1U, line2);
}
