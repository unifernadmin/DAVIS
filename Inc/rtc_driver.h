#ifndef RTC_DRIVER_H
#define RTC_DRIVER_H

#include <stdint.h>
#include "i2c_driver.h"
#include "lcd_driver.h"
#include "nvic_driver.h"

typedef struct
{
    uint8_t hour;
    uint8_t min;
    uint8_t sec;
} RTC_Time_t;

/* Read time non-blocking */
void RTC_ReadTime(RTC_Time_t *time);

/* Set default current time inside the driver */
void RTC_SetCurrentTime(RTC_Time_t *time);

void RTC_Handler(void);

void RTC_Pause(void);
void RTC_Resume(void);


/* Expose global RTC struct */
extern RTC_Time_t rtc_time;

#endif
