#include "ring_buf.h"

#define RB_MASK (RB_SIZE - 1) // 511, 0x01FF, 0001 1111 1111
// Performing index & 0x01FF strips off bit 9 whenever index hits 512, wrapping it back to 0 in a single CPU clock cycle


// ----------------------- FUNCTION DEF ---------------------

// 1. initialise indices and diagnostic telemetry counters before enabling interrupts
void rb_init(ring_buf_t *rb) {
    rb->head = 0;
    rb->tail = 0;
    rb->high_water = 0;
    rb->overflow_cnt = 0;
}

// 2. PUSH data function into buffer
bool rb_push(ring_buf_t *rb, uint8_t byte) {
    uint16_t next_head = (rb->head + 1) & RB_MASK; // bitwise op > modulo for wrap around

    // case 0: we have a full buffer, overflow
    // increment overflow count to record such
    // no overwrite of data, simply returns false
    if (next_head == rb->tail) {
        rb->overflow_cnt++;
        return false;
    }

    // case 1: no overflow, write
    rb->buffer[rb->head] = byte; // add data
    rb->head = next_head; // increment to next slot in c.buffer

    // update the current highest number of bytes in c. buffer
    uint16_t count = rb_count(rb);
    if (count > rb->high_water) {
        rb->high_water = count;
    }

    return true;
}

// 3. POP data out of buffer function.
bool rb_pop(ring_buf_t *rb, uint8_t *byte) {
    // case 0: no data in c. buffer
    if (rb->head == rb->tail) {
        return false;
    }

    // case 1: c. buffer !empty; pop
    *byte = rb->buffer[rb->tail]; // store data value before moving on
    rb->tail = (rb->tail + 1) & RB_MASK; // advance tail, since we popped.
    return true;
}

// measure current unread bytes and records peak fullness
// stress test usage: how close buffer gets to overflow
uint16_t rb_count(const ring_buf_t *rb) {
    return (rb->head - rb->tail) & RB_MASK;
}


// convert [high_water] into a % int. 
// watermark % = [high_water *100/(RB_SIZE-1)]
// [RB_SIZE - 1] is max capacity of buffer
// 1 slot kept empty to distinguish full from empty
uint8_t rb_watermark_pct(const ring_buf_t *rb) {
    return (uint8_t)(((uint32_t)rb->high_water * 100U) / (RB_SIZE - 1));
}
