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

- **Hardware-timed sampling:** TIM1 triggers DMA2, which copies `GPIOC->IDR` to RAM with no per-sample CPU work.
- **Up to 4096 samples** per capture.
- **Level triggers** (mask and value), up to 4 stages, with pre-trigger samples.
- **Serial transport** over the ST-LINK virtual COM port, 115200 baud 8N1.

## How it works

```mermaid
flowchart LR
    S[Signals<br>PC0-PC7] --> G[GPIOC->IDR]
    T[TIM1 update] -- request --> D[DMA2 Stream 5<br>Channel 6]
    G --> D --> B[RAM buffer]
    B --> P[SUMP over USART2] --> PV[PulseView]
```

## Wiring

Capture uses the 8 low bits of `GPIOC`:

| PulseView channel | Pin | ST Morpho | Use |
|---|---|---|---|
| 0 | PC0 | CN7-38 | Free input (also Arduino A4 through SB51) |
| 1 | PC1 | CN7-36 | Free input (also Arduino A5 through SB56) |
| 2 | PC2 | CN7-35 | Free input |
| 3 | PC3 | CN7-37 | Free input |
| 4 | PC4 | CN10-34 | Free input |
| 5 | PC5 | CN10-6 | Free input |
| 6 | PC6 | CN10-4 | Free input |
| 7 | PC7 | CN10-19 | Free input |

All **8 channels** are usable. Connect signals to the ST Morpho headers without a shield driving A4/A5. USART2 stays on PA2/PA3, and PC13–PC15 are not used for capture (user button and 32 kHz crystal).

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
