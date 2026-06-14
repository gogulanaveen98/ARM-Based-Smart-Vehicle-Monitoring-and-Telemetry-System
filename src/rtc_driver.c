/**
 * @file    rtc_driver.c
 * @brief   DS1307 RTC read functions — time and date.
 *
 * DS1307 register map (all in BCD)
 * ──────────────────────────────────
 *  0x00 Seconds  [6:0]  (bit7 = CH clock-halt, 0=running)
 *  0x01 Minutes  [6:0]
 *  0x02 Hours    [5:4]  = AM/PM in 12h mode; [4:0] = hours BCD
 *  0x03 Day      [2:0]  (1=Sunday … 7=Saturday)
 *  0x04 Date     [5:0]
 *  0x05 Month    [4:0]
 *  0x06 Year     [7:0]  (last two digits, e.g. 0x26 = 2026)
 *
 * AM/PM flag
 * ──────────
 *  In 12h mode, bit 5 of the hours register = 1 → PM, 0 → AM.
 *  Stored in rtc.me after reading.
 *
 * LCD display modes (controlled by global f2)
 * ─────────────────────────────────────────────
 *  f2=0 : LCD shows sensor data (handled in main.c)
 *  f2=1 : LCD shows RTC time/date (handled here inside rtc_time/rtc_date)
 */

#include "header.h"

static struct rtc t;       /* Local RTC register cache */

extern int f1, f2;         /* Shared flags from main.c */

/**
 * @brief  Read time from DS1307 and output over UART0.
 *         If f2=1, also updates LCD line 1.
 *
 * UART output format:  "HH:MM:SS AM "  or  "HH:MM:SS PM "
 */
void rtc_time(void)
{
    ui h = 0, m = 0, s = 0;

    t.s  = i2c_read(0xD1, 0x00);
    t.m  = i2c_read(0xD1, 0x01);
    t.h  = i2c_read(0xD1, 0x02);
    t.me = (t.h >> 5) & 1;         /* Extract AM/PM bit */

    h = bcd_to_dec(t.h & 0x1F);    /* Mask off mode bits, convert BCD→dec */
    m = bcd_to_dec(t.m);
    s = bcd_to_dec(t.s & 0x7F);    /* Mask off CH bit */

    /* UART */
    uart0_integer(h); uart0_tx(':');
    uart0_integer(m); uart0_tx(':');
    uart0_integer(s); uart0_tx(' ');

    /* LCD (if in RTC mode) */
    if (f2 == 1) {
        delay_ms(20);
        lcd_cmd(0x80);              /* Line 1, position 0 */
        lcd_int(h);  lcd_data(':');
        lcd_int(m);  lcd_data(':');
        lcd_int(s);  lcd_data(' ');
    }

    if (t.me) {
        uart0_tx_string("PM ");
        if (f2 == 1) lcd_string("PM ");
    } else {
        uart0_tx_string("AM ");
        if (f2 == 1) lcd_string("AM ");
    }
}

/**
 * @brief  Read date from DS1307 and output over UART0.
 *         If f2=1, also updates LCD line 2.
 *
 * UART output format:  "DAY : WWW DATE : DD/MM/YYYY\r\n"
 */
void rtc_date(void)
{
    int   tem = 0, da = 0, mo = 0, y = 0;
    char *day_str[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};

    t.day  = i2c_read(0xD1, 0x03);
    t.date = i2c_read(0xD1, 0x04);
    t.mon  = i2c_read(0xD1, 0x05);
    t.y    = i2c_read(0xD1, 0x06);

    da  = bcd_to_dec(t.date);
    mo  = bcd_to_dec(t.mon);
    y   = bcd_to_dec(t.y);
    tem = 2000 + y;

    /* UART */
    uart0_tx_string("DAY : ");
    uart0_tx_string(day_str[t.day & 0x07]);
    uart0_tx_string(" DATE : ");
    uart0_integer(da); uart0_tx('/');
    uart0_integer(mo); uart0_tx('/');
    uart0_integer(tem);
    uart0_tx_string("\r\n");

    /* LCD (if in RTC mode) */
    if (f2 == 1) {
        lcd_string(day_str[t.day & 0x07]);
        lcd_cmd(0xC0);              /* Line 2 */
        lcd_string("DATE : ");
        lcd_int(da);  lcd_data('/');
        lcd_int(mo);  lcd_data('/');
        lcd_int(tem);
    }
}

/**
 * @brief  Convert a BCD-encoded byte to its decimal equivalent.
 * @param  v  BCD byte (e.g. 0x45 = 69 decimal but represents 45).
 * @return    Decimal value (e.g. 45).
 */
unsigned int bcd_to_dec(int v)
{
    return ((v >> 4) * 10) + (v & 0x0F);
}
