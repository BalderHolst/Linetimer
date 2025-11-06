#ifndef SERIAL_H
#define SERIAL_H

#include <pico/stdlib.h>
#include "communication.h"

#define MAX_INPUT_LEN     200
#define UART_ID           uart0

typedef struct {
    uint baud;
    uint timeout_ms;
    char input_buffer[MAX_INPUT_LEN];
} SerialChanelDev;

CommChanel serial_ch_init(uint baud, uint timeout_ms);

#endif // SERIAL_H
