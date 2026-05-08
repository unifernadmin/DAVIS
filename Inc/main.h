#ifndef MAIN_H
#define MAIN_H

#include <stdint.h>
#include <string.h>
#include <stddef.h>
#include <stdlib.h>
#include "rcc_driver.h"
#include "systick_driver.h"
#include "gpio_driver.h"
#include "nvic_driver.h"
#include "lcd_driver.h"
#include "exti_driver.h"
#include "altfunc_driver.h"
#include "uart_driver.h"
#include "scb_driver.h"
#include "i2c_driver.h"
#include "rtc_driver.h"
#include "eeprom_driver.h"
#include "spi_driver.h"
#include "bmp280_driver.h"
#include "keypad_driver.h"
#include "ir_driver.h"
#include "can_driver.h"
#include "timer_driver.h"
#include "adc_driver.h"
#include "lis3dsh_driver.h"
#include "sensors_driver.h"
#include "psc_driver.h"
#include "rgl_driver.h"
#include "cch_driver.h"
#include "ath_driver.h"

/* ============================================================
   SYSTEM STATE MACHINE
   ============================================================ */
typedef enum {
    SYS_LOCKED    = 0,
    SYS_UNLOCKED  = 1,
    SYS_ENGINE_ON = 2
} SystemState_t;

extern volatile SystemState_t sys_state;

/* ============================================================
   USART — STM32 to Dashboard ESP32
   ============================================================ */
#define ESP_UART  USART2

/* ============================================================
   EEPROM ADDRESS MAP
   ============================================================ */
#define EE_AUTHORIZED_UID      0x000  /* 4 bytes  — authorized RFID UID        */
#define EE_LAST_LOCKED_TIME    0x010  /* 3 bytes  — HH MM SS last locked       */
#define EE_LAST_START_TIME     0x020  /* 3 bytes  — HH MM SS last engine start */
#define EE_PSC_BLOCK_REASON    0x030  /* 1 byte   — last PSC block reason code */
#define EE_EVENT_LOG_BASE      0x040  /* 31 bytes — index(1) + 5x6 entries     */
#define EE_ENGINE_START_COUNT  0x070  /* 2 bytes  — total engine start count   */
#define EE_ATH_PREFERENCE      0x080  /* 1 byte   — ATH ON=1 / OFF=0          */
#define EE_FAILED_ATTEMPTS     0x090  /* 1 byte   — failed RFID attempt count  */
#define EE_LAST_FAIL_TIME      0x0A0  /* 3 bytes  — HH MM SS last failed scan  */

/* ============================================================
   PSC REASON CODES (stored in EEPROM)
   ============================================================ */
#define PSC_REASON_NONE          0x00
#define PSC_REASON_OBSTACLE      0x01
#define PSC_REASON_SMOKE_TEMP    0x02
#define PSC_REASON_SMOKE_ONLY    0x03
#define PSC_REASON_FUEL          0x04
#define PSC_REASON_LDR_MISMATCH  0x05
#define PSC_REASON_TILT          0x06

/* ============================================================
   PSC THRESHOLDS
   ============================================================ */
#define PSC_SMOKE_THRESHOLD      50.0f  /* % above = smoke detected            */
#define PSC_SMOKE_WARMUP_MS      30000  /* 30s warmup before smoke checked     */
#define PSC_TEMP_THRESHOLD       40.0f  /* C — critical with smoke             */
#define PSC_FUEL_LOW_LITERS      2.0f   /* liters below = low fuel warning     */
#define PSC_FUEL_RAW_MIN         11.0f  /* % — sensor min raw value            */
#define PSC_FUEL_RAW_MAX         85.0f  /* % — sensor max raw value            */
#define PSC_FUEL_LITER_MAX       10.0f  /* liters — max tank capacity          */
#define PSC_LDR_NIGHT_THRESHOLD  18.0f  /* % below = night detected            */
#define PSC_TILT_THRESHOLD       10.0f  /* degrees — tilt while parked         */
#define PSC_OBSTACLE_CM          20     /* cm — obstacle blocks engine start   */

/* ============================================================
   RGL THRESHOLDS
   ============================================================ */
