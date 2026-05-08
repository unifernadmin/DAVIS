#ifndef USART_DRIVER_H
#define USART_DRIVER_H

#include <stdint.h>

/* USART register definition */
typedef struct
{
    volatile uint32_t SR;
    volatile uint32_t DR;
    volatile uint32_t BRR;
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t CR3;
    volatile uint32_t GTPR;
} USART_RegDef_t;

/* USART base addresses */
#define USART1   ((USART_RegDef_t *)0x40011000)
#define USART2   ((USART_RegDef_t *)0x40004400)
#define USART3   ((USART_RegDef_t *)0x40004800)

/* APIs */
void USART_Init(USART_RegDef_t *USARTx, uint32_t baudrate);
void USART_SendChar(USART_RegDef_t *USARTx, char ch);
void USART_SendString(USART_RegDef_t *USARTx, char *str);
char USART_ReceiveChar(USART_RegDef_t *USARTx);
uint8_t USART_ReceiveString(USART_RegDef_t *USARTx, char *buffer);
#endif
