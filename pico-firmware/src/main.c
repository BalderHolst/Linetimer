#include <hardware/gpio.h>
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

const uint BUTTON_PIN = 8;

const uint CURTAIN_PINS[] = {2, 3, 4};
const uint INDICATOR_LED_PIN = 9;

const uint DISPLAY_UPDATE_HZ = 50;

const uint DISPLAY_UPDATE_DELAY_US = 1000 * 1000 / DISPLAY_UPDATE_HZ;

const uint SHOW_LAP_TIME_MS = 5000;

static MegaDisplay display;
static LineTimer timer;
static WebServer server;

void core1(void) {
    while (true) {
        timer_task(&timer);
        sleep_us(500);
    }
}

void set_display_all(char pattern) {
    mega_display_shift_pattern(&display, pattern);
    mega_display_shift_pattern(&display, pattern);
    mega_display_shift_pattern(&display, pattern);
    mega_display_shift_pattern(&display, pattern);
    mega_display_latch(&display);
}

void set_display(uint secs, uint centis) {
    mega_display_shift_number(&display, secs, 2);
    mega_display_shift_number(&display, centis, 2);
    mega_display_latch(&display);
}

void update_display(void) {
    static uint64_t prev_end_us;

    if (timer.lap_count == 0) {
        set_display(0, 0);
        mega_display_latch(&display);
        return;
    }

    Lap last_lap;
    bool first_lap = !timer_get_last_lap(&timer, &last_lap);

    // The time to show on the display in microseconds
    uint64_t show_time_us;

    if (first_lap) {
        prev_end_us = 0;
        show_time_us = time_us_64() - timer.start_time;
    } else {

        uint64_t current_lap_ms = (time_us_64() - timer.start_time - last_lap.end_us) / 1000;

        if (current_lap_ms < SHOW_LAP_TIME_MS) {

            if (last_lap.end_us == prev_end_us) return;

            // Get the difference in ending times in microseconds
            show_time_us = last_lap.end_us - prev_end_us;

            // Save the lap end time for next calls
            prev_end_us = last_lap.end_us;

        } else {
            // Show time for the current lap
            show_time_us = current_lap_ms * 1000;
        }

    }

    // Convert the microseconds into seconds and deci-seconds for display
    uint secs  = show_time_us / 1000000;
    uint decis = show_time_us / 10000;

    set_display(secs, decis);
    mega_display_latch(&display);
}

static void wait_for_break_sensor(void) {
    bool state = false;
    while (timer_get_state(&timer)) {
        uint8_t pat = state ? DASH_PATTERN : 0;
        set_display_all(pat);
        state = !state;
        sleep_ms(500);
    }
}

int main(void) {
    stdio_init_all();

    webserver_start(&server, (WebRoute*) ROUTES, ARRAY_LEN(ROUTES), &timer);
    mega_display_init(&display, LATCH_PIN, CLOCK_PIN, DATA_PIN, LIGHT_PIN, MSB_FIRST);
    mega_display_set_brightness(&display, 1.0);

    set_display_all(0);

    timer_setup(&timer, (uint*)CURTAIN_PINS, ARRAY_LEN(CURTAIN_PINS), INDICATOR_LED_PIN, BUTTON_PIN);

    wait_for_break_sensor();

    multicore_launch_core1(core1);

    sleep_ms(500);

    while (true) {
        uint32_t start = time_us_32();
        webserver_poll();
        update_display();
        uint32_t duration_us = time_us_32() - start;

        if (duration_us < DISPLAY_UPDATE_DELAY_US) {
            uint32_t diff_us = DISPLAY_UPDATE_DELAY_US - duration_us;
            sleep_us(diff_us);
        } else {
            printf("WARNING: Could not finish poll in %d us\n", DISPLAY_UPDATE_DELAY_US);
        }
    }
}