#define RGL_TILT_THRESHOLD       10.0f  /* degrees — any tilt restricts gear  */
#define RGL_MAX_GEAR_TILT        3      /* max gear when tilt detected         */
#define RGL_MAX_GEAR_FLAT        5      /* max gear on flat surface            */

/* ============================================================
   ATH THRESHOLDS
   ============================================================ */
#define ATH_PIEZO_THRESHOLD       500   /* ADC raw — above = vibration spike   */
#define ATH_PIEZO_COUNT           3     /* occurrences to confirm rough terrain */

/* ============================================================
   LDR THRESHOLD
   ============================================================ */
#define LDR_NIGHT_THRESHOLD      18.0f  /* % below = night → vehicle LED ON   */

/* ============================================================
   CCH TIMERS
   ============================================================ */
#define CCH_KEYPAD_INACTIVITY_MS  30000 /* 30s keypad inactivity → remote     */
#define CCH_IR_INACTIVITY_MS      30000 /* 30s IR inactivity → prompt auto    */
#define CCH_RESPONSE_TIMEOUT_MS   10000 /* 10s no response → safe stop        */

/* ============================================================
   LCD WARNING PRIORITY
   Higher number = higher priority
   ============================================================ */
#define WARN_PRIORITY_NONE   0  /* no warning — show cycling status           */
#define WARN_PRIORITY_CCH    1  /* CCH inactivity warnings                    */
#define WARN_PRIORITY_TILT   2  /* tilt warnings — highest, safety critical   */

/* ============================================================
   LCD PAGE DEFINITIONS — for reference across all drivers
   ============================================================ */

/* LOCKED state pages */
#define LCD_LOCKED_PAGE_MAIN   0  /* time + LOCKED + scan RFID blink          */
#define LCD_LOCKED_PAGE_TIMES  1  /* LASTLCK + LASTFLD timestamps             */
#define LCD_LOCKED_PAGE_INFO   2  /* fail attempt count + DAVIS version       */

/* UNLOCKED state pages */
#define LCD_UNLOCK_PAGE_MAIN   0  /* time + UNLOCKD + PSC result row1         */
#define LCD_UNLOCK_PAGE_SENSOR 1  /* fuel + temp + smoke + pressure           */
#define LCD_UNLOCK_PAGE_STATUS 2  /* tilt + LDR + start count                 */

/* ENGINE ON state pages */
#define LCD_ENGINE_PAGE_MAIN   0  /* time + ENG ON + warning/status row1      */
#define LCD_ENGINE_PAGE_INFO   1  /* mode + headlight + current gear          */
#define LCD_ENGINE_PAGE_SENSOR 2  /* fuel + pressure + temp + LDR             */

/* ============================================================
   UART HELPERS
   STM32 sends: "topic:payload\n" → ESP parses → publishes
   ============================================================ */
void UART_Publish(const char *topic, const char *payload);
void UART_PublishFloat(const char *topic, float value);
void UART_PublishInt(const char *topic, int value);

/* ============================================================
   EEPROM HELPERS
   ============================================================ */
void     EEPROM_SaveLockedTime(RTC_Time_t *t);
void     EEPROM_LoadLockedTime(uint8_t *hh, uint8_t *mm, uint8_t *ss);
void     EEPROM_SaveStartTime(RTC_Time_t *t);
void     EEPROM_LogEvent(uint8_t reason_code, RTC_Time_t *t);
void     EEPROM_IncrementStartCount(void);
uint16_t EEPROM_GetStartCount(void);
void     EEPROM_IncrementFailCount(RTC_Time_t *t);
uint8_t  EEPROM_GetFailCount(void);
void     EEPROM_LoadFailTime(uint8_t *hh, uint8_t *mm, uint8_t *ss);

/* ============================================================
   SHARED GLOBAL FLAGS
   Updated via UART receive from Dashboard ESP
   ============================================================ */
extern volatile uint8_t  obstacle_detected;     /* 1=obstacle, 0=clear   */
extern volatile uint16_t obstacle_distance_cm;  /* distance in cm        */

/* ============================================================
   SHARED GLOBAL — HEADLIGHT STATE
   Controlled by LDR logic in main loop
   ============================================================ */
extern volatile uint8_t headlight_on;           /* 1=ON, 0=OFF           */

#endif /* MAIN_H */
