#ifndef EEPROM_DRIVER_H
#define EEPROM_DRIVER_H

#include <stdint.h>

/* ================= EEPROM CONFIG ================= */
/* AT24C16 : 2KB = 2048 bytes */
#define EEPROM_SIZE        2048
#define EEPROM_BASE_ADDR   0x50

/* ================= PUBLIC API ================= */
void EEPROM_Init(void);

uint8_t EEPROM_ReadByte(uint16_t addr);
void    EEPROM_WriteByte(uint16_t addr, uint8_t data);

void EEPROM_ReadBuffer(uint16_t addr, uint8_t *buf, uint16_t len);
void EEPROM_WriteBuffer(uint16_t addr, uint8_t *buf, uint16_t len);

#endif
