#ifndef RING_BUF_H
#define RING_BUF_H

#include <stdint.h>
#include <stdbool.h>

#define RB_SIZE 512  // 512 (2^9) static bytes. Power of 2 for fast (1 cycle) bitwise wrap-around (& > % for 2^N)

// -------------------- buffer struct ----------------------
typedef struct {
    uint8_t buffer[RB_SIZE];
    volatile uint16_t head;        // Written ONLY by Producer (UART ISR)
    volatile uint16_t tail;        // Written ONLY by Consumer (main loop)
    volatile uint16_t high_water;  // Peak unread bytes seen
    volatile uint32_t overflow_cnt;
} ring_buf_t;

// volatile so compiler cant cache them in a register across iterations of while(1) in main

// -------------------- function declaration ----------------
void rb_init(ring_buf_t *rb);
bool rb_push(ring_buf_t *rb, uint8_t byte);
bool rb_pop(ring_buf_t *rb, uint8_t *byte);
uint16_t rb_count(const ring_buf_t *rb);
uint8_t rb_watermark_pct(const ring_buf_t *rb);

#endif
