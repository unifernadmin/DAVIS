#include "i2c_driver.h"
#include "gpio_driver.h"

/* ---------------- Single handle ---------------- */
I2C_Handle_t I2C1Handle;

/* ---------------- Bus Owner Flag ---------------- */
volatile uint8_t I2C_BusBusy = 0;

/* ---------------- Init ---------------- */
void I2C_Init(I2C_RegDef_t *pI2Cx)
{
    GPIOB->OTYPER   |= (1 << 6) | (1 << 7);
    GPIOB->OSPEEDR  |= (3 << (6 * 2)) | (3 << (7 * 2));

    pI2Cx->CR1 &= ~(1 << 0);     // Disable I2C
    pI2Cx->CR2  = 16;            // PCLK1 = 16MHz
    pI2Cx->CCR  = 80;            // 100kHz
    pI2Cx->TRISE = 17;
    pI2Cx->CR1 |= (1 << 10);     // ACK enable
    pI2Cx->CR1 |= (1 << 0);      // Enable I2C

    I2C1Handle.pI2Cx = pI2Cx;
    I2C1Handle.State = I2C_STATE_IDLE;
    I2C1Handle.Count = 0;
    I2C1Handle.Len   = 0;
}

/* ---------------- TX IT ---------------- */
void I2C_MasterTransmit_IT(I2C_Handle_t *h, uint8_t addr, uint8_t *buf, uint32_t len)
{
    if (h->State != I2C_STATE_IDLE) return;

    h->SlaveAddr = addr;
    h->pBuf = buf;
    h->Len = len;
    h->Count = 0;
    h->State = I2C_STATE_BUSY_TX;

    h->pI2Cx->CR2 |= (1 << 9);    // ITBUFEN
    h->pI2Cx->CR2 |= (1 << 10);   // ITEVTEN

    h->pI2Cx->CR1 |= (1 << 8);    // START
}

/* ---------------- RX IT ---------------- */
void I2C_MasterReceive_IT(I2C_Handle_t *h, uint8_t addr, uint8_t *buf, uint32_t len)
{
    if (h->State != I2C_STATE_IDLE) return;

    h->SlaveAddr = addr;
    h->pBuf = buf;
    h->Len = len;
    h->Count = 0;
    h->State = I2C_STATE_BUSY_RX;

    h->pI2Cx->CR2 |= (1 << 9);    // ITBUFEN
    h->pI2Cx->CR2 |= (1 << 10);   // ITEVTEN

    h->pI2Cx->CR1 |= (1 << 8);    // START
}

/* ---------------- EV handler ---------------- */
/* ---------------- I2C EV Handler ---------------- */
void I2C_EV_IRQHandler_Handle(I2C_Handle_t *h)
{
    uint32_t sr1 = h->pI2Cx->SR1;

    /* -------- START detected -------- */
    if (sr1 & (1 << 0))   // SB
    {
        if (h->State == I2C_STATE_BUSY_TX)
            h->pI2Cx->DR = (h->SlaveAddr << 1);        // Write
        else if (h->State == I2C_STATE_BUSY_RX)
            h->pI2Cx->DR = (h->SlaveAddr << 1) | 1;    // Read
    }

    /* -------- ADDR detected -------- */
    if (sr1 & (1 << 1))   // ADDR
    {
        if (h->State == I2C_STATE_BUSY_RX)
        {
            if (h->Len == 1)
                h->pI2Cx->CR1 &= ~(1 << 10);  // ACK disable for single byte
            else
                h->pI2Cx->CR1 |= (1 << 10);   // ACK enable
        }
        (void)h->pI2Cx->SR1;
        (void)h->pI2Cx->SR2;   // Clear ADDR flag
    }

    /* -------- TXE (Transmit Data Register Empty) -------- */
    if ((sr1 & (1 << 7)) && h->State == I2C_STATE_BUSY_TX)
    {
        if (h->Count < h->Len)
        {
            h->pI2Cx->DR = h->pBuf[h->Count++];  // Send next byte
        }
        else
        {
            // TX complete → generate STOP and mark done
            h->pI2Cx->CR1 |= (1 << 9);  // STOP generation
            h->State = I2C_STATE_DONE;
        }
    }

    /* -------- RXNE (Receive Data Register Not Empty) -------- */
    if ((sr1 & (1 << 6)) && h->State == I2C_STATE_BUSY_RX)
    {
        uint8_t data = h->pI2Cx->DR;       // Read data
        h->pBuf[h->Count++] = data;

        if (h->Count == h->Len - 1)
        {
            h->pI2Cx->CR1 &= ~(1 << 10); // Disable ACK for last byte
            h->pI2Cx->CR1 |= (1 << 9);   // Generate STOP
        }

        if (h->Count >= h->Len)
        {
            h->State = I2C_STATE_DONE;    // RX complete
            h->pI2Cx->CR1 |= (1 << 10);   // Restore ACK
        }
    }
}

/* =====================================================
   BLOCKING MASTER TRANSMIT
   ===================================================== */
void I2C_MasterTransmit_Blocking(I2C_RegDef_t *pI2Cx,
                                 uint8_t slaveAddr,
                                 uint8_t *buf,
                                 uint32_t len)
{
    while (I2C_BusBusy);     // wait if IT is using bus
    I2C_BusBusy = 1;

    /* START */
    pI2Cx->CR1 |= (1 << 8);
    while (!(pI2Cx->SR1 & (1 << 0)));

    /* Address + Write */
    pI2Cx->DR = slaveAddr << 1;
    while (!(pI2Cx->SR1 & (1 << 1)));
    (void)pI2Cx->SR1;
    (void)pI2Cx->SR2;

    /* Send data */
    for (uint32_t i = 0; i < len; i++)
    {
        while (!(pI2Cx->SR1 & (1 << 7)));
        pI2Cx->DR = buf[i];
    }

    while (!(pI2Cx->SR1 & (1 << 7)));
    pI2Cx->CR1 |= (1 << 9);   // STOP

    I2C_BusBusy = 0;
}

/* =====================================================
   BLOCKING MASTER RECEIVE
   ===================================================== */
void I2C_MasterReceive_Blocking(I2C_RegDef_t *pI2Cx,
                                uint8_t slaveAddr,
                                uint8_t *buf,
                                uint32_t len)
{
    while (I2C_BusBusy);
    I2C_BusBusy = 1;

    pI2Cx->CR1 |= (1 << 10);  // ACK enable

    /* START */
    pI2Cx->CR1 |= (1 << 8);
    while (!(pI2Cx->SR1 & (1 << 0)));

    /* Address + Read */
    pI2Cx->DR = (slaveAddr << 1) | 1;
    while (!(pI2Cx->SR1 & (1 << 1)));
    (void)pI2Cx->SR1;
    (void)pI2Cx->SR2;

    for (uint32_t i = 0; i < len; i++)
    {
        if (i == (len - 1))
        {
            pI2Cx->CR1 &= ~(1 << 10);  // NACK
            pI2Cx->CR1 |= (1 << 9);    // STOP
        }

        while (!(pI2Cx->SR1 & (1 << 6)));
        buf[i] = pI2Cx->DR;
    }

    pI2Cx->CR1 |= (1 << 10);  // restore ACK
    I2C_BusBusy = 0;
}


/* ---------------- ISR ---------------- */
void I2C1_EV_IRQHandler(void)
{
    I2C_EV_IRQHandler_Handle(&I2C1Handle);
}
