#include "button.h"
#include "main.h"

#if (BUTTON_ACTIVE_LOW == 1)
#define BUTTON_PRESSED_STATE    GPIO_PIN_RESET
#define BUTTON_NORMAL_STATE     GPIO_PIN_SET
#else
#define BUTTON_PRESSED_STATE    GPIO_PIN_SET
#define BUTTON_NORMAL_STATE     GPIO_PIN_RESET
#endif

static GPIO_TypeDef* const BUTTON_PORTS[NUM_BUTTONS] = {
    BTN_1_GPIO_Port,
    BTN_2_GPIO_Port,
    BTN_3_GPIO_Port,
    BTN_4_GPIO_Port
};

static const uint16_t BUTTON_PINS[NUM_BUTTONS] = {
    BTN_1_Pin,
    BTN_2_Pin,
    BTN_3_Pin,
    BTN_4_Pin
};

/* Bộ lọc chống dội 3 mẫu liên tiếp + trạng thái ổn định trước đó */
static GPIO_PinState KeyReg0[NUM_BUTTONS];
static GPIO_PinState KeyReg1[NUM_BUTTONS];
static GPIO_PinState KeyReg2[NUM_BUTTONS];
static GPIO_PinState KeyReg3[NUM_BUTTONS];

static uint16_t TimeOutForKeyPress[NUM_BUTTONS];
static uint8_t  button_flag[NUM_BUTTONS];
static uint8_t  button_long_flag[NUM_BUTTONS];

void button_init(void) {
    for (uint8_t i = 0U; i < NUM_BUTTONS; i++) {
        KeyReg0[i] = BUTTON_NORMAL_STATE;
        KeyReg1[i] = BUTTON_NORMAL_STATE;
        KeyReg2[i] = BUTTON_NORMAL_STATE;
        KeyReg3[i] = BUTTON_NORMAL_STATE;
        TimeOutForKeyPress[i] = BUTTON_LONG_PRESS_TICKS;
        button_flag[i] = 0U;
        button_long_flag[i] = 0U;
    }
}

void clearButtonFlags(void) {
    for (uint8_t i = 0U; i < NUM_BUTTONS; i++) {
        button_flag[i] = 0U;
        button_long_flag[i] = 0U;
    }
}

uint8_t isButtonPressed(uint8_t index) {
    if (index >= NUM_BUTTONS) {
        return 0U;
    }
    if (button_flag[index] == 1U) {
        button_flag[index] = 0U;
        return 1U;
    }
    return 0U;
}

uint8_t isButtonLongPressed(uint8_t index) {
    if (index >= NUM_BUTTONS) {
        return 0U;
    }
    if (button_long_flag[index] == 1U) {
        button_long_flag[index] = 0U;
        return 1U;
    }
    return 0U;
}

void button_read(void) {
    for (uint8_t i = 0U; i < NUM_BUTTONS; i++) {
        KeyReg2[i] = KeyReg1[i];
        KeyReg1[i] = KeyReg0[i];
        KeyReg0[i] = HAL_GPIO_ReadPin(BUTTON_PORTS[i], BUTTON_PINS[i]);

        /* Khi 3 lần đọc liên tiếp (30 ms) cho cùng một mức logic ổn định */
        if ((KeyReg0[i] == KeyReg1[i]) && (KeyReg1[i] == KeyReg2[i])) {
            if (KeyReg3[i] != KeyReg2[i]) {
                KeyReg3[i] = KeyReg2[i];
                if (KeyReg2[i] == BUTTON_PRESSED_STATE) {
                    button_flag[i] = 1U;
                    TimeOutForKeyPress[i] = BUTTON_LONG_PRESS_TICKS;
                }
            } else {
                /* Nút đang giữ nguyên trạng thái ổn định */
                if (KeyReg2[i] == BUTTON_PRESSED_STATE) {
                    if (TimeOutForKeyPress[i] > 0U) {
                        TimeOutForKeyPress[i]--;
                        if (TimeOutForKeyPress[i] == 0U) {
                            button_long_flag[i] = 1U;
                            /* Nạp lại chu kỳ lặp nhanh hơn (250 ms) khi giữ nút */
                            TimeOutForKeyPress[i] = BUTTON_REPEAT_TICKS;
                        }
                    }
                }
            }
        }
    }
}
