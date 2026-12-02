#include "stm32c0xx_hal.h"
#include "ring_buf.h"
#include <string.h>
#include <stdio.h>


// -------------------------- Global HAL handle for USART2, rb, 1bv ---------------------

// this is where HAL writes each arriving byte before firing our callback
UART_HandleTypeDef huart2;
ring_buf_t rx_rb; // receiving c. buffer (data in)
uint8_t rx_byte;  // 1-byte DMA/ISR landing spot for HAL UART interrupt

// -------------------------- FUNCTIONS ----------------------
void SystemClock_Config(void);
static void MX_USART2_UART_Init(void);

int main(void) {

    HAL_Init(); // initialize HAL (set up 1ms systick, flash prefetch)
    SystemClock_Config(); // configure CPU clock (HSI)
    MX_USART2_UART_Init(); // config PA2/PA3 and USART2 at 115200 baud (port A, pins 2,3) [TX, RX]

    rb_init(&rx_rb); // initialise ring buffer instance before enabling rx interrupts

    // send blocking boot banner over UART
    const char *msg = "STM32 Telemetry Engine Ready!\r\n";
    HAL_UART_Transmit(&huart2, (uint8_t *)msg, strlen(msg), 100);

    // arm non-blocking 1-byte RX interrupt - tell us when 1 byte arrives
    HAL_UART_Receive_IT(&huart2, &rx_byte, 1);

        uint8_t popped;
    char line_buf[64];
    uint8_t line_idx = 0;

    while (1) {
        if (rb_pop(&rx_rb, &popped)) {
            // 1. Echo each keystroke so you can see what you're typing
            HAL_UART_Transmit(&huart2, &popped, 1, 10);

            // 2. When Enter is pressed, print a full confirmation line
            if (popped == '\r' || popped == '\n') {
                if (line_idx > 0) {
                    line_buf[line_idx] = '\0';  // Null-terminate C string
                    char reply[96];
                    int len = snprintf(reply, sizeof(reply), "\r\n[STM32 ACK]: %s\r\n", line_buf);
                    HAL_UART_Transmit(&huart2, (uint8_t *)reply, len, 100);
                    line_idx = 0;  // Reset for next line
                }
            } else if (line_idx < sizeof(line_buf) - 1) {
                line_buf[line_idx++] = (char)popped;
            }
        }
    }

}

// producer ISR callback: runs when 1 byte arrives on USART2
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == USART2) {
        rb_push(&rx_rb, rx_byte);
        HAL_UART_Receive_IT(&huart2, &rx_byte, 1);  // re-arm immediately
    }
}

// Hardware interrupt vector for USART2
void USART2_IRQHandler(void) {
    HAL_UART_IRQHandler(&huart2);
}

// Required by HAL_Init() for 1ms SysTick
void SysTick_Handler(void) {
    HAL_IncTick();
}

static void MX_USART2_UART_Init(void) {
    __HAL_RCC_USART2_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();

    // PA2 -> USART2_TX, PA3 -> USART2_RX (AF1 on STM32C0)
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = GPIO_PIN_2 | GPIO_PIN_3;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = GPIO_AF1_USART2;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    huart2.Instance = USART2;
    huart2.Init.BaudRate = 115200;
    huart2.Init.WordLength = UART_WORDLENGTH_8B;
    huart2.Init.StopBits = UART_STOPBITS_1;
    huart2.Init.Parity = UART_PARITY_NONE;
    huart2.Init.Mode = UART_MODE_TX_RX;
    huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;
    HAL_UART_Init(&huart2);

    HAL_NVIC_SetPriority(USART2_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(USART2_IRQn);
}

void SystemClock_Config(void) {
   SystemCoreClockUpdate();
}