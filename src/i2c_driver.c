/**
 * @file    i2c_driver.c
 * @brief   Bit-bang-free I²C master driver using LPC2129 on-chip I²C peripheral.
 *
 * Pin assignment
 * ──────────────
 *  P0.2 = SCL  (PINSEL0[5:4] = 01)
 *  P0.3 = SDA  (PINSEL0[7:6] = 01)
 *  → PINSEL0 |= 0x50
 *
 * Clock
 * ──────
 *  I2SCLL = I2SCLH = 75
 *  At PCLK = 15 MHz: f_SCL = PCLK / (I2SCLL + I2SCLH) = 15 000 000 / 150 = 100 kHz
 *
 * SI flag
 * ────────
 *  Bit 3 of I2CONSET is the Serial Interrupt (SI) flag.
 *  When SI=1, the state machine has completed a step — check I2STAT for result.
 *  Clear SI by writing 1 to bit 3 of I2CONCLR (NOT I2CONSET).
 *
 * DS1307 slave addresses
 * ───────────────────────
 *  Write : 0xD0  (sa = 0xD0,  sa^1 would be wrong for write — never XOR for write)
 *  Read  : 0xD1  (sa = 0xD0 passed to i2c_read; function XORs with 1 for repeated start read)
 *
 * Error handling
 * ───────────────
 *  I2STAT codes checked:
 *   0x20 — SLA+W transmitted, NACK received
 *   0x30 — Data byte transmitted, NACK received
 *   0x48 — SLA+R transmitted, NACK received
 *  On error → goto L (STO condition), message sent over UART.
 */

#include <lpc21xx.h>
#include "header.h"

/** SI flag: Serial Interrupt — set by hardware after each I²C state transition */
#define SI  ((I2CONSET >> 3) & 1)

/**
 * @brief  Initialise I²C peripheral at 100 kHz.
 */
void i2c_init(void)
{
    PINSEL0 |= 0x50;        /* P0.2=SCL, P0.3=SDA */
    I2CONSET  = (1 << 6);   /* I2EN: enable I²C */
    I2SCLL    = 75;
    I2SCLH    = 75;
}

/**
 * @brief  Write one byte to a peripheral register over I²C.
 *
 * Sequence: START → SLA+W → memory register address → data → STOP
 *
 * @param  sa    Slave address (write form, e.g. 0xD0 for DS1307).
 * @param  mr    Memory register address inside the slave.
 * @param  data  Byte to write.
 */
void i2c_write(unsigned char sa, unsigned char mr, unsigned char data)
{
    /* START condition */
    I2CONSET  = (1 << 5);   /* STA=1 */
    I2CONCLR  = (1 << 3);   /* Clear SI */
    while (SI == 0);

    /* SLA+W */
    I2CONCLR  = (1 << 5);   /* Clear STA */
    I2DAT     = sa;
    I2CONCLR  = (1 << 3);
    while (SI == 0);
    if (I2STAT == 0x20) { uart0_tx_string("Error: SEND sa+w\r\n");    goto L; }

    /* Memory register address */
    I2DAT    = mr;
    I2CONCLR = (1 << 3);
    while (SI == 0);
    if (I2STAT == 0x30) { uart0_tx_string("Error: SEND memory\r\n");  goto L; }

    /* Data byte */
    I2DAT    = data;
    I2CONCLR = (1 << 3);
    while (SI == 0);
    if (I2STAT == 0x30) { uart0_tx_string("Error: SEND data\r\n");    goto L; }

L:
    /* STOP condition */
    I2CONSET = (1 << 4);    /* STO=1 */
    I2CONCLR = (1 << 3);
}

/**
 * @brief  Read one byte from a peripheral register over I²C.
 *
 * Sequence: START → SLA+W → memory register address →
 *           Repeated START → SLA+R → data byte → NACK → STOP
 *
 * @param  sa   Slave address (write form).  Function derives read addr internally.
 * @param  mr   Memory register address to read.
 * @return      Byte received from slave.
 */
unsigned char i2c_read(unsigned char sa, unsigned char mr)
{
    uc t = 0;

    /* START → SLA+W (set memory pointer) */
    I2CONSET  = (1 << 5);
    I2CONCLR  = (1 << 3);
    while (SI == 0);

    I2CONCLR  = (1 << 5);
    I2DAT     = sa ^ 1;     /* Write address first to set register pointer */
    I2CONCLR  = (1 << 3);
    while (SI == 0);
    if (I2STAT == 0x20) { uart0_tx_string("Error: RECEIVER sa+w not match\r\n");      goto L; }

    I2DAT    = mr;
    I2CONCLR = (1 << 3);
    while (SI == 0);
    if (I2STAT == 0x30) { uart0_tx_string("Error: RECEIVER memory address not match\r\n"); goto L; }

    /* Repeated START → SLA+R */
    I2CONSET  = (1 << 5);
    I2CONCLR  = (1 << 3);
    while (SI == 0);

    I2CONCLR  = (1 << 5);
    I2DAT     = sa;          /* Read address */
    I2CONCLR  = (1 << 3);
    while (SI == 0);
    if (I2STAT == 0x48) { uart0_tx_string("Error: RECEIVER sa+r not match\r\n");      goto L; }

    /* Clock in one data byte (master sends NACK to end transfer) */
    I2CONCLR = (1 << 3);
    while (SI == 0);
    t = I2DAT;

L:
    /* STOP condition */
    I2CONSET = (1 << 4);
    I2CONCLR = (1 << 3);

    return t;
}
