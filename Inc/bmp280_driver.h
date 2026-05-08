#ifndef BMP280_DRIVER_H_
#define BMP280_DRIVER_H_

#include <stdint.h>
#include "spi_driver.h"
#include "gpio_driver.h"

/* ---------- CS pin ---------- */
#define BMP280_CS_LOW()   GPIO_Write(GPIOA, 1, 0)
#define BMP280_CS_HIGH()  GPIO_Write(GPIOA, 1, 1)

/* ---------- Registers ---------- */
#define REG_CTRL_MEAS   0xF4
#define REG_CONFIG      0xF5
#define REG_PRESS_MSB   0xF7
#define REG_TEMP_MSB    0xFA
#define REG_CALIB_START 0x88

/* ---------- API ---------- */
void BMP280_Init(void);
float BMP280_GetTemperature(void);
float BMP280_GetPressure(void);

#endif
