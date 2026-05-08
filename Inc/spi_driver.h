#ifndef SPI_DRIVER_H
#define SPI_DRIVER_H

#include <stdint.h>

/* ---------- SPI CR1 bit-field ---------- */
typedef struct
{
    volatile uint32_t CPHA       :1;
    volatile uint32_t CPOL       :1;
    volatile uint32_t MSTR       :1;
    volatile uint32_t BR         :3;
    volatile uint32_t SPE        :1;
    volatile uint32_t LSBFIRST   :1;
    volatile uint32_t SSI        :1;
    volatile uint32_t SSM        :1;
    volatile uint32_t RXONLY     :1;
    volatile uint32_t DFF        :1;
    volatile uint32_t CRCNEXT    :1;
    volatile uint32_t CRCEN      :1;
    volatile uint32_t BIDIOE     :1;
    volatile uint32_t BIDIMODE   :1;
    volatile uint32_t RESERVED   :16;
} SPI_CR1_t;

/* ---------- SPI register map ---------- */
typedef struct
{
    SPI_CR1_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t SR;
    volatile uint32_t DR;
    volatile uint32_t CRCPR;
    volatile uint32_t RXCRCR;
    volatile uint32_t TXCRCR;
    volatile uint32_t I2SCFGR;
    volatile uint32_t I2SPR;
} SPI_RegDef_t;

/* ---------- Enums ---------- */
typedef enum { SPI_MODE_0, SPI_MODE_1, SPI_MODE_2, SPI_MODE_3 } SPI_Mode_t;
typedef enum
{
    SPI_BAUD_DIV2 = 0, SPI_BAUD_DIV4, SPI_BAUD_DIV8, SPI_BAUD_DIV16,
    SPI_BAUD_DIV32, SPI_BAUD_DIV64, SPI_BAUD_DIV128, SPI_BAUD_DIV256
} SPI_Baudrate_t;


#define SPI1 ((SPI_RegDef_t*)0x40013000)

/* ---------- APIs ---------- */
void SPI_Init(SPI_RegDef_t *SPIx, SPI_Mode_t mode, SPI_Baudrate_t baud);

/* BLOCKING (unchanged) */
uint8_t SPI_Transfer(SPI_RegDef_t *SPIx, uint8_t data);

#endif
