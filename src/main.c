// Blink the on-board LED on the PICO

#include <stdio.h>
#include <pico/stdlib.h>
#include <hardware/pwm.h>

#include "mega_display.h"
#include "communication.h"
#include "serial.h"

#include <json.h>

const uint BAUDRATE = 115200;

const uint LED_PIN = 25;

const uint LATCH_PIN = 4; // Connector Pin 4
const uint CLOCK_PIN = 9; // Connector Pin 9
const uint DATA_PIN  = 7; // Connector Pin 7
const uint LIGHT_PIN = 8; // Connector Pin 8

float HZ = 10.0;

static MegaDisplay display;
static CommChanel ch;

void setup(void) {
    stdio_init_all();

    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);

    mega_display_init(&display, LATCH_PIN, CLOCK_PIN, DATA_PIN, LIGHT_PIN);

    ch = serial_ch_init(BAUDRATE, 100);
}

int main() {
    setup();

    char buf[256];

    while (true) {
        for (uint i = 0; i < 100; i++) {
            sprintf(buf, "{\"type\":\"display\",\"value\":%u}", i);
            channel_send(&ch, buf);

            char * msg = channel_read(&ch);
            if (msg) printf("Received: %s\n", msg);


            mega_display_shift_digit(&display, i, 2);
            mega_display_latch(&display);

            gpio_put(LED_PIN, true);
            sleep_ms(1000.0/HZ / 2.0);
            gpio_put(LED_PIN, false);
            sleep_ms(1000.0/HZ / 2.0);
        }
    }
}
