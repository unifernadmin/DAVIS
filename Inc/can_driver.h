#ifndef CAN_DRIVER_H
#define CAN_DRIVER_H

#include <stdint.h>
#include "gpio_driver.h"

/* ================= CAN Base ================= */
#define CAN1_BASE 0x40006400

/* ================= Mailbox TX ================= */
typedef struct
{
    volatile uint32_t TIR;
    volatile uint32_t TDTR;
    volatile uint32_t TDLR;
    volatile uint32_t TDHR;
} CAN_TxMailBox_t;

/* ================= Mailbox RX ================= */
typedef struct
{
    volatile uint32_t RIR;
    volatile uint32_t RDTR;
    volatile uint32_t RDLR;
    volatile uint32_t RDHR;
} CAN_FIFOMailBox_t;

/* ================= Filter Bank ================= */
typedef struct
{
    volatile uint32_t FR1;
    volatile uint32_t FR2;
} CAN_FilterRegister_t;

/* ================= CAN Register Map ================= */
typedef struct
{
    volatile uint32_t MCR;       // 0x00
    volatile uint32_t MSR;       // 0x04
    volatile uint32_t TSR;       // 0x08
    volatile uint32_t RF0R;      // 0x0C
    volatile uint32_t RF1R;      // 0x10
    volatile uint32_t IER;       // 0x14
    volatile uint32_t ESR;       // 0x18
    volatile uint32_t BTR;       // 0x1C
    uint32_t RESERVED0[88];
    CAN_TxMailBox_t sTxMailBox[3];
    CAN_FIFOMailBox_t sFIFOMailBox[2];
    uint32_t RESERVED1[12];
    volatile uint32_t FMR;
    volatile uint32_t FM1R;
    uint32_t RESERVED2;
    volatile uint32_t FS1R;
    uint32_t RESERVED3;
    volatile uint32_t FFA1R;
    uint32_t RESERVED4;
    volatile uint32_t FA1R;
    uint32_t RESERVED5[8];
    CAN_FilterRegister_t sFilterRegister[28];
} CAN_RegDef_t;

#define CAN1 ((CAN_RegDef_t*)CAN1_BASE)

/* ================= RX Message Structure ================= */
typedef struct
{
    uint32_t id;
    uint8_t dlc;
    uint8_t data[8];
} CAN_RxMsg_t;

/* ================= APIs ================= */
void CAN1_GPIO_Init(void);
void CAN1_Init(void);
uint8_t CAN1_MessagePending(void);
void CAN1_Receive(CAN_RxMsg_t *msg);

#endif
