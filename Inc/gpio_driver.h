#ifndef GPIO_DRIVER_H
#define GPIO_DRIVER_H

#include <stdint.h>

/* ---------- GPIO Base Addresses ---------- */
#define GPIOA_BASE 0x40020000
#define GPIOB_BASE 0x40020400
#define GPIOC_BASE 0x40020800
#define GPIOD_BASE 0x40020C00
#define GPIOE_BASE 0x40021000
#define GPIOF_BASE 0x40021400
#define GPIOG_BASE 0x40021800
#define GPIOH_BASE 0x40021C00
#define GPIOI_BASE 0x40022000

/* ---------- MODER Register (2 bits per pin) ---------- */
typedef union {
    struct {
        volatile uint32_t MODER0:2;  volatile uint32_t MODER1:2;
        volatile uint32_t MODER2:2;  volatile uint32_t MODER3:2;
        volatile uint32_t MODER4:2;  volatile uint32_t MODER5:2;
        volatile uint32_t MODER6:2;  volatile uint32_t MODER7:2;
        volatile uint32_t MODER8:2;  volatile uint32_t MODER9:2;
        volatile uint32_t MODER10:2; volatile uint32_t MODER11:2;
        volatile uint32_t MODER12:2; volatile uint32_t MODER13:2;
        volatile uint32_t MODER14:2; volatile uint32_t MODER15:2;
    } bit;
    volatile uint32_t reg;
} GPIO_MODER_t;

/* ---------- ODR Register (1 bit per pin) ---------- */
typedef union {
    struct {
        volatile uint32_t ODR0:1;  volatile uint32_t ODR1:1;
        volatile uint32_t ODR2:1;  volatile uint32_t ODR3:1;
        volatile uint32_t ODR4:1;  volatile uint32_t ODR5:1;
        volatile uint32_t ODR6:1;  volatile uint32_t ODR7:1;
        volatile uint32_t ODR8:1;  volatile uint32_t ODR9:1;
        volatile uint32_t ODR10:1; volatile uint32_t ODR11:1;
        volatile uint32_t ODR12:1; volatile uint32_t ODR13:1;
        volatile uint32_t ODR14:1; volatile uint32_t ODR15:1;
        volatile uint32_t RESERVED:16;
    } bit;
    volatile uint32_t reg;
} GPIO_ODR_t;

/* ---------- IDR Register (1 bit per pin) ---------- */
typedef union {
    struct {
        volatile uint32_t IDR0:1;  volatile uint32_t IDR1:1;
        volatile uint32_t IDR2:1;  volatile uint32_t IDR3:1;
        volatile uint32_t IDR4:1;  volatile uint32_t IDR5:1;
        volatile uint32_t IDR6:1;  volatile uint32_t IDR7:1;
        volatile uint32_t IDR8:1;  volatile uint32_t IDR9:1;
        volatile uint32_t IDR10:1; volatile uint32_t IDR11:1;
        volatile uint32_t IDR12:1; volatile uint32_t IDR13:1;
        volatile uint32_t IDR14:1; volatile uint32_t IDR15:1;
        volatile uint32_t RESERVED:16;
    } bit;
    volatile uint32_t reg;
} GPIO_IDR_t;

/* ---------- GPIO Register Map ---------- */
typedef struct {
    GPIO_MODER_t MODER;
    volatile uint32_t OTYPER;
    volatile uint32_t OSPEEDR;
    volatile uint32_t PUPDR;
    GPIO_IDR_t IDR;
    GPIO_ODR_t ODR;
    volatile uint32_t BSRR;
    volatile uint32_t LCKR;
    volatile uint32_t AFRL;
    volatile uint32_t AFRH;
} GPIO_RegDef_t;

/* ---------- GPIO Pointers ---------- */
#define GPIOA ((GPIO_RegDef_t*)GPIOA_BASE)
#define GPIOB ((GPIO_RegDef_t*)GPIOB_BASE)
#define GPIOC ((GPIO_RegDef_t*)GPIOC_BASE)
#define GPIOD ((GPIO_RegDef_t*)GPIOD_BASE)
#define GPIOE ((GPIO_RegDef_t*)GPIOE_BASE)
#define GPIOF ((GPIO_RegDef_t*)GPIOF_BASE)
#define GPIOG ((GPIO_RegDef_t*)GPIOG_BASE)
#define GPIOH ((GPIO_RegDef_t*)GPIOH_BASE)
#define GPIOI ((GPIO_RegDef_t*)GPIOI_BASE)

/* ---------- GPIO Mode values ---------- */
#define GPIO_INPUT  0
#define GPIO_OUTPUT 1
#define GPIO_AF     2 // Alternate Function (e.g: USART)
#define GPIO_ANALOG 3

/* ---------- GPIO API ---------- */
void GPIO_SetMode(GPIO_RegDef_t *GPIOx, uint8_t pin, uint8_t mode);
void GPIO_Write(GPIO_RegDef_t *GPIOx, uint8_t pin, uint8_t value);
uint8_t GPIO_Read(GPIO_RegDef_t *GPIOx, uint8_t pin);
void GPIO_Toggle(GPIO_RegDef_t *GPIOx, uint8_t pin);

/* ---------- PORT LEVEL APIs ---------- */
void GPIO_SetPortMode(GPIO_RegDef_t *GPIOx, uint32_t mode);
void GPIO_WritePort(GPIO_RegDef_t *GPIOx, uint32_t value);
uint32_t GPIO_ReadPort(GPIO_RegDef_t *GPIOx);

#endif
