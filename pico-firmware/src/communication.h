#ifndef COMM_H
#define COMM_H

typedef struct {
    void   (*send_fn)(void *, char *);
    char * (*read_fn)(void *);
    void * device;
} CommChanel;

static inline void channel_send(CommChanel * channel, char * msg) {
    (*channel->send_fn)(channel->device, msg);
}

static inline char * channel_read(CommChanel * channel) {
    return (*channel->read_fn)(channel->device);
}

#endif // COMM_H
