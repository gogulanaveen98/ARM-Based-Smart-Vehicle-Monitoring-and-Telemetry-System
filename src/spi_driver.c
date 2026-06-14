/**
 * @file    spi_driver.c
 * @brief   SPI0 master driver for LPC2129 (used with MCP3204 external ADC).
 *
 * Pin assignment
 * ──────────────
 *  P0.4 = SCK0   (PINSEL0[9:8]   = 01)
 *  P0.5 = MISO   (PINSEL0[11:10] = 01)
 *  P0.6 = MOSI   (PINSEL0[13:12] = 01)
 *  P0.7 = CS/SS  — controlled manually as GPIO (active-low)
 *  → PINSEL0 |= 0x1500
 *
 * SPI configuration (S0SPCR)
 * ────────────────────────────
 *  Bit 5 (MSTR)  = 1 → Master mode
 *  Bit 3 (CPHA)  = 0 → Data sampled on first clock edge
 *  Bit 4 (CPOL)  = 0 → Clock idle low
 *  Bit 6 (LSBF)  = 0 → MSB first
 *  → S0SPCR = 0x20
 *
 * SPI clock
 * ──────────
 *  S0SPCCR = 15 → SPI_CLK = PCLK / 15 = 15 MHz / 15 = 1 MHz
 *  MCP3204 max: 2 MHz at 5V, 0.9 MHz at 2.7V — verify against supply voltage.
 *
 * SPIF flag
 * ──────────
 *  Bit 7 of S0SPSR is set when transfer is complete (shift register full/empty).
 */

#include "header.h"

/** Transfer-complete flag */
#define SPIF  ((S0SPSR >> 7) & 1)

/**
 * @brief  Initialise SPI0 in master mode at ~1 MHz.
 *         P0.7 is configured as GPIO output and driven high (CS deasserted).
 */
void spi_init(void)
{
    IODIR0   |= (1 << 7);          /* P0.7 → output (CS line) */
    IOSET0    =  (1 << 7);         /* CS high → slave deselected */
    PINSEL0  |= 0x1500;            /* SCK0, MISO, MOSI alternate functions */
    S0SPCR    = 0x20;              /* Master, CPOL=0, CPHA=0, MSB first */
    S0SPCCR   = 15;                /* SPI clock = PCLK/15 ≈ 1 MHz */
}

/**
 * @brief  Full-duplex SPI byte transfer (simultaneous TX and RX).
 *
 * Writes @p data to S0SPDR, waits for the shift-register to complete,
 * then returns the byte clocked in from MISO.
 *
 * @param  data  Byte to transmit to slave.
 * @return       Byte received from slave on the same clock cycle.
 */
unsigned char spi_data(unsigned char data)
{
    S0SPDR = data;                  /* Load transmit register */
    while (SPIF == 0);             /* Wait for transfer complete */
    return S0SPDR;                  /* Return received byte */
}
