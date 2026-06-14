/**
 * @file    lcd_4bit_driver.c
 * @brief   16×2 LCD driver — 4-bit interface on Port 1 of LPC2129.
 *
 * Pin mapping (Port 1)
 * ──────────────────────
 *  P1.16 → not used (IODIR1 mask starts at bit 17 via 0xFE<<16)
 *  P1.17 → RS   (Register Select: 0=command, 1=data)
 *  P1.18 → RW   (Read/Write:      0=write,   1=read)  — always 0 here
 *  P1.19 → EN   (Enable:          falling edge latches data)
 *  P1.20 → D4
 *  P1.21 → D5
 *  P1.22 → D6
 *  P1.23 → D7
 *
 * 4-bit mode operation
 * ──────────────────────
 *  Each byte is sent in two nibbles: upper nibble first, then lower nibble.
 *  EN is pulsed high then low after placing each nibble on D4-D7.
 *  RW is held low (write-only).
 *
 * Initialisation sequence (lcd_init)
 * ─────────────────────────────────────
 *  0x02 → Return home (sets 4-bit mode via special reset sequence)
 *  0x28 → Function Set: 4-bit, 2-line, 5×8 dots
 *  0x0E → Display On, Cursor On, Blink Off
 *  0x01 → Clear Display
 *
 * LCD command reference
 * ──────────────────────
 *  0x80 → Set DDRAM address to 0x00 (start of line 1)
 *  0xC0 → Set DDRAM address to 0x40 (start of line 2)
 *  0x01 → Clear display + return home
 */

#include <LPC21xx.H>
#include "header.h"

/**
 * @brief  Send one data byte (character) to the LCD in two 4-bit nibbles.
 *         RS=1 (data register).
 * @param  data  ASCII character to display.
 */
void lcd_data(unsigned char data)
{
    unsigned int temp;

    /* Upper nibble */
    IOCLR1 = 0xFE << 16;               /* Clear RS, RW, EN, D4-D7 */
    temp    = (data & 0xF0) << 16;     /* Place upper nibble on D4-D7 */
    IOSET1  = temp;
    IOSET1  = (1 << 17);               /* RS=1 (data) */
    IOCLR1  = (1 << 18);               /* RW=0 (write) */
    IOSET1  = (1 << 19);               /* EN=1 */
    delay_ms(2);
    IOCLR1  = (1 << 19);               /* EN=0 → latch upper nibble */

    /* Lower nibble */
    IOCLR1 = 0xFE << 16;
    temp    = (data & 0x0F) << 20;     /* Place lower nibble on D4-D7 */
    IOSET1  = temp;
    IOSET1  = (1 << 17);               /* RS=1 (data) */
    IOCLR1  = (1 << 18);               /* RW=0 */
    IOSET1  = (1 << 19);               /* EN=1 */
    delay_ms(2);
    IOCLR1  = (1 << 19);               /* EN=0 → latch lower nibble */
}

/**
 * @brief  Send one command byte to the LCD in two 4-bit nibbles.
 *         RS=0 (instruction register).
 * @param  cmd  LCD instruction byte.
 */
void lcd_cmd(unsigned char cmd)
{
    unsigned int temp;

    /* Upper nibble */
    IOCLR1 = 0xFE << 16;
    temp    = (cmd & 0xF0) << 16;
    IOSET1  = temp;
    IOCLR1  = (1 << 17);               /* RS=0 (command) */
    IOCLR1  = (1 << 18);               /* RW=0 */
    IOSET1  = (1 << 19);               /* EN=1 */
    delay_ms(2);
    IOCLR1  = (1 << 19);

    /* Lower nibble */
    IOCLR1 = 0xFE << 16;
    temp    = (cmd & 0x0F) << 20;
    IOSET1  = temp;
    IOCLR1  = (1 << 17);
    IOCLR1  = (1 << 18);
    IOSET1  = (1 << 19);
    delay_ms(2);
    IOCLR1  = (1 << 19);
}

/**
 * @brief  Display a null-terminated string on the LCD.
 * @param  p  Pointer to string.
 */
void lcd_string(char *p)
{
    while (*p) {
        lcd_data(*p);
        p++;
    }
}

/**
 * @brief  Display a signed integer on the LCD.
 * @param  n  Integer to display.
 */
void lcd_int(int n)
{
    int a[10], i = 0;

    if (n == 0) {
        lcd_data('0');
        return;
    }
    if (n < 0) {
        n = -n;
        lcd_cmd(0x80);
        lcd_data('-');
    }
    while (n) {
        a[i] = (n % 10) + '0';
        n   /= 10;
        i++;
    }
    for (i = i - 1; i >= 0; i--)
        lcd_data(a[i]);
}

/**
 * @brief  Display a float as "I.D" (one decimal place) on the LCD.
 * @param  f  Float value.
 */
void lcd_float(float f)
{
    int n1 = (int)f;
    lcd_int(n1);
    lcd_data('.');
    n1 = (int)((f - n1) * 10);
    lcd_int(n1);
}

/**
 * @brief  Initialise the LCD in 4-bit mode.
 *         Configures Port 1 pins as outputs and sends the init command sequence.
 */
void lcd_init(void)
{
    IODIR1 |= (0xFE << 16);   /* P1.17-P1.23 as outputs */
    lcd_cmd(0x02);             /* Return home / enable 4-bit mode */
    lcd_cmd(0x28);             /* 4-bit, 2-line, 5×8 font */
    lcd_cmd(0x0E);             /* Display ON, cursor ON */
    lcd_cmd(0x01);             /* Clear display */
}
