# STM32-digital-logic-analyzer

STM32F411RE firmware for capturing digital inputs and streaming samples to
PulseView/sigrok using the SUMP/OpenBench Logic Sniffer serial protocol.

## Capture hardware

TIM1 update events request DMA2 Stream 5, Channel 6 transfers from `GPIOA->IDR`
to a byte buffer. Each byte is one sample of GPIOA pins PA0-PA7. PA2/PA3 are
also used by USART2 for the ST-LINK virtual COM port, so their captured values
reflect serial traffic.

The maximum reported capture is 4096 samples. Without a trigger, DMA runs in
normal mode for exactly the requested number of samples and stops by itself,
so the buffer cannot be overwritten. When a trigger is configured, DMA uses a
larger circular buffer (3 × 4096 samples) to retain pre- and post-trigger
samples while software evaluates the trigger and stops the timer. The SUMP
divider is relative to the OLS driver's fixed 100 MHz reference clock
(`samplerate = 100 MHz / (divider + 1)`). The firmware converts it to TIM1
ticks using the active APB2 timer clock: with the default 16 MHz clock,
divider 99 (1 Msps) gives 16 ticks (`PSC = 0`, `ARR = 15`), and divider 999
(100 kSps) gives 160 ticks (`PSC = 0`, `ARR = 159`).

## SUMP serial protocol

USART2 uses 115200 baud, 8 data bits, no parity, and 1 stop bit. Its RX/TX
pins are PA3/PA2. The firmware responds to reset, ID, and metadata requests,
accepts divider and capture-size settings, supports up to four basic
mask/value trigger stages, and streams captured sample bytes in chronological
order. Trigger comparisons are level/value matches; edge and advanced trigger
modes are not implemented. XON/XOFF flow control is supported during capture
transmission.

Do not send debug log text over USART2 while connected to PulseView; the
protocol is binary. `Debug_Log()` remains available for use on a separate
debug transport.
