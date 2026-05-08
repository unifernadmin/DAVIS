#ifndef ALTFUNC_DRIVER_H
#define ALTFUNC_DRIVER_H

#include "gpio_driver.h"

/* ================= AFRL / AFRH STRUCTURES ================= */
typedef union {
    struct {
        volatile uint32_t AFR0 : 4;
        volatile uint32_t AFR1 : 4;
        volatile uint32_t AFR2 : 4;
        volatile uint32_t AFR3 : 4;
        volatile uint32_t AFR4 : 4;
        volatile uint32_t AFR5 : 4;
        volatile uint32_t AFR6 : 4;
        volatile uint32_t AFR7 : 4;
    } bit;
    volatile uint32_t reg;
} GPIO_AFRL_t;

typedef union {
    struct {
        volatile uint32_t AFR8  : 4;
        volatile uint32_t AFR9  : 4;
        volatile uint32_t AFR10 : 4;
        volatile uint32_t AFR11 : 4;
        volatile uint32_t AFR12 : 4;
        volatile uint32_t AFR13 : 4;
        volatile uint32_t AFR14 : 4;
        volatile uint32_t AFR15 : 4;
    } bit;
    volatile uint32_t reg;
} GPIO_AFRH_t;

/* ================= API ================= */
void AF_Set(GPIO_RegDef_t *GPIOx, uint8_t pin, uint8_t af);

#endif
