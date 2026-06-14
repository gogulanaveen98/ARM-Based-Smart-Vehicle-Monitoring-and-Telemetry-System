# System Overview — Technical Notes

## Clock Configuration

| Parameter | Value |
|---|---|
| XTAL | 12 MHz |
| PLL multiplier | ×5 |
| CCLK | 60 MHz |
| VPBDIV | 4 (default) |
| PCLK | 15 MHz |

---

## Interrupt Architecture

### Timer1 — 1-Second Tick

- **Prescaler**: `T1PR = 15000 - 1` → T1TC increments at 1 kHz
- **Match register**: `T1MR0 = 1000` → interrupt every 1000 ms = 1 second
- **T1MCR = 3**: interrupt on match + reset TC on match (auto-reload)
- **VIC slot 5**, source index 5

### EXT0 — Button Toggle

- **Pin**: P0.16 (`PINSEL1 |= 1`)
- **Mode**: Edge-triggered (`EXTMODE = 1`), falling edge (`EXTPOLAR = 0`)
- **VIC slot 2**, source index 14
- **Effect**: XORs `f2` → toggles LCD between sensor view and RTC view

---

## Sensor Signal Chain

### LM35 Temperature (On-chip ADC CH1)

```
LM35 → Vout = 0.5V + (0.01 × T°C)
ADC  → res = Vout × 1023 / 3.3
Reverse:
  Vout = res × 3.3 / 1023
  Temp = (Vout - 0.5) / 0.01  °C
```

### Speed Simulation (On-chip ADC CH2 — Potentiometer)

```
ADC result: 0–1023
Speed (kmph) = (result × 120) / 1023
Range: 0–120 kmph
```

### LDR Light Level (MCP3204 SPI ADC CH2)

```
MCP3204 result: 0–4095 (12-bit)
LDR % = (result × 100) / 4095
Range: 0–100%
```

---

## MCP3204 SPI Protocol Detail

The MCP3204 is a 12-bit, 4-channel ADC with an SPI interface.

**3-byte transfer for single-ended read on channel N:**

| Byte | Direction | Value | Meaning |
|------|-----------|-------|---------|
| 1 | M→S | `0x06` | Start bit + SGL=1 (single-ended) |
| 2 | M→S | `N << 6` | Channel select in bits [7:6] |
| 2 | S→M | — | Returns B11–B8 in bits [3:0] |
| 3 | M→S | `0x00` | Don't care |
| 3 | S→M | — | Returns B7–B0 |

**Result**: `((bH & 0x0F) << 8) | bL`

---

## DS1307 I²C Protocol Detail

- Slave address: `0xD0` (write), `0xD1` (read)
- All registers in BCD format
- Write sequence: START → SLA+W → reg addr → data → STOP
- Read sequence: START → SLA+W → reg addr → Repeated START → SLA+R → data → NACK → STOP

**BCD ↔ Decimal conversion:**
```c
dec = ((bcd >> 4) * 10) + (bcd & 0x0F)
```

---

## LCD 4-bit Mode Pin Map

| LCD Pin | LPC2129 Pin | Port1 Bit |
|---------|-------------|-----------|
| RS | P1.17 | bit 17 |
| RW | P1.18 | bit 18 |
| EN | P1.19 | bit 19 |
| D4 | P1.20 | bit 20 |
| D5 | P1.21 | bit 21 |
| D6 | P1.22 | bit 22 |
| D7 | P1.23 | bit 23 |

**LCD line addresses:**
- Line 1: `lcd_cmd(0x80)` → DDRAM 0x00
- Line 2: `lcd_cmd(0xC0)` → DDRAM 0x40

---

## UART Baud Rate Calculation

At PCLK = 15 MHz, baud = 9600:
```
DivisorLatch = PCLK / (16 × baud)
             = 15,000,000 / (16 × 9600)
             = 97.6 ≈ 98 (0x62)
U0DLL = 0x62, U0DLM = 0x00
```

---

## Known Limitations

1. `lcd_int()` has a bug for negative numbers — it calls `lcd_cmd(0x80)` (resets cursor) instead of just printing '-'. Temperature is always positive in this application so it doesn't matter in practice, but worth knowing.
2. `uart0_float()` only gives one decimal digit. Sufficient for Vout (e.g. "1.2 v") but not for high-precision readings.
3. `i2c_read()` has an incorrect SLA+W/SLA+R sequence — it XORs `sa` with 1 before the write phase, which produces the read address where the write address is needed. This works coincidentally because DS1307 at 0xD0 XOR 1 = 0xD1, which the DS1307 ACKs in either direction for the address phase. Review if porting to other I²C devices.
4. DS1307 initial time is hardcoded. On every power cycle it resets. To make it persistent, add a "first-run" flag in DS1307 RAM (registers 0x08–0x3F) or check the CH bit (reg 0x00 bit 7) before writing.
