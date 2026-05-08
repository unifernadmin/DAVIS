#ifndef EXTI_DRIVER_H
#define EXTI_DRIVER_H

#include <stdint.h>
#include "gpio_driver.h"

/* ========== EXTI BASE ADDRESSES ========== */

#define EXTI_BASE      0x40013C00
#define SYSCFG_BASE    0x40013800

/* ========== EXTI REGISTER MAP ========== */

typedef struct
{
    volatile uint32_t IMR;
    volatile uint32_t EMR;
    volatile uint32_t RTSR;
    volatile uint32_t FTSR;
    volatile uint32_t SWIER;
    volatile uint32_t PR;
} EXTI_RegDef_t;

/* ========== SYSCFG REGISTER MAP ========== */

typedef struct
{
    volatile uint32_t MEMRMP;
    volatile uint32_t PMC;
    volatile uint32_t EXTICR[4];
} SYSCFG_RegDef_t;

/* ========== REGISTER POINTERS ========== */

#define EXTI    ((EXTI_RegDef_t*)EXTI_BASE)
#define SYSCFG  ((SYSCFG_RegDef_t*)SYSCFG_BASE)

/* ========== TRIGGER DEFINES ========== */

#define EXTI_RISING_EDGE   0
#define EXTI_FALLING_EDGE  1
#define EXTI_BOTH_EDGE     2

/* ========== API ========== */

void EXTI_Config(GPIO_RegDef_t *GPIOx, uint8_t pin, uint8_t trigger);
void EXTI_ClearPending(uint8_t pin);
void EXTI_SoftwareTrigger(uint8_t pin);

#endif
