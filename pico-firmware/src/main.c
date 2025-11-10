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

#define BUF_APPEND(buf, remaining, ...) \
    do { \
        int written = snprintf(buf, remaining, __VA_ARGS__); \
        buf       += written; \
        remaining -= written; \
    } while (0)

char * times_handler(WebServer * ws) {
    char * buf       = msgbuf;
    size_t remaining = ARRAY_LEN(msgbuf);

    LineTimer * timer = ws->arg;

    size_t lap_count = timer_get_laps(timer, lap_buffer, ARRAY_LEN(lap_buffer));

    BUF_APPEND(buf, remaining, "{\n");
    BUF_APPEND(buf, remaining, "    \"current_lap\": %d,\n", timer->lap_count);
    BUF_APPEND(buf, remaining, "    \"laps\": [\n");

    for (size_t i = 0; i < lap_count; i++) {
        BUF_APPEND(buf, remaining,
                "        { \"id\": %d, \"end_us\": %llu },\n",
                lap_buffer[i].id,
                lap_buffer[i].end_us);

        // Remove comma on last iteration
        if (i == lap_count - 1) {
            remaining += 1;
            buf       -= 1;
            *(buf-1) = '\n';
        }
    }

    BUF_APPEND(buf, remaining, "    ]\n}\n");

    return msgbuf;
}

char * reset_handler(WebServer * ws) {
    LineTimer * timer = ws->arg;
    timer_reset(timer);
    return "{ \"status\": \"reset\" }\n";
}

char * root_handler(WebServer * ws) {
    char * buf       = msgbuf;
    size_t remaining = ARRAY_LEN(msgbuf);

    BUF_APPEND(buf, remaining, "[\n");
    for (uint i = 0; i < server.route_count; i++) {
        BUF_APPEND(buf, remaining, "    \"%s\"", ws->routes[i].path);
        if (i < server.route_count - 1) BUF_APPEND(buf, remaining, ",");
        BUF_APPEND(buf, remaining, "\n");
    }
    BUF_APPEND(buf, remaining, "]\n");
    return msgbuf;
}

char * ping_handler(WebServer * ws) {
    (void) ws; // Unused
    return "pong!";
}

const WebRoute ROUTES[] = {
    { "/",      root_handler  },
    { "/times", times_handler },
    { "/reset", reset_handler },
    { "/ping",  ping_handler  },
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
