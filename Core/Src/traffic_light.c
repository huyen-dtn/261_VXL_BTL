#include "traffic_light.h"
#include "main.h"

static TrafficColor_t current_color[2] = {RED, RED};

static uint8_t traffic_color_to_code(TrafficColor_t color) {
    switch (color) {
        case GREEN:     return TL_CODE_GREEN;
        case AMBER:     return TL_CODE_AMBER;
        case RED:       return TL_CODE_RED;
        case LIGHT_OFF:
        default:        return TL_CODE_OFF;
    }
}

static void traffic_write_pins(uint8_t road, uint8_t code) {
    GPIO_PinState pin_a = ((code >> 1U) & 0x01U) ? GPIO_PIN_SET : GPIO_PIN_RESET;
    GPIO_PinState pin_b = (code & 0x01U)         ? GPIO_PIN_SET : GPIO_PIN_RESET;

    if (road == 1U) {
        HAL_GPIO_WritePin(TL1_A_GPIO_Port, TL1_A_Pin, pin_a);
        HAL_GPIO_WritePin(TL1_B_GPIO_Port, TL1_B_Pin, pin_b);
    } else if (road == 2U) {
        HAL_GPIO_WritePin(TL2_A_GPIO_Port, TL2_A_Pin, pin_a);
        HAL_GPIO_WritePin(TL2_B_GPIO_Port, TL2_B_Pin, pin_b);
    }
}

void traffic_init(void) {
    current_color[0] = RED;
    current_color[1] = RED;
    traffic_write_pins(1U, TL_CODE_RED);
    traffic_write_pins(2U, TL_CODE_RED);
}

void traffic_set(uint8_t road, TrafficColor_t color) {
    if ((road < 1U) || (road > 2U)) {
        return;
    }

    uint8_t idx = road - 1U;
    uint8_t other_idx = (idx == 0U) ? 1U : 0U;
    uint8_t other_road = other_idx + 1U;

    /* Khóa an toàn phần cứng (Hardware Interlock):
     * Nếu một tuyến được bật đèn XANH trong khi tuyến kia đang XANH hoặc VÀNG,
     * cưỡng bức chuyển tuyến kia về ĐỎ trước khi bật XANH cho tuyến này. */
    if ((color == GREEN) && ((current_color[other_idx] == GREEN) || (current_color[other_idx] == AMBER))) {
        current_color[other_idx] = RED;
        traffic_write_pins(other_road, TL_CODE_RED);
    }

    current_color[idx] = color;
    traffic_write_pins(road, traffic_color_to_code(color));
}

void traffic_set_both(TrafficColor_t road1_color, TrafficColor_t road2_color) {
    /* Giữ khóa liên động khi điều khiển qua API thông thường. */
    if ((road1_color == GREEN) && (road2_color == GREEN)) {
        road1_color = RED;
        road2_color = RED;
    }
    /* Đặt tuyến có đèn ĐỎ trước để tránh xung đột thoáng qua trên chân GPIO */
    if (road1_color == RED) {
        traffic_set(1U, road1_color);
        traffic_set(2U, road2_color);
    } else {
        traffic_set(2U, road2_color);
        traffic_set(1U, road1_color);
    }
}

void traffic_set_tuning_green(uint8_t on) {
    TrafficColor_t color = (on != 0U) ? GREEN : LIGHT_OFF;
    uint8_t code = traffic_color_to_code(color);

    current_color[0] = color;
    current_color[1] = color;
    traffic_write_pins(1U, code);
    traffic_write_pins(2U, code);
}

TrafficColor_t traffic_get(uint8_t road) {
    if ((road < 1U) || (road > 2U)) {
        return RED;
    }
    return current_color[road - 1U];
}

