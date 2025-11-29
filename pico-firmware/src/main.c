#include <pico/stdlib.h>
#include <pico/multicore.h>

#include "mega_display.h"
#include "webserver.h"
#include "webhandlers.h"
#include "line_timer.h"

#define ARRAY_LEN(x) (sizeof(x) / sizeof((x)[0]))

const uint LATCH_PIN = 10; // Connector Pin 4
const uint LIGHT_PIN = 11; // Connector Pin 8
const uint DATA_PIN  = 12; // Connector Pin 7
const uint CLOCK_PIN = 13; // Connector Pin 9

static const uint CURTAIN_PINS[] = {2, 3, 4};
static const uint INDICATOR_LED_PIN = 9;

static MegaDisplay display;
static LineTimer timer;
static WebServer server;

void update_clock(uint i) {
    mega_display_shift_number(&display, i, 2);
    mega_display_latch(&display);
}

void core1(void) {
    timer_setup(&timer, (uint*)CURTAIN_PINS, ARRAY_LEN(CURTAIN_PINS), INDICATOR_LED_PIN);

    while (true) {
        timer_task(&timer);
        sleep_us(500);
    }
}

void set_display(uint secs, uint centis) {
    mega_display_shift_number(&display, secs, 2);
    mega_display_shift_number(&display, centis, 2);
    mega_display_latch(&display);
}

void update_display(void) {
    static uint64_t last_time_us = 0;
    static uint64_t prev_end_us = 0;

    if (timer.lap_count == 0) {
        set_display(0, 0);
        mega_display_latch(&display);
        return;
    }

    Lap last_lap;
    bool first_lap = !timer_get_last_lap(&timer, &last_lap);

    uint64_t time_us;

    if (first_lap) {
        time_us = time_us_64() - timer.start_time;
    } else {

        // Get the difference in ending times in microseconds
        time_us = last_lap.end_us - prev_end_us;

        // Don't do anything if we are still on the same lap
        if (time_us == 0) return;

        // Save the lap end time for next calls
        prev_end_us = last_lap.end_us;
    }

    // Convert the microseconds into seconds and deci-seconds for display
    uint secs  = time_us / 1000000;
    uint decis = time_us / 10000;

    set_display(secs, decis);
    mega_display_latch(&display);

    last_time_us = time_us;
}

int main(void) {
    stdio_init_all();

    multicore_launch_core1(core1);

    sleep_ms(1000);

    // webserver_start(&server, (WebRoute*) ROUTES, ARRAY_LEN(ROUTES), &timer);
    mega_display_init(&display, LATCH_PIN, CLOCK_PIN, DATA_PIN, LIGHT_PIN, MSB_FIRST);
    mega_display_set_brightness(&display, 1.0);

    while (true) {
        update_display();
        sleep_ms(20);
    }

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
