#include "spi_driver.h"


void SPI_Init(SPI_RegDef_t *SPIx, SPI_Mode_t mode, SPI_Baudrate_t baud)
{
    SPIx->CR1.SPE = 0;

    SPIx->CR1.MSTR = 1;
    SPIx->CR1.SSM  = 1;
    SPIx->CR1.SSI  = 1;
    SPIx->CR1.BR   = baud;
    SPIx->CR1.DFF  = 0;
    SPIx->CR1.LSBFIRST = 0;
    SPIx->CR1.BIDIMODE = 0;
    SPIx->CR1.RXONLY   = 0;

    switch (mode)
    {
        case SPI_MODE_0: SPIx->CR1.CPOL=0; SPIx->CR1.CPHA=0; break;
        case SPI_MODE_1: SPIx->CR1.CPOL=0; SPIx->CR1.CPHA=1; break;
        case SPI_MODE_2: SPIx->CR1.CPOL=1; SPIx->CR1.CPHA=0; break;
        case SPI_MODE_3: SPIx->CR1.CPOL=1; SPIx->CR1.CPHA=1; break;
    }

    SPIx->CR1.SPE = 1;
}

/* ---------- BLOCKING ---------- */
uint8_t SPI_Transfer(SPI_RegDef_t *SPIx, uint8_t data)
{
    /* Wait until TX buffer empty */
    while (!(SPIx->SR & (1 << 1))); // TXE

    *((volatile uint8_t *)&SPIx->DR) = data;

    /* Wait until RX buffer not empty */
    while (!(SPIx->SR & (1 << 0))); // RXNE

    uint8_t rx = *((volatile uint8_t *)&SPIx->DR);

    /* Wait until SPI not busy */
    while (SPIx->SR & (1 << 7)); // BSY

    /* Clear OVR if set */
    if (SPIx->SR & (1 << 6))  // OVR
    {
        (void)SPIx->DR;
        (void)SPIx->SR;
    }

    return rx;
}



