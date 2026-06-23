/**
 * @file ring_buffer.h
 * @brief 单生产者-单消费者字节环形缓冲（典型用于 ISR → Task 数据通道）。
 *
 * 该实现使用 head/tail 索引差，容量必须为 2 的幂以避免取模开销。
 */
#ifndef BMS_RING_BUFFER_H
#define BMS_RING_BUFFER_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint8_t  *buf;
    uint16_t  mask;   /* capacity - 1，capacity 必须为 2^N */
    volatile uint16_t head;
    volatile uint16_t tail;
} ring_buffer_t;

bool   ring_buffer_init(ring_buffer_t *rb, uint8_t *backing, uint16_t capacity_pow2);
bool   ring_buffer_push(ring_buffer_t *rb, uint8_t byte);
bool   ring_buffer_pop(ring_buffer_t *rb, uint8_t *byte);
size_t ring_buffer_size(const ring_buffer_t *rb);
void   ring_buffer_reset(ring_buffer_t *rb);

#ifdef __cplusplus
}
#endif

#endif /* BMS_RING_BUFFER_H */
