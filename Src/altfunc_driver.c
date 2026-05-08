/******************************************************************************
 * @file    altfunc_driver.c
 * @brief   Alternate Function Driver for STM32F407 GPIO
 * @note    **WARNING**: This driver allows configuration of GPIO pins for
 *          alternate functions (AF0–AF15). Not every pin supports every AF.
 *          You MUST consult the STM32F407 datasheet to verify which alternate
 *          functions are available for the specific pin before using this driver.
 *
 *          Using the wrong AF on a pin may lead to unexpected behavior. (pg.no:63)
 *
 * @author  Mohamed Fasil
 *****************************************************************************/

#include "altfunc_driver.h"

/* ================= AF_SET =================*/

void AF_Set(GPIO_RegDef_t *GPIOx, uint8_t pin, uint8_t af)
{
    GPIO_AFRL_t *afrl = (GPIO_AFRL_t*)&GPIOx->AFRL;
    GPIO_AFRH_t *afrh = (GPIO_AFRH_t*)&GPIOx->AFRH;

    if(pin <= 7) {
        switch(pin){
            case 0: afrl->bit.AFR0 = af; break;
            case 1: afrl->bit.AFR1 = af; break;
            case 2: afrl->bit.AFR2 = af; break;
            case 3: afrl->bit.AFR3 = af; break;
            case 4: afrl->bit.AFR4 = af; break;
            case 5: afrl->bit.AFR5 = af; break;
            case 6: afrl->bit.AFR6 = af; break;
            case 7: afrl->bit.AFR7 = af; break;
        }
    } else {
        switch(pin){
            case 8:  afrh->bit.AFR8  = af; break;
            case 9:  afrh->bit.AFR9  = af; break;
            case 10: afrh->bit.AFR10 = af; break;
            case 11: afrh->bit.AFR11 = af; break;
            case 12: afrh->bit.AFR12 = af; break;
            case 13: afrh->bit.AFR13 = af; break;
            case 14: afrh->bit.AFR14 = af; break;
            case 15: afrh->bit.AFR15 = af; break;
        }
    }
}
