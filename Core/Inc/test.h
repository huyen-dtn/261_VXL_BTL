#ifndef __TEST_H
#define __TEST_H

extern I2C_HandleTypeDef hi2c1;

void test_six_leds_sequentially(void);
void test_traffic_light_1(void);
void test_traffic_light_2(void);

void led_user1_toggle(void);
void led_user2_toggle(void);

void I2C_Scan(void);

#endif /* __TEST_H */