#include "controller_transport.h"

#include "main.h"

static UART_HandleTypeDef s_uart2;

bool controller_transport_init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_USART2_CLK_ENABLE();

    gpio.Pin = GPIO_PIN_2 | GPIO_PIN_3;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    gpio.Alternate = GPIO_AF7_USART2;
    HAL_GPIO_Init(GPIOA, &gpio);

    s_uart2.Instance = USART2;
    s_uart2.Init.BaudRate = 115200;
    s_uart2.Init.WordLength = UART_WORDLENGTH_8B;
    s_uart2.Init.StopBits = UART_STOPBITS_1;
    s_uart2.Init.Parity = UART_PARITY_NONE;
    s_uart2.Init.Mode = UART_MODE_TX_RX;
    s_uart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    s_uart2.Init.OverSampling = UART_OVERSAMPLING_16;
    s_uart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
    s_uart2.Init.ClockPrescaler = UART_PRESCALER_DIV1;

    if (HAL_UART_Init(&s_uart2) != HAL_OK) {
        return false;
    }

    return true;
}

bool controller_transport_read_byte(uint8_t *byte, uint32_t timeout_ms)
{
    if (byte == NULL) {
        return false;
    }

    return HAL_UART_Receive(&s_uart2, byte, 1u, timeout_ms) == HAL_OK;
}

bool controller_transport_write(const uint8_t *data, size_t length, uint32_t timeout_ms)
{
    if ((data == NULL) || (length == 0u) || (length > UINT16_MAX)) {
        return false;
    }

    return HAL_UART_Transmit(&s_uart2, (uint8_t *)data, (uint16_t)length, timeout_ms) == HAL_OK;
}
