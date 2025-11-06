#ifndef MEGA_DISPLAY_H
#define MEGA_DISPLAY_H

#include <pico/stdlib.h>
#include <hardware/pwm.h>

#define CLAMP(x, low, high) ((x) < (low) ? (low) : ((x) > (high) ? (high) : (x)))

static const uint FULL_BRIGHTNESS = 65535;

uint8_t DIGITS[] = {
    0b00111111, // 0
    0b00000110, // 1
    0b01011011, // 2
    0b01001111, // 3
    0b01100110, // 4
    0b01101101, // 5
    0b01111101, // 6
    0b00000111, // 7
    0b01111111, // 8
    0b01101111  // 9
};

typedef struct {
    uint latch_pin;
    uint clock_pin;
    uint data_pin;
    uint light_pin;
} MegaDisplay;


static void mega_display_set_brightness(MegaDisplay *display, float brightness) {
    float clamped = CLAMP(brightness, 0.0, 1.0);
    pwm_set_gpio_level(display->light_pin, (1.0 - clamped) * FULL_BRIGHTNESS);
}

static int int_pow(int base, unsigned int exp) {
    int result = 1;
    while (exp > 0) {
        if (exp & 1) result *= base;
        base *= base;
        exp >>= 1;  // divide exponent by 2
    }
    return result;
}

static void mega_display_latch(MegaDisplay *display) {
    sleep_ms(1);
    gpio_put(display->latch_pin, true);
    sleep_ms(1);
    gpio_put(display->latch_pin, false);
}

static void mega_display_shift_digit(MegaDisplay *display, uint number, uint digits) {
    gpio_put(display->clock_pin, false);

    for (uint i = digits; i > 0; i--) {

        uint digit_value = (number / int_pow(10, i-1)) % 10;

        uint8_t digit_pattern = DIGITS[digit_value];

        // Shift out the digit pattern
        for (int j = 0; j < 8; j++) {
            bool on = (digit_pattern & (1 << (7 - j))) != 0;

            sleep_ms(1);
            gpio_put(display->data_pin, on);
            gpio_put(display->clock_pin, true);
            sleep_ms(1);
            gpio_put(display->clock_pin, false);
        }
    }

}


// static void mega_display_show_number(MegaDisplay *display, uint number) {
//     gpio_put(display->clock_pin, false);

//     for (uint i = display->digits; i > 0; i--) {

//         uint digit_value = (number / int_pow(10, i-1)) % 10;

//         uint8_t digit_pattern = DIGITS[digit_value];

//         // Shift out the digit pattern
//         for (int j = 0; j < 8; j++) {
//             bool on = (digit_pattern & (1 << (7 - j))) != 0;

//             sleep_ms(1);
//             gpio_put(display->data_pin, on);
//             gpio_put(display->clock_pin, true);
//             sleep_ms(1);
//             gpio_put(display->clock_pin, false);
//         }
//     }

//     mega_display_latch(display);
// }


static void mega_display_init(MegaDisplay *display, uint latch_pin,
        uint clock_pin, uint data_pin, uint light_pin) {

    display->latch_pin = latch_pin;
    display->clock_pin = clock_pin;
    display->data_pin = data_pin;
    display->light_pin = light_pin;

    gpio_init(display->latch_pin);
    gpio_set_dir(display->latch_pin, GPIO_OUT);

    gpio_init(display->clock_pin);
    gpio_set_dir(display->clock_pin, GPIO_OUT);

    gpio_init(display->data_pin);
    gpio_set_dir(display->data_pin, GPIO_OUT);

    // PWM pin
    gpio_init(display->light_pin);
    gpio_set_dir(display->light_pin, GPIO_OUT);
    gpio_set_function(display->light_pin, GPIO_FUNC_PWM);

    uint slice_num = pwm_gpio_to_slice_num(display->light_pin);
    pwm_set_wrap(slice_num, FULL_BRIGHTNESS);  // 8-bit resolution
    pwm_set_chan_level(slice_num, pwm_gpio_to_channel(display->light_pin), 0);
    pwm_set_enabled(slice_num, true);

    mega_display_set_brightness(display, 1.0);
}


#endif // MEGA_DISPLAY_H

