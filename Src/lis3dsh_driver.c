#include "lis3dsh_driver.h"
#include <math.h>

static void LIS3DSH_Mode3(void)
{
    SPI1->CR1.SPE  = 0;
    SPI1->CR1.CPOL = 1;
    SPI1->CR1.CPHA = 1;
    SPI1->CR1.SPE  = 1;
}

static void LIS3DSH_Mode0(void)
{
    SPI1->CR1.SPE  = 0;
    SPI1->CR1.CPOL = 0;
    SPI1->CR1.CPHA = 0;
    SPI1->CR1.SPE  = 1;
}

static uint8_t LIS3DSH_ReadReg(uint8_t reg)
{
    uint8_t val;
    LIS3DSH_Mode3();
    LIS3DSH_CS_LOW();
    SPI_Transfer(SPI1, reg | 0x80);
    val = SPI_Transfer(SPI1, 0x00);
    LIS3DSH_CS_HIGH();
    LIS3DSH_Mode0();
    return val;
}

static void LIS3DSH_WriteReg(uint8_t reg, uint8_t data)
{
    LIS3DSH_Mode3();
    LIS3DSH_CS_LOW();
    SPI_Transfer(SPI1, reg & 0x7F);
    SPI_Transfer(SPI1, data);
    LIS3DSH_CS_HIGH();
    LIS3DSH_Mode0();
}

static void LIS3DSH_ReadXYZ(int16_t *x, int16_t *y, int16_t *z)
{
    uint8_t xl, xh, yl, yh, zl, zh;
    xl = LIS3DSH_ReadReg(0x28);
    xh = LIS3DSH_ReadReg(0x29);
    yl = LIS3DSH_ReadReg(0x2A);
    yh = LIS3DSH_ReadReg(0x2B);
    zl = LIS3DSH_ReadReg(0x2C);
    zh = LIS3DSH_ReadReg(0x2D);
    *x = (int16_t)((xh << 8) | xl);
    *y = (int16_t)((yh << 8) | yl);
    *z = (int16_t)((zh << 8) | zl);
}

void LIS3DSH_Init(void)
{
    GPIO_SetMode(GPIOE, 3, GPIO_OUTPUT);
    LIS3DSH_CS_HIGH();
    SysTick_DelayMs(10);
    LIS3DSH_WriteReg(0x20, 0x67);
    LIS3DSH_WriteReg(0x24, 0x00);
    SysTick_DelayMs(5);
}

float LIS3DSH_GetForwardTilt(void)
{
    int16_t x, y, z;
    LIS3DSH_ReadXYZ(&x, &y, &z);
    return atan2f((float)x, (float)z) * (180.0f / 3.14159f);
}

float LIS3DSH_GetSideTilt(void)
{
    int16_t x, y, z;
    LIS3DSH_ReadXYZ(&x, &y, &z);
    return atan2f((float)y, (float)z) * (180.0f / 3.14159f);
}
