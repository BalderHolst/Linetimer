#include <pico/stdlib.h>
#include <pico/multicore.h>

#include "mega_display.h"
#include "webserver.h"
#include "webhandlers.h"
#include "line_timer.h"

const uint LATCH_PIN = 4; // Connector Pin 4
const uint CLOCK_PIN = 9; // Connector Pin 9
const uint DATA_PIN  = 7; // Connector Pin 7
const uint LIGHT_PIN = 8; // Connector Pin 8

static const uint CURTAIN_PIN = 16;
static const uint INDICATOR_LED_PIN = 17;

static MegaDisplay display;
static LineTimer timer;
static WebServer server;

void update_clock(uint i) {
    mega_display_shift_number(&display, i, 2);
    mega_display_latch(&display);
}

void core1(void) {
    timer_setup(&timer, CURTAIN_PIN, INDICATOR_LED_PIN);

    while (true) {
        timer_task(&timer);
        sleep_us(500);
    }
}

int main(void) {
    stdio_init_all();

    multicore_launch_core1(core1);

    sleep_ms(1000);

    webserver_start(&server, (WebRoute*) ROUTES, ARRAY_LEN(ROUTES), &timer);
    mega_display_init(&display, LATCH_PIN, CLOCK_PIN, DATA_PIN, LIGHT_PIN, MSB_FIRST);
    mega_display_set_brightness(&display, 1.0);

    while (true) {
        for (uint i = 0; i < 100; i++) {
            for (uint j = 0; j < 100; j++) {
                webserver_poll();
                sleep_ms(1);
            }
            // update_clock(i);
        }
    }
}
