#include "line_timer.h"
#include "webserver.h"

#define ARRAY_LEN(x) (sizeof(x) / sizeof((x)[0]))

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
    for (uint i = 0; i < ws->route_count; i++) {
        BUF_APPEND(buf, remaining, "    \"%s\"", ws->routes[i].path);
        if (i < ws->route_count - 1) BUF_APPEND(buf, remaining, ",");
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
