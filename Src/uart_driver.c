#include "uart_driver.h"

#define USART_RX_BUFFER_SIZE 32

/* -------------------------------------------------
 * Static receive buffer (filled by ISR)
 * Only ONE UART assumed active (as you said)
 * ------------------------------------------------- */
static volatile char rx_buffer[USART_RX_BUFFER_SIZE];
static volatile uint8_t rx_index = 0;
static volatile uint8_t rx_done  = 0;

/* -------------------------------------------------
 * Set baud rate
 * ------------------------------------------------- */
static void USART_SetBaudrate(USART_RegDef_t *USARTx, uint32_t baudrate)
{
    uint32_t pclk = 16000000;   // Peripheral clock
    USARTx->BRR = (pclk / baudrate);
}

/* -------------------------------------------------
 * Initialize USART
 * ------------------------------------------------- */
void USART_Init(USART_RegDef_t *USARTx, uint32_t baudrate)
{
    /* Configure baud rate */
    USART_SetBaudrate(USARTx, baudrate);

    /* Enable transmitter */
    USARTx->CR1 |= (1 << 3);   // TE

    /* Enable receiver */
    USARTx->CR1 |= (1 << 2);   // RE

    /* Enable RX interrupt */
    USARTx->CR1 |= (1 << 5);   // RXNEIE

    /* Enable USART peripheral */
    USARTx->CR1 |= (1 << 13);  // UE
}

/* -------------------------------------------------
 * Send one character (blocking – OK for TX)
 * ------------------------------------------------- */
void USART_SendChar(USART_RegDef_t *USARTx, char ch)
{
    /* Wait until transmit buffer empty */
    while (!(USARTx->SR & (1 << 7)));   // TXE

    /* Send character */
    USARTx->DR = ch;
}

/* -------------------------------------------------
 * Send string
 * ------------------------------------------------- */
void USART_SendString(USART_RegDef_t *USARTx, char *str)
{
    while (*str)
    {
        USART_SendChar(USARTx, *str);
        str++;
    }
}

/* -------------------------------------------------
 * Receive single character (NON-BLOCKING)
 * Returns 0 if no data
 * ------------------------------------------------- */
char USART_ReceiveChar(USART_RegDef_t *USARTx)
{
    (void)USARTx;   // USARTx not needed (ISR fills buffer)

    if (rx_index > 0)
    {
        char ch = rx_buffer[0];

        /* Shift buffer left */
        for (uint8_t i = 1; i < rx_index; i++)
            rx_buffer[i - 1] = rx_buffer[i];

        rx_index--;
        return ch;
    }

    return 0;
}

/* -------------------------------------------------
 * Receive string (NON-BLOCKING)
 * Returns 1 when full string received
 * ------------------------------------------------- */
uint8_t USART_ReceiveString(USART_RegDef_t *USARTx, char *buffer)
{
    (void)USARTx;   // USARTx handled by ISR

    if (rx_done)
    {
        /* Copy received string */
        for (uint8_t i = 0; i < rx_index; i++)
            buffer[i] = rx_buffer[i];

        buffer[rx_index] = '\0';

        /* Reset state */
        rx_index = 0;
        rx_done  = 0;

        return 1;   // string ready
    }

    return 0;       // still receiving
}

void USART2_IRQHandler(void)
{
    /* Check RXNE flag */
    if (USART2->SR & (1 << 5))
    {
        char ch = (char)USART2->DR;

        /* Store character */
        if (rx_index < (USART_RX_BUFFER_SIZE - 1))
        {
            rx_buffer[rx_index++] = ch;
        }

        /* End of string */
        if (ch == '\n' || ch == '\r')
        {
            rx_done = 1;
        }
    }
}
