# STM32 Digital Logic Analyzer

Turn a **NUCLEO-F411RE** into a logic analyzer that works with
[PulseView](https://sigrok.org/wiki/PulseView) through the SUMP
(Openbench Logic Sniffer) protocol. No custom driver: plug in the board over USB and capture.

![PulseView capture of a 1 kHz signal](docs/img/captura-1khz.png)

## Measured result

1 kHz signal sampled at 1 MS/s:

| | Expected | Measured | Error |
|---|---|---|---|
| Period | 1000 µs | 1006 µs | +0.6% |
| Frequency | 1000 Hz | 994.04 Hz | −0.6% |

## Features

- **Hardware-timed sampling:** TIM1 triggers DMA2, which copies `GPIOA->IDR` to RAM with no per-sample CPU work.
- **Up to 4096 samples** per capture.
- **Level triggers** (mask and value), up to 4 stages, with pre-trigger samples.
- **Serial transport** over the ST-LINK virtual COM port, 115200 baud 8N1.

## How it works

```mermaid
flowchart LR
    S[Signals<br>PA0-PA7] --> G[GPIOA->IDR]
    T[TIM1 update] -- request --> D[DMA2 Stream 5<br>Channel 6]
    G --> D --> B[RAM buffer]
    B --> P[SUMP over USART2] --> PV[PulseView]
```

## Wiring

| PulseView channel | Pin | Use |
|---|---|---|
| 0, 1 | PA0, PA1 | Free input |
| 2, 3 | PA2, PA3 | Used by USART2 (do not connect) |
| 4 – 7 | PA4 – PA7 | Free input |

This leaves **6 usable channels**. On the NUCLEO board, PA5 is also connected to the user LED (LD2).

Connect your circuit's ground to the board's ground and use 3.3 V signals.

## Getting started

You need [PlatformIO](https://platformio.org/) and [PulseView](https://sigrok.org/wiki/Downloads).

```bash
git clone https://github.com/JoseManuelEnriquez/STM32-digital-logic-analyzer.git
cd STM32-digital-logic-analyzer
pio run --target upload
```

In PulseView:

1. Open **Connect to Device**.
2. Choose the **Openbench Logic Sniffer & SUMP compatibles (ols)** driver.
3. Select **Serial Port**, the ST-LINK COM port and **115200** baud.
4. Click **Scan for devices** and select **STM32 Logic Analyzer**.
5. Set the number of samples and the sample rate (for example, 4 k at 1 MHz) and click **Run**.

## Limitations

- The system clock is the internal 16 MHz oscillator (no PLL), so timing accuracy depends on it.
- Only the setup shown above (1 kHz at 1 MS/s) has been verified.
- No edge triggers, advanced triggers or RLE compression.
- USART2 carries a binary protocol: do not send debug messages over it.

## Project layout

```
src/, include/   Firmware (DMA capture, timer, SUMP, UART)
docs/            Constitution, specs and reference manuals
```

## License

[MIT](LICENSE) © 2026 Jose Manuel Enriquez Baena
