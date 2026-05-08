#include "can_driver.h"
#include "altfunc_driver.h"

/* =========================================================
   PB8 = CAN_RX
   PB9 = CAN_TX
   AF9

   IMPORTANT:
   - RCC clock enable is NOT done here
   - You already do RCC_EnableGPIO('B') and RCC_EnableCAN1() in main
   ========================================================= */

/* ================= GPIO Init ================= */
void CAN1_GPIO_Init(void)
{
    /* PB8 = RX, PB9 = TX */
    GPIO_SetMode(GPIOB, 8, GPIO_AF);
    GPIO_SetMode(GPIOB, 9, GPIO_AF);

    AF_Set(GPIOB, 8, 9);
    AF_Set(GPIOB, 9, 9);

    /* Optional: no pull-up/down */
    GPIOB->PUPDR &= ~((3U << (8 * 2)) | (3U << (9 * 2)));

    /* Optional: high speed */
    GPIOB->OSPEEDR |= ((3U << (8 * 2)) | (3U << (9 * 2)));
}

/* ================= CAN Init ================= */
void CAN1_Init(void)
{
    /* Enter init mode */
    CAN1->MCR |= (1 << 0);   // INRQ
    while(!(CAN1->MSR & (1 << 0)));  // wait INAK

    /* Auto bus-off management OFF
       Auto wakeup OFF
       No auto retransmit OFF? Actually we KEEP retransmit enabled by leaving NART=0
    */
    CAN1->MCR = 0x00000001;  // only INRQ set

    /* ------------------------------------------------------
       CAN clock assumed = 16 MHz
       Target baud = 500 kbps

       Formula:
       Baud = CANclk / (Prescaler * TQ)

       Choose:
       Prescaler = 4
       TQ = 8

       => 16MHz / (4 * 8) = 500 kbps

       Bit segments:
       SyncSeg = 1 TQ
       BS1 = 5 TQ
       BS2 = 2 TQ
       Total = 8 TQ
    ------------------------------------------------------ */

    CAN1->BTR = 0;
    CAN1->BTR |= (3 << 0);    // BRP = 4-1 = 3
    CAN1->BTR |= (4 << 16);   // TS1 = 5-1 = 4
    CAN1->BTR |= (1 << 20);   // TS2 = 2-1 = 1
    CAN1->BTR |= (0 << 24);   // SJW = 1-1 = 0

    /* ================= FILTER CONFIG =================
       Accept ALL messages into FIFO0
    ================================================== */

    CAN1->FMR |= (1 << 0);    // FINIT = filter init mode

    /* Filter 0 -> mask mode */
    CAN1->FA1R &= ~(1 << 0);  // deactivate filter 0 first
    CAN1->FM1R &= ~(1 << 0);  // mask mode
    CAN1->FS1R |= (1 << 0);   // 32-bit scale
    CAN1->FFA1R &= ~(1 << 0); // assign to FIFO0

    /* Accept all IDs */
    CAN1->sFilterRegister[0].FR1 = 0x00000000;
    CAN1->sFilterRegister[0].FR2 = 0x00000000;

    CAN1->FA1R |= (1 << 0);   // activate filter 0
    CAN1->FMR &= ~(1 << 0);   // leave filter init mode

    /* Leave init mode */
    CAN1->MCR &= ~(1 << 0);   // clear INRQ
    while(CAN1->MSR & (1 << 0));  // wait until normal mode
}

/* ================= RX Pending Check ================= */
uint8_t CAN1_MessagePending(void)
{
    return (CAN1->RF0R & 0x03);   // FMP0[1:0]
}

/* ================= Receive Message ================= */
void CAN1_Receive(CAN_RxMsg_t *msg)
{
    uint32_t rir, rdlr, rdhr, rdtr;

    if(!CAN1_MessagePending())
        return;

    rir  = CAN1->sFIFOMailBox[0].RIR;
    rdtr = CAN1->sFIFOMailBox[0].RDTR;
    rdlr = CAN1->sFIFOMailBox[0].RDLR;
    rdhr = CAN1->sFIFOMailBox[0].RDHR;

    /* Standard ID only */
    msg->id  = (rir >> 21) & 0x7FF;
    msg->dlc = rdtr & 0x0F;

    msg->data[0] = (rdlr >> 0)  & 0xFF;
    msg->data[1] = (rdlr >> 8)  & 0xFF;
    msg->data[2] = (rdlr >> 16) & 0xFF;
    msg->data[3] = (rdlr >> 24) & 0xFF;
    msg->data[4] = (rdhr >> 0)  & 0xFF;
    msg->data[5] = (rdhr >> 8)  & 0xFF;
    msg->data[6] = (rdhr >> 16) & 0xFF;
    msg->data[7] = (rdhr >> 24) & 0xFF;

    /* Release FIFO0 */
    CAN1->RF0R |= (1 << 5);   // RFOM0
}
