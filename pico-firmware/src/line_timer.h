#ifndef LINE_TIMER_H
#define LINE_TIMER_H

#include <string.h>
#include <pico/stdlib.h>

static const uint DEBOUNCE_MS = 500;
static const uint DEBOUNCE_US = 1e3 * DEBOUNCE_MS;

#define KEEP_LAPS 10

typedef struct {
    uint id;
    uint64_t end_us;
} Lap;

typedef struct {
    uint * curtain_pins;
    uint curtain_pins_count;

    uint indicator_pin;
    uint button_pin;

    uint lap_count;

    uint64_t last_time;
    uint64_t debounce_timer;
    uint64_t start_time;

    Lap    lap_times[KEEP_LAPS];
    size_t next_lap_index;
} LineTimer;

static void timer_setup(LineTimer * timer, uint * curtain_pins, uint curtain_pin_count, uint indicator_pin, uint button_pin) {

    for (uint i = 0; i < curtain_pin_count; i++) {
        uint curtain_pin = curtain_pins[i];
        gpio_init(curtain_pin);
        gpio_set_dir(curtain_pin, GPIO_IN);
    }

    gpio_init(indicator_pin);
    gpio_set_dir(indicator_pin, GPIO_OUT);

    gpio_put(indicator_pin, false);
    sleep_ms(50);
    gpio_put(indicator_pin, true);
    sleep_ms(50);
    gpio_put(indicator_pin, false);
    sleep_ms(50);
    gpio_put(indicator_pin, true);
    sleep_ms(50);
    gpio_put(indicator_pin, false);

    gpio_init(button_pin);
    gpio_set_dir(button_pin, GPIO_IN);

    *timer = (LineTimer){0};

    timer->curtain_pins       = curtain_pins;
    timer->curtain_pins_count = curtain_pin_count;
    timer->indicator_pin      = indicator_pin;
    timer->button_pin         = button_pin;
}

static void timer_reset(LineTimer * timer) {
    timer->lap_count       = 0;
    timer->debounce_timer  = 0;
    timer->next_lap_index  = 0;
    timer->start_time      = 0;
    timer->last_time       = time_us_64();
    memset(timer->lap_times, 0, sizeof(timer->lap_times));
}

static size_t timer_get_laps(LineTimer * timer, Lap * laps, size_t count) {

    // Don't return more than KEEP_LAPS
    count = MIN(count, KEEP_LAPS);

    uint completed_laps = MAX(timer->lap_count, 1) - 1;  // First lap is not completed

    // Don't return more than we have
    count = MIN(count, completed_laps);

    for (size_t i = 0; i < count; i++) {
        size_t index = (timer->next_lap_index + KEEP_LAPS - count + i) % KEEP_LAPS;
        laps[i] = timer->lap_times[index];
    }

    return count;

}

static void timer_store_lab(LineTimer * timer, Lap lap) {
    timer->lap_times[timer->next_lap_index] = lap;
    timer->next_lap_index = (timer->next_lap_index + 1) % KEEP_LAPS;
}

static bool timer_get_last_lap(LineTimer * timer, Lap * lap) {
    if (timer->lap_count <= 1) return false;

    size_t index = (timer->next_lap_index + KEEP_LAPS - 1) % KEEP_LAPS;
    *lap = timer->lap_times[index];

    return true;
}

static void timer_trigger(LineTimer * timer) {
    uint64_t end = time_us_64();

    uint lap_id = timer->lap_count;

    if (timer->start_time == 0) {
        timer->start_time = end;
    }

    timer->lap_count += 1;

    if (lap_id == 0) return;

    Lap lap = {
        .id = lap_id,
        .end_us = end - timer->start_time,
    };

    timer_store_lab(timer, lap);
}

static bool timer_get_state(LineTimer * timer) {
    bool state = false;

    for (uint i = 0; i < timer->curtain_pins_count; i++) {
        state |= !gpio_get(timer->curtain_pins[i]);
    }

    return state;
}

static void timer_task(LineTimer * timer) {
    gpio_put(timer->indicator_pin, timer->debounce_timer != 0);

    uint64_t dt = time_us_64() - timer->last_time;

    bool state = timer_get_state(timer);

    if (state) {
        if (timer->debounce_timer == 0) {
            timer_trigger(timer);
        }
        timer->debounce_timer = DEBOUNCE_US;
    }

    if (dt >= timer->debounce_timer) timer->debounce_timer = 0;
    else timer->debounce_timer -= dt;

    timer->last_time = time_us_64();

    bool reset = !gpio_get(timer->button_pin);
    if (reset) timer_reset(timer);

}

#endif // LINE_TIMER_H
