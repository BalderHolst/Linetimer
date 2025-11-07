#include <stdio.h>
#include <pico/stdlib.h>
#include <pico/multicore.h>

#include "webserver.h"
#include "line_timer.h"

#define ARRAY_LEN(x) (sizeof(x) / sizeof((x)[0]))

static const uint CURTAIN_PIN = 16;
static const uint INDICATOR_LED_PIN = 17;

static LineTimer timer;
static WebServer server;

static Lap lap_buffer[KEEP_LAPS];
static char msgbuf[1024];

char * times_handler(void * arg) {
    char * buf       = msgbuf;
    size_t remaining = ARRAY_LEN(msgbuf);

    LineTimer * timer = arg;

    size_t lap_count = timer_get_laps(timer, lap_buffer, ARRAY_LEN(lap_buffer));

    int written = snprintf(buf, remaining, "{\n"
                                           "    \"current_lap\": %d,\n"
                                           "    \"laps\": [\n",
        timer->lap_count);

    buf       += written;
    remaining -= written;

    for (size_t i = 0; i < lap_count; i++) {
        written = snprintf(buf, remaining, "        { \"id\": %d, \"time_us\": %llu },\n",
            lap_buffer[i].id,
            lap_buffer[i].time_us);

        buf       += written;
        remaining -= written;

        // Remove comma on last iteration
        if (i == lap_count - 1) {
            remaining += 1;
            buf       -= 1;
            *(buf-1) = '\n';
        }
    }

    written = snprintf(buf, remaining, "    ]\n}\n");
    buf       += written;
    remaining -= written;

    return msgbuf;
}

char * reset_handler(void * arg) {
    LineTimer * timer = arg;
    timer_reset(timer);
    return "{ \"status\": \"reset\" }\n";
}

const WebRoute ROUTES[] = {
    { "/times", times_handler },
    { "/reset", reset_handler },
};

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
