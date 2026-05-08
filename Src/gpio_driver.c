#include "gpio_driver.h"

/* ---------- Set GPIO Mode ---------- */
void GPIO_SetMode(GPIO_RegDef_t *GPIOx, uint8_t pin, uint8_t mode)
{
    switch(pin)
    {
        case 0: GPIOx->MODER.bit.MODER0  = mode; break;
        case 1: GPIOx->MODER.bit.MODER1  = mode; break;
        case 2: GPIOx->MODER.bit.MODER2  = mode; break;
        case 3: GPIOx->MODER.bit.MODER3  = mode; break;
        case 4: GPIOx->MODER.bit.MODER4  = mode; break;
        case 5: GPIOx->MODER.bit.MODER5  = mode; break;
        case 6: GPIOx->MODER.bit.MODER6  = mode; break;
        case 7: GPIOx->MODER.bit.MODER7  = mode; break;
        case 8: GPIOx->MODER.bit.MODER8  = mode; break;
        case 9: GPIOx->MODER.bit.MODER9  = mode; break;
        case 10: GPIOx->MODER.bit.MODER10 = mode; break;
        case 11: GPIOx->MODER.bit.MODER11 = mode; break;
        case 12: GPIOx->MODER.bit.MODER12 = mode; break;
        case 13: GPIOx->MODER.bit.MODER13 = mode; break;
        case 14: GPIOx->MODER.bit.MODER14 = mode; break;
        case 15: GPIOx->MODER.bit.MODER15 = mode; break;
    }
}

/* ---------- Write GPIO Pin ---------- */
void GPIO_Write(GPIO_RegDef_t *GPIOx, uint8_t pin, uint8_t value)
{
    switch(pin)
    {
        case 0: GPIOx->ODR.bit.ODR0  = value; break;
        case 1: GPIOx->ODR.bit.ODR1  = value; break;
        case 2: GPIOx->ODR.bit.ODR2  = value; break;
        case 3: GPIOx->ODR.bit.ODR3  = value; break;
        case 4: GPIOx->ODR.bit.ODR4  = value; break;
        case 5: GPIOx->ODR.bit.ODR5  = value; break;
        case 6: GPIOx->ODR.bit.ODR6  = value; break;
        case 7: GPIOx->ODR.bit.ODR7  = value; break;
        case 8: GPIOx->ODR.bit.ODR8  = value; break;
        case 9: GPIOx->ODR.bit.ODR9  = value; break;
        case 10: GPIOx->ODR.bit.ODR10 = value; break;
        case 11: GPIOx->ODR.bit.ODR11 = value; break;
        case 12: GPIOx->ODR.bit.ODR12 = value; break;
        case 13: GPIOx->ODR.bit.ODR13 = value; break;
        case 14: GPIOx->ODR.bit.ODR14 = value; break;
        case 15: GPIOx->ODR.bit.ODR15 = value; break;
    }
}

/* ---------- Read GPIO Pin ---------- */
uint8_t GPIO_Read(GPIO_RegDef_t *GPIOx, uint8_t pin)
{
    switch(pin)
    {
        case 0: return GPIOx->IDR.bit.IDR0;
        case 1: return GPIOx->IDR.bit.IDR1;
        case 2: return GPIOx->IDR.bit.IDR2;
        case 3: return GPIOx->IDR.bit.IDR3;
        case 4: return GPIOx->IDR.bit.IDR4;
        case 5: return GPIOx->IDR.bit.IDR5;
        case 6: return GPIOx->IDR.bit.IDR6;
        case 7: return GPIOx->IDR.bit.IDR7;
        case 8: return GPIOx->IDR.bit.IDR8;
        case 9: return GPIOx->IDR.bit.IDR9;
        case 10: return GPIOx->IDR.bit.IDR10;
        case 11: return GPIOx->IDR.bit.IDR11;
        case 12: return GPIOx->IDR.bit.IDR12;
        case 13: return GPIOx->IDR.bit.IDR13;
        case 14: return GPIOx->IDR.bit.IDR14;
        case 15: return GPIOx->IDR.bit.IDR15;
    }
    return 0;
}

/* ---------- Toggle GPIO Pin ---------- */
void GPIO_Toggle(GPIO_RegDef_t *GPIOx, uint8_t pin)
{
    switch(pin)
    {
        case 0: GPIOx->ODR.bit.ODR0  ^= 1; break;
        case 1: GPIOx->ODR.bit.ODR1  ^= 1; break;
        case 2: GPIOx->ODR.bit.ODR2  ^= 1; break;
        case 3: GPIOx->ODR.bit.ODR3  ^= 1; break;
        case 4: GPIOx->ODR.bit.ODR4  ^= 1; break;
        case 5: GPIOx->ODR.bit.ODR5  ^= 1; break;
        case 6: GPIOx->ODR.bit.ODR6  ^= 1; break;
        case 7: GPIOx->ODR.bit.ODR7  ^= 1; break;
        case 8: GPIOx->ODR.bit.ODR8  ^= 1; break;
        case 9: GPIOx->ODR.bit.ODR9  ^= 1; break;
        case 10: GPIOx->ODR.bit.ODR10 ^= 1; break;
        case 11: GPIOx->ODR.bit.ODR11 ^= 1; break;
        case 12: GPIOx->ODR.bit.ODR12 ^= 1; break;
        case 13: GPIOx->ODR.bit.ODR13 ^= 1; break;
        case 14: GPIOx->ODR.bit.ODR14 ^= 1; break;
        case 15: GPIOx->ODR.bit.ODR15 ^= 1; break;
    }
}

/* Set mode for ALL pins at once */
void GPIO_SetPortMode(GPIO_RegDef_t *GPIOx, uint32_t mode)
{
    GPIOx->MODER.reg = mode;
}

/* Write ALL output pins at once */
void GPIO_WritePort(GPIO_RegDef_t *GPIOx, uint32_t value)
{
    GPIOx->ODR.reg = value;
}

/* Read ALL input pins at once */
uint32_t GPIO_ReadPort(GPIO_RegDef_t *GPIOx)
{
    return GPIOx->IDR.reg;
}
