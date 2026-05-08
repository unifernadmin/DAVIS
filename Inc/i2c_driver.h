#ifndef I2C_DRIVER_H
#define I2C_DRIVER_H

#include <stdint.h>

/* ---------------- I2C Register Map ---------------- */
typedef struct
{
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t OAR1;
    volatile uint32_t OAR2;
    volatile uint32_t DR;
    volatile uint32_t SR1;
    volatile uint32_t SR2;
    volatile uint32_t CCR;
    volatile uint32_t TRISE;
} I2C_RegDef_t;

/* I2C1 base */
#define I2C1_BASEADDR   0x40005400
#define I2C1            ((I2C_RegDef_t *)I2C1_BASEADDR)

/* ---------------- I2C States ---------------- */
typedef enum
{
    I2C_STATE_IDLE,
    I2C_STATE_BUSY_TX,
    I2C_STATE_BUSY_RX,
    I2C_STATE_DONE,
    I2C_STATE_ERROR
} I2C_State_t;

/* ---------------- I2C Handle ---------------- */
typedef struct
{
    I2C_RegDef_t *pI2Cx;
    uint8_t  *pBuf;
    uint32_t Len;
    uint32_t Count;
    uint8_t  SlaveAddr;
    uint8_t  RepeatedStart;
    I2C_State_t State;
} I2C_Handle_t;

/* ---------------- Global handle ---------------- */
extern I2C_Handle_t I2C1Handle;

extern volatile uint8_t I2C_BusBusy; /* I2C bus ownership flag */

/* ---------------- Blocking API  ---------------- */
void I2C_Init(I2C_RegDef_t *pI2Cx);

/* ---------------- Interrupt API ---------------- */
void I2C_MasterTransmit_IT(I2C_Handle_t *h, uint8_t addr, uint8_t *buf, uint32_t len);
void I2C_MasterReceive_IT(I2C_Handle_t *h, uint8_t addr, uint8_t *buf, uint32_t len);

/* ---------------- Blocking API ---------------- */
void I2C_MasterTransmit_Blocking(I2C_RegDef_t *pI2Cx,
                                 uint8_t slaveAddr,
                                 uint8_t *buf,
                                 uint32_t len);

void I2C_MasterReceive_Blocking(I2C_RegDef_t *pI2Cx,
                                uint8_t slaveAddr,
                                uint8_t *buf,
                                uint32_t len);

void I2C_EV_IRQHandler_Handle(I2C_Handle_t *h);

#endif
