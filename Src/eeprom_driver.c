#include "eeprom_driver.h"
#include "i2c_driver.h"
#include "systick_driver.h"

/* =========================================================
   INTERNAL HELPERS
   ========================================================= */

/* Get device address from memory address (AT24C16 rule) */
static uint8_t EEPROM_GetDevAddr(uint16_t addr)
{
    return EEPROM_BASE_ADDR | ((addr >> 8) & 0x07);
}

/* =========================================================
   WRITE SINGLE BYTE
   ========================================================= */
void EEPROM_WriteByte(uint16_t addr, uint8_t data)
{
    uint8_t buf[2];
    uint8_t dev;

    if (addr >= EEPROM_SIZE) return;

    dev    = EEPROM_GetDevAddr(addr);
    buf[0] = addr & 0xFF;   // memory address
    buf[1] = data;

    I2C_MasterTransmit_Blocking(I2C1, dev, buf, 2);

    /* EEPROM internal write cycle */
    for (volatile uint32_t i = 0; i < 27000; i++)
        {
            __asm volatile ("nop");
        }
    //SysTick_DelayMs(5);
}

/* =========================================================
   READ SINGLE BYTE
   ========================================================= */
uint8_t EEPROM_ReadByte(uint16_t addr)
{
    uint8_t dev;
    uint8_t mem;
    uint8_t data;

    if (addr >= EEPROM_SIZE) return 0xFF;

    dev = EEPROM_GetDevAddr(addr);
    mem = addr & 0xFF;

    /* Send memory address */
    I2C_MasterTransmit_Blocking(I2C1, dev, &mem, 1);

    /* Read data */
    I2C_MasterReceive_Blocking(I2C1, dev, &data, 1);

    return data;
}

/* =========================================================
   WRITE BUFFER
   ========================================================= */
void EEPROM_WriteBuffer(uint16_t addr, uint8_t *buf, uint16_t len)
{
    for (uint16_t i = 0; i < len; i++)
    {
        EEPROM_WriteByte(addr + i, buf[i]);
    }
}

/* =========================================================
   READ BUFFER
   ========================================================= */
void EEPROM_ReadBuffer(uint16_t addr, uint8_t *buf, uint16_t len)
{
    for (uint16_t i = 0; i < len; i++)
    {
        buf[i] = EEPROM_ReadByte(addr + i);
    }
}
