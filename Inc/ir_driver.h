#ifndef IR_DRIVER_H
#define IR_DRIVER_H

#include <stdint.h>
#include "gpio_driver.h"
#include "timer_driver.h"

#define IR_PORT GPIOE
#define IR_PIN  7

void IR_Init(void);
uint8_t IR_ReadNEC(uint32_t *data);

#endif
