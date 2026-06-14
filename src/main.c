/**
 * @file    main.c
 * @brief   Entry point — ARM-Based Smart Vehicle Monitoring & Telemetry System
 *
 * Peripherals used
 * ─────────────────
 *  • On-chip ADC  CH1 : LM35 temperature sensor (Vout = 10 mV/°C, offset 500 mV)
 *  • On-chip ADC  CH2 : Potentiometer → maps 0-1023 → 0-120 kmph (speed sim)
 *  • SPI  MCP3204 CH2 : LDR (light sensor) → 0-4095 → 0-100 %
 *  • I²C  DS1307      : Real-time clock (time + date)
 *  • UART0 9600-8N1   : Streams CSV-style readings to PC terminal
 *  • 16×2 LCD (4-bit) : Local display — toggled between two views via button
 *
 * Interrupt-driven flow
 * ──────────────────────
 *  Timer1 ISR (1 s) → sets f1=1  → main loop reads sensors & updates outputs
 *  EXT0  ISR (btn)  → toggles f2 → f2=0: sensor view | f2=1: RTC view on LCD
 *
 * UART output format (every 1 second)
 * ──────────────────────────────────────
 *  Time and Date
 *  HH:MM:SS AM DAY : WWW DATE : DD/MM/YYYY
 *  Speed : XXX kmph Vout : X.X v
 *  TEMP : XX C LDR : XX%
 */

#include "header.h"

/* Shared flags — set in ISRs, consumed in main */
int f1 = 0;   /**< Timer1 tick flag: 1 = 1-second interval elapsed */
int f2 = 0;   /**< LCD mode: 0 = sensor view, 1 = RTC time/date view */

int main(void)
{
    unsigned int  res, pv, ldr, t1;
    float         vout = 0.0f, ta = 0.0f, t2;

    /* ── Peripheral init ── */
    spi_init();
    i2c_init();
    adc_init();
    lcd_init();
    uart0_init(9600);

    /* ── Interrupt init ── */
    config_ext0();
    config_vic_for_timer1();
    config_timer1_intr();

    /* ── Set DS1307 initial time/date ──────────────────────────────
     *  Register layout (BCD):
     *   0x00 Seconds  0x00 → 00 s
     *   0x01 Minutes  0x45 → 45 m
     *   0x02 Hours    0x09 → 09 h (24-hour)
     *   0x03 Day      0x04 → Wednesday (1=Sun)
     *   0x04 Date     0x23 → 23rd
     *   0x05 Month    0x04 → April
     *   0x06 Year     0x26 → 2026
     * ──────────────────────────────────────────────────────────── */
    uart0_tx_string("Time and Date \r\n");
    lcd_string("WELCOM");
    delay_ms(200);

    i2c_write(0xD0, 0x00, 0x00);   /* Seconds  = 00 */
    i2c_write(0xD0, 0x01, 0x45);   /* Minutes  = 45 */
    i2c_write(0xD0, 0x02, 0x09);   /* Hours    = 09 */
    i2c_write(0xD0, 0x03, 0x04);   /* Day      = Wed */
    i2c_write(0xD0, 0x04, 0x23);   /* Date     = 23 */
    i2c_write(0xD0, 0x05, 0x04);   /* Month    = 04 */
    i2c_write(0xD0, 0x06, 0x26);   /* Year     = 26 */

    /* ── Main loop ── */
    while (1)
    {
        if (f1 == 1)            /* Timer1 tick: 1-second elapsed */
        {
            f1 = 0;
            lcd_cmd(0x01);      /* Clear LCD */

            /* 1. RTC — time & date (also updates LCD if f2=1) */
            rtc_time();
            rtc_date();

            /* 2. Speed via potentiometer (ADC CH2) */
            t1 = adc_read(2);
            pv = (t1 * 120) / 1023;   /* Scale 0-1023 → 0-120 kmph */

            /* 3. Temperature via LM35 (ADC CH1) */
            res  = adc_read(1);
            vout = (res * 3.3f) / 1023.0f;    /* ADC → voltage */
            ta   = (vout - 0.5f) / 0.01f;     /* LM35: V=0.5+0.01*T */

            /* 4. LDR via MCP3204 SPI ADC CH2 */
            t2  = mcp3204_adc_read(2);
            ldr = (t2 * 100) / 4095;           /* Scale 12-bit → 0-100% */

            /* ── UART output ── */
            uart0_tx_string("Speed : ");
            uart0_integer(pv);
            uart0_tx_string(" kmph Vout : ");
            uart0_float(vout);
            uart0_tx_string(" v\r\nTEMP : ");
            uart0_integer(ta);
            uart0_tx_string(" C");
            uart0_tx_string(" LDR : ");
            uart0_integer(ldr);
            uart0_tx('%');
            uart0_tx_string("\r\n\r\n");

            /* ── LCD: sensor view (f2=0) ── */
            if (f2 == 0)
            {
                delay_ms(20);
                lcd_cmd(0x01);
                lcd_cmd(0x80);          /* Line 1 */
                lcd_string("S-");
                lcd_int(pv);
                lcd_string("kmph V-");
                lcd_float(vout);
                lcd_data('v');

                lcd_cmd(0xC0);          /* Line 2 */
                lcd_string("T-");
                lcd_int(ta);
                lcd_string("C");
                lcd_string(" L-");
                lcd_int(ldr);
                lcd_data('%');
            }
            /* LCD: RTC view (f2=1) is handled inside rtc_time()/rtc_date() */
        }
    }
}
