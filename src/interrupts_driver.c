/**
 * @file    interrupts_driver.c
 * @brief   VIC configuration and ISR definitions for Timer1 and EXT0.
 *
 * ┌─────────────────────────────────────────────────────────────────┐
 * │  Interrupt    │  Source        │  Action                        │
 * ├─────────────────────────────────────────────────────────────────┤
 * │  Timer1 MR0   │ T1MR0 match    │  Sets f1=1 every 1 second     │
 * │  EXT0         │ P0.16 button   │  Toggles f2 (LCD view mode)   │
 * └─────────────────────────────────────────────────────────────────┘
 *
 * VIC slot assignments
 * ──────────────────────
 *  Slot 5  → Timer1   (VIC peripheral source index = 5)
 *  Slot 2  → EXT0     (VIC peripheral source index = 14)
 *
 * Timer1 configuration
 * ──────────────────────
 *  PCLK   = CCLK / VPBDIV
 *  arr[]  maps VPBDIV[1:0] → PCLK in kHz: {15000, 60000, 30000, 15000}
 *
 *  T1PR   = PCLK(kHz) - 1  → T1TC increments at 1 kHz (every 1 ms)
 *  T1MR0  = 1000            → match at 1000 ms → 1-second interrupt
 *  T1MCR  = 3               → interrupt AND reset TC on match
 *
 * EXT0 configuration
 * ──────────────────
 *  P0.16 → EXT0 (PINSEL1 bit 0 = 1)
 *  Edge-triggered (EXTMODE bit 0 = 1)
 *  Active on falling edge / active low (EXTPOLAR bit 0 = 0)
 */

#include <LPC21xx.H>
#include "header.h"

extern int f1, f2;          /* Shared flags with main.c */

/* ------------------------------------------------------------------ */
/*  ISR Definitions                                                     */
/* ------------------------------------------------------------------ */

/**
 * @brief  EXT0 ISR — called on falling edge of P0.16 (button press).
 *         Toggles f2 to switch LCD display mode between sensor and RTC views.
 */
void ext0_isr(void) __irq
{
    f2    ^= 1;             /* Toggle LCD mode: sensor ↔ RTC */
    EXTINT = 1;             /* Clear EXT0 interrupt flag */
    VICVectAddr = 0;        /* Signal End-of-Interrupt to VIC */
}

/**
 * @brief  Timer1 MR0 ISR — fires every 1 second.
 *         Sets f1=1 to trigger a sensor read cycle in main().
 */
void Timer1_Handler(void) __irq
{
    f1    = 1;              /* Signal 1-second tick to main loop */
    T1IR  = 1;              /* Clear Timer1 MR0 interrupt flag */
    VICVectAddr = 0;        /* Signal End-of-Interrupt to VIC */
}

/* ------------------------------------------------------------------ */
/*  VIC / Timer1 setup                                                  */
/* ------------------------------------------------------------------ */

/**
 * @brief  Assign Timer1 ISR to VIC vectored slot 5 and enable it.
 */
void config_vic_for_timer1(void)
{
    VICVectAddr5 = (int)Timer1_Handler;     /* ISR address in slot 5 */
    VICVectCntl5 = 5 | (1 << 5);           /* Slot 5, source=5 (Timer1), enable */
    VICIntEnable |= (1 << 5);              /* Enable Timer1 interrupt in VIC */
}

/**
 * @brief  Configure Timer1 for a 1-second match interrupt.
 *         Prescaler divides PCLK down to 1 kHz; MR0=1000 → 1 s period.
 */
void config_timer1_intr(void)
{
    int arr[]  = {15, 60, 30, 15};         /* PCLK in kHz for VPBDIV = 0,1,2,3 */
    int pclk   = arr[VPBDIV % 4] * 1000;  /* PCLK in Hz (kHz × 1000) */

    T1PC   = 0;
    T1PR   = pclk - 1;     /* Prescaler: T1TC increments at 1 kHz (1 ms/tick) */
    T1MR0  = 1000;          /* Match at 1000 ticks → 1-second interrupt */
    T1MCR  = 3;             /* On match: interrupt (bit0) + reset TC (bit1) */
    T1TCR  = 1;             /* Start Timer1 */
}

/* ------------------------------------------------------------------ */
/*  EXT0 setup                                                          */
/* ------------------------------------------------------------------ */

/**
 * @brief  Configure EXT0 on P0.16 as a falling-edge IRQ via VIC slot 2.
 */
void config_ext0(void)
{
    PINSEL1    |= 1;                        /* P0.16 → EXT0 function */
    EXTMODE     = 1;                        /* EXT0: edge-triggered */
    EXTPOLAR    = 0;                        /* EXT0: falling edge (active low) */
    VICIntSelect = 0;                       /* All interrupts → IRQ (not FIQ) */
    VICVectCntl2 = 14 | (1 << 5);          /* Slot 2, source=14 (EXT0), enable */
    VICVectAddr2 = (ui)ext0_isr;           /* ISR address in slot 2 */
    VICIntEnable = (1 << 14);              /* Enable EXT0 interrupt in VIC */
}
