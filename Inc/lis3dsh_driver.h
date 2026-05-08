#ifndef LIS3DSH_DRIVER_H
#define LIS3DSH_DRIVER_H

#include <stdint.h>
#include "spi_driver.h"
#include "gpio_driver.h"
#include "systick_driver.h"

#define LIS3DSH_CS_LOW()   GPIO_Write(GPIOE, 3, 0)
#define LIS3DSH_CS_HIGH()  GPIO_Write(GPIOE, 3, 1)

void  LIS3DSH_Init(void);
float LIS3DSH_GetForwardTilt(void);
float LIS3DSH_GetSideTilt(void);

#endif
