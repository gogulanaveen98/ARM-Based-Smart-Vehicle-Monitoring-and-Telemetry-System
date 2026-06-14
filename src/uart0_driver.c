/**
 * @file    uart0_driver.c
 * @brief   UART0 driver — polling TX/RX for LPC2129.
 *
 * Pin assignment  : P0.0 = TXD0, P0.1 = RXD0  (PINSEL0[3:0] = 0b0101)
 * Frame format    : 8N1 (8 data bits, No parity, 1 stop bit)
 * Baud rate       : Configured via uart0_init() — typically 9600 bps
 *
 * Baud-rate calculation
 * ──────────────────────
 *  PCLK = CCLK / VPBDIV  (VPBDIV register holds the divisor index)
 *  int a[] = {15, 30, 60}  → maps VPBDIV[1:0] to PCLK in MHz
 *  DivisorLatch = PCLK / (16 × BaudRate)
 *
 * Helper functions
 * ─────────────────
 *  uart0_integer() — converts int → ASCII digits, sends over UART
 *  uart0_float()   — sends integer part, '.', then first decimal digit
 */

#include <lpc21xx.h>
#include "header.h"

/**
 * @brief  Initialise UART0 with the given baud rate.
 * @param  baud  Desired baud rate (e.g. 9600).
 */
void uart0_init(ui baud)
{
    int pclk, res;
    int a[] = {15, 30, 60};                 /* PCLK MHz for VPBDIV = 1,2,4 */

    pclk = a[VPBDIV] * 1000000;
    res  = pclk / (16 * baud);

    PINSEL0 |= 0x5;        /* P0.0=TXD0, P0.1=RXD0 */
    U0LCR    = 0x83;       /* DLAB=1, 8N1 — allow DLL/DLM access */
    U0DLL    =  res        & 0xFF;
    U0DLM    = (res >> 8)  & 0xFF;
    U0LCR    = 0x03;       /* DLAB=0, 8N1 — normal operation */
}

/** TX-Hold-Register-Empty flag */
#define THRE  ((U0LSR >> 5) & 1)

/**
 * @brief  Transmit one byte (blocking until THR is empty).
 * @param  data  Byte to send.
 */
void uart0_tx(uc data)
{
    U0THR = data;
    while (THRE == 0);     /* Wait for THR to empty */
}

/** Receive-Data-Ready flag */
#define RDR   (U0LSR & 1)

/**
 * @brief  Receive one byte (blocking until data is ready).
 * @return Received byte.
 */
uc uart0_rx(void)
{
    while (RDR == 0);
    return U0RBR;
}

/**
 * @brief  Send a null-terminated string over UART0.
 * @param  p  Pointer to string.
 */
void uart0_tx_string(char *p)
{
    while (*p) {
        uart0_tx(*p);
        p++;
    }
}

/**
 * @brief  Send a signed integer as ASCII decimal over UART0.
 * @param  num  Integer to send.
 */
void uart0_integer(int num)
{
    int   i = 0;
    char  a[15];

    if (num == 0) {
        uart0_tx('0');
        return;
    }
    if (num < 0) {
        uart0_tx('-');
        num = -num;
    }
    while (num) {
        a[i] = (num % 10) + '0';
        num  /= 10;
        i++;
    }
    for (i = i - 1; i >= 0; i--)
        uart0_tx(a[i]);
}

/**
 * @brief  Send a float as "I.D" (integer part + one decimal digit).
 * @param  f  Float value to send.
 */
void uart0_float(float f)
{
    int n1 = (int)f;
    uart0_integer(n1);
    uart0_tx('.');
    n1 = (int)((f - n1) * 10);
    uart0_integer(n1);
}
