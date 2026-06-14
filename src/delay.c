/**
 * @file    delay.c
 * @brief   Blocking delay functions using Timer0 as a free-running counter.
 *
 * Timer0 prescaler is chosen so T0TC increments once per millisecond
 * (or once per second for delay_sec).
 *
 * PCLK  = CCLK / VPBDIV
 * At 60 MHz CCLK and VPBDIV = 4 → PCLK = 15 MHz
 *
 *   delay_ms : PR = 15000 - 1  → T0TC ticks at 1 kHz (1 ms per count)
 *   delay_sec: PR = 15000000-1 → T0TC ticks at 1 Hz  (1 s  per count)
 */

#include <LPC21xx.H>
#include "header.h"

/**
 * @brief  Blocking delay in whole seconds.
 * @param  sec  Number of seconds to wait.
 */
void delay_sec(ui sec)
{
    T0PR  = 15000000 - 1;   /* Prescaler: PCLK=15MHz → 1 tick/sec */
    T0PC  = 0;
    T0TC  = 0;
    T0TCR = 1;              /* Start timer */
    while (T0TC < sec);
    T0TCR = 0;              /* Stop timer */
}

/**
 * @brief  Blocking delay in milliseconds.
 * @param  ms   Number of milliseconds to wait.
 */
void delay_ms(ui ms)
{
    T0PR  = 15000 - 1;      /* Prescaler: PCLK=15MHz → 1 tick/ms */
    T0PC  = 0;
    T0TC  = 0;
    T0TCR = 1;              /* Start timer */
    while (T0TC < ms);
    T0TCR = 0;              /* Stop timer */
}
