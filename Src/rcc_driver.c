#include "rcc_driver.h"

/* Enable GPIO clock */
void RCC_EnableGPIO(char port)
{
    switch(port)
    {
        case 'A': RCC->AHB1ENR.bit.GPIOAEN = 1; break;
        case 'B': RCC->AHB1ENR.bit.GPIOBEN = 1; break;
        case 'C': RCC->AHB1ENR.bit.GPIOCEN = 1; break;
        case 'D': RCC->AHB1ENR.bit.GPIODEN = 1; break;
        case 'E': RCC->AHB1ENR.bit.GPIOEEN = 1; break;
        case 'F': RCC->AHB1ENR.bit.GPIOFEN = 1; break;
        case 'G': RCC->AHB1ENR.bit.GPIOGEN = 1; break;
        case 'H': RCC->AHB1ENR.bit.GPIOHEN = 1; break;
        case 'I': RCC->AHB1ENR.bit.GPIOIEN = 1; break;
        default:  break;
    }
}

/* Enable USART clock */
void RCC_EnableUSART(int usart)
{
    if(usart == 1)
        RCC->APB2ENR.bit.USART1 = 1;
    else if(usart == 2)
        RCC->APB1ENR.bit.USART2 = 1;
}

/* Enable Timer clock */
void RCC_EnableTIM(int tim)
{
    if(tim == 1)
        RCC->APB2ENR.bit.TIM1 = 1;
    else if(tim == 2)
        RCC->APB1ENR.bit.TIM2 = 1;
    else if(tim == 3)
        RCC->APB1ENR.bit.TIM3 = 1;
}

/* Enable I2C1 */
void RCC_EnableI2C1(void)
{
    RCC->APB1ENR.bit.I2C1 = 1;
}

/* Enable SPI1 */
void RCC_EnableSPI1(void)
{
	RCC->APB2ENR.bit.SPI1 = 1;
}

/* Enable CAN1 */
void RCC_EnableCAN1(void)
{
    RCC->APB1ENR.bit.CAN1 = 1;
}

void RCC_EnableADC1(void)
{
	RCC->APB2ENR.bit.ADC1EN = 1;
}

void RCC_EnableEXT1(void)
{
	RCC->APB2ENR.bit.SYSCFG = 1;
}

