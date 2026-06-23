/**
 * @file ring_buffer.c
 */
#include "ring_buffer.h"

static bool is_pow2(uint16_t v)
{
    return v && ((v & (v - 1U)) == 0U);
}

bool ring_buffer_init(ring_buffer_t *rb, uint8_t *backing, uint16_t capacity_pow2)
{
    if (!rb || !backing || !is_pow2(capacity_pow2)) {
        return false;
    }
    rb->buf  = backing;
    rb->mask = (uint16_t)(capacity_pow2 - 1U);
    rb->head = 0;
    rb->tail = 0;
    return true;
}

bool ring_buffer_push(ring_buffer_t *rb, uint8_t byte)
{
    uint16_t next = (uint16_t)((rb->head + 1U) & rb->mask);
    if (next == rb->tail) {
        return false;            /* 满 */
    }
    rb->buf[rb->head] = byte;
    rb->head = next;
    return true;
}

bool ring_buffer_pop(ring_buffer_t *rb, uint8_t *byte)
{
    if (rb->head == rb->tail) {
        return false;            /* 空 */
    }
    *byte = rb->buf[rb->tail];
    rb->tail = (uint16_t)((rb->tail + 1U) & rb->mask);
    return true;
}

size_t ring_buffer_size(const ring_buffer_t *rb)
{
    return (size_t)((rb->head - rb->tail) & rb->mask);
}

void ring_buffer_reset(ring_buffer_t *rb)
{
    rb->head = 0;
    rb->tail = 0;
}
