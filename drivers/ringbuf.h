#pragma once

#include <stdint.h>
#include <stdbool.h>

#define RB_SIZE 256

typedef struct
{
    uint8_t buf[RB_SIZE];
    volatile uint16_t head;
    volatile uint16_t tail;
} ringbuf_t;


static inline bool rb_put(ringbuf_t *rb, uint8_t b)
{
    uint16_t next = (rb->head + 1) & (RB_SIZE - 1); // advance head modulo 256
    if (next == rb->tail)
        return false;
    rb->buf[rb->head] = b;
    __asm volatile("" ::: "memory"); // prevent compiler from reordering instructions
    rb->head = next;
    return true;
}

static inline bool rb_get(ringbuf_t *rb, uint8_t *b)
{
    if (rb->head == rb->tail)
        return false; // empty
    *b = rb->buf[rb->tail];
    __asm volatile("" ::: "memory"); // prevent compiler from reordering instructions
    rb->tail = (rb->tail + 1) & (RB_SIZE - 1);
    return true;
}

