#include "exti_driver.h"


void EXTI_Config(GPIO_RegDef_t *GPIOx, uint8_t pin, uint8_t trigger)
{
    uint8_t port_code;
    uint8_t reg_index;
    uint8_t bit_pos;

    /* Get GPIO port code (used by EXTICR) */
    if (GPIOx == GPIOA)      port_code = 0;
    else if (GPIOx == GPIOB) port_code = 1;
    else if (GPIOx == GPIOC) port_code = 2;
    else if (GPIOx == GPIOD) port_code = 3;
    else if (GPIOx == GPIOE) port_code = 4;
    else if (GPIOx == GPIOF) port_code = 5;
    else if (GPIOx == GPIOG) port_code = 6;
    else if (GPIOx == GPIOH) port_code = 7;
    else if (GPIOx == GPIOI) port_code = 8;

    /* Select EXTICR register and bit position */
    reg_index = pin / 4;          // EXTICR[0..3]
    bit_pos   = (pin % 4) * 4;    // 4 bits per EXTI line

    /* Map GPIO port to EXTI line */
    SYSCFG->EXTICR[reg_index] &= ~(0xF << bit_pos);
    SYSCFG->EXTICR[reg_index] |=  (port_code << bit_pos);

    /* Configure trigger edge */
    EXTI->RTSR &= ~(1 << pin);
    EXTI->FTSR &= ~(1 << pin);

    if (trigger == EXTI_RISING_EDGE)
        EXTI->RTSR |= (1 << pin);
    else if (trigger == EXTI_FALLING_EDGE)
        EXTI->FTSR |= (1 << pin);
    else
    {
        EXTI->RTSR |= (1 << pin);
        EXTI->FTSR |= (1 << pin);
    }

    /* Enable EXTI interrupt */
    EXTI->IMR |= (1 << pin);
}

/* Clear EXTI pending flag */
void EXTI_ClearPending(uint8_t pin)
{
    EXTI->PR = (1 << pin);   // write 1 to clear
}

/* Generate software interrupt on EXTI line */
void EXTI_SoftwareTrigger(uint8_t pin)
{
    EXTI->SWIER |= (1 << pin);   // fake EXTI interrupt
}
