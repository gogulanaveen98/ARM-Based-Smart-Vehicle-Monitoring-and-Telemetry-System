/**
 * @file    mcp3204_driver.c
 * @brief   MCP3204 12-bit 4-channel SPI ADC driver.
 *
 * MCP3204 SPI protocol (single-ended mode)
 * ─────────────────────────────────────────
 * The MCP3204 requires a 3-byte SPI exchange:
 *
 *  Byte 1 → Master sends: 0x06  (= 0b00000110 → leading zeros + start bit + SGL bit)
 *             Start bit (bit1) = 1
 *             SGL/DIFF  (bit0) = 1 → single-ended
 *
 *  Byte 2 → Master sends: (ch << 6)  — channel select occupies bits [7:6]
 *             Slave returns : B11–B8  (upper nibble of 12-bit result) in bits[3:0]
 *
 *  Byte 3 → Master sends: 0x00  (don't-care)
 *             Slave returns : B7–B0  (lower byte of 12-bit result)
 *
 * Result reconstruction
 * ──────────────────────
 *  result = ((bH & 0x0F) << 8) | bL
 *  Range: 0 – 4095 (12 bits)
 *
 * CS (P0.7) is manually toggled around each conversion.
 *
 * Channel used in this project
 * ─────────────────────────────
 *  CH2 → LDR (light-dependent resistor), mapped 0–4095 → 0–100 %
 */

#include "header.h"

/**
 * @brief  Read one 12-bit sample from MCP3204 in single-ended mode.
 * @param  ch   Channel number (0–3).
 * @return      12-bit ADC result (0–4095).
 */
unsigned short int mcp3204_adc_read(unsigned char ch)
{
    char           bH = 0, bL = 0;
    unsigned short int temp;

    IOCLR0 = (1 << 7);             /* CS low → select slave */

    ch <<= 6;                       /* Channel occupies bits [7:6] of byte 2 */

    spi_data(0x06);                 /* Byte 1: start bit + single-ended mode */
    bH = spi_data(ch);             /* Byte 2: channel select → receive B11-B8 */
    bL = spi_data(0x00);           /* Byte 3: don't care   → receive B7-B0  */

    IOSET0 = (1 << 7);             /* CS high → deselect slave */

    temp = ((bH & 0x0F) << 8) | bL;    /* Combine upper nibble and lower byte */
    return temp;
}
