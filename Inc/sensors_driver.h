#ifndef SENSORS_DRIVER_H
#define SENSORS_DRIVER_H

#include <stdint.h>
#include "adc_driver.h"
#include "gpio_driver.h"
#include "systick_driver.h"

typedef enum {
    GEAR_NEUTRAL = 0,
    GEAR_1, GEAR_2,
    GEAR_3, GEAR_4,
    GEAR_5, GEAR_R
} Gear_t;

#define JOY_LOW   1300
#define JOY_HIGH  2800

void        Sensors_Init(void);
float       Sensors_GetFuel(void);
float       Sensors_GetSmoke(void);
float       Sensors_GetLDR(void);
uint16_t    Sensors_GetPiezo(void);
Gear_t      Sensors_GetGear(void);
uint8_t     Sensors_GetJoystickSW(void);
const char* Gear_ToString(Gear_t gear);
uint16_t    Sensors_GetVRX(void);
uint16_t    Sensors_GetVRY(void);
void        Buzzer_On(void);
void        Buzzer_Off(void);
void        Buzzer_Beep(uint32_t duration_ms);

#endif
