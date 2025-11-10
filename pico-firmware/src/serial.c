#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <pico/stdlib.h>

#include "serial.h"

#define UNUSED(x) (void)(x)

static void serial_send(void * vdev, char * msg) {
    UNUSED(vdev);
    uart_puts(UART_ID, msg);
}

static char * serial_read(void * vdev) {
    SerialChanelDev * dev = vdev;

    uint64_t last_read = time_us_64();

    for (int index = 0; index < MAX_INPUT_LEN - 1; index++) {

        // Timeout if nothing
        if (time_us_64() > last_read + dev->timeout_ms * 1000) break;

        if (!uart_is_readable(UART_ID)) continue;

        char c = uart_getc(UART_ID);
        last_read = time_us_64();

        switch (c) {
            case '\n':
            case '\r':
            case '\0':
                dev->input_buffer[index] = '\0'; // Null-terminate string
                return dev->input_buffer;
            default:
        }

        dev->input_buffer[index] = c;
    }

    return NULL;
}

CommChanel serial_ch_init(uint baud, uint timeout_ms) {

    uart_init(UART_ID, baud);

    SerialChanelDev * dev = malloc(sizeof(SerialChanelDev));

    dev->baud       = baud;
    dev->timeout_ms = timeout_ms;

    CommChanel ch = {
        .device  = dev,
        .send_fn = serial_send,
        .read_fn = serial_read,
    };

    return ch;
}
