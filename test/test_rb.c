#include <stdio.h>
#include <assert.h> // allows us to use assert(condition) for testing
#include "ring_buf.h"

int main(void) {
    ring_buf_t rb;
    uint8_t val = 0;

    // 1. Test initialization
    rb_init(&rb);
    assert(rb_count(&rb) == 0);
    assert(rb_pop(&rb, &val) == false);  // Empty pop must fail safely

    // 2. Test fill to capacity (RB_SIZE - 1 = 511 usable slots)
    for (uint16_t i = 0; i < RB_SIZE - 1; i++) {
        assert(rb_push(&rb, (uint8_t)(i & 0xFF)) == true);
    }
    assert(rb_count(&rb) == 511);
    assert(rb_watermark_pct(&rb) == 100);

    // 3. Test overflow protection (512th byte must be rejected)
    assert(rb_push(&rb, 0xAA) == false);
    assert(rb.overflow_cnt == 1);

    // 4. Test wrap-around behavior
    // Pop 100 bytes so tail moves to index 100, then push 100 more so head wraps past 511 -> 0
    for (int i = 0; i < 100; i++) {
        assert(rb_pop(&rb, &val) == true);
        assert(val == (uint8_t)(i & 0xFF));
    }
    for (int i = 0; i < 100; i++) {
        assert(rb_push(&rb, 0x55) == true);
    }
    assert(rb_count(&rb) == 511);
    assert(rb.overflow_cnt == 1);  // No new overflows

    printf("ALL RING BUFFER TESTS PASSED! High water: %u (%u%%)\n",
           rb.high_water, rb_watermark_pct(&rb));
    return 0;
}
