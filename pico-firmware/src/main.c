#include <pico/stdlib.h>
#include <pico/multicore.h>

#include "webserver.h"
#include "webhandlers.h"
#include "line_timer.h"

static const uint CURTAIN_PIN = 16;
static const uint INDICATOR_LED_PIN = 17;

static LineTimer timer;
static WebServer server;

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

    while (true) {
        webserver_poll();
        sleep_ms(1);
    }


    // Lap laps[3] = {0};

    // while (true) {
    //     sleep_ms(1000);
    //     size_t got = timer_get_laps(&timer, laps, 3);

    //     printf("\nGetting laps:\n");
    //     for (size_t i = 0; i < got; i++) {
    //         printf("    Lap %u: %.2f s\n", laps[i].id, 1e-6 * laps[i].time_us);
    //     }
    // }
}
