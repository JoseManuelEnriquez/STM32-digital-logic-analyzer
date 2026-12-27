# Tareas 001 — Captura de GPIOA mediante DMA2

Estado: implementación completada; CA1 verificado en PC, CA2–CA7 pendientes en placa.

- [x] **T1.** Renombrar `TIMER4` a `TIMER` y crear `include/TIMER.h` / `src/TIMER.c` con TIM1, reloj APB2 y divisor `ticks = reloj_timer * (divider + 1) / 100 MHz` (referencia fija del driver `ols`). Compila.
- [x] **T2.** Migrar `DMA_GPIO` a DMA2 Stream 5, canal 6, reloj DMA2, NVIC e IRQ `DMA2_Stream5_IRQHandler`.
- [x] **T3.** Añadir a `DMA_GPIO_Start` el modo normal/circular, contabilidad correcta de callbacks y parada segura.
- [x] **T4.** Actualizar `SUMP` y `main.c` a la nueva API; captura sin trigger sin escaneo de muestras y metadatos usando `TIMER_GetClockHz()`.
- [x] **T5.** Actualizar `README.md`, `docs/constitution.md` y renombrar `spec.mc` a `spec.md`.
- [x] **T6.** Verificar CA1 con `pio run` sin warnings nuevos.
- [ ] **T7.** Verificar en placa CA2–CA7 con NUCLEO-F411RE, PulseView y fuente de 1 kHz.

## Verificación

- **PC (2026-12-27):** `pio run` termina con `SUCCESS`; compilan `TIMER.c`, `DMA_GPIO.c`, `SUMP.c`, `LOGGER.c` y `main.c` sin warnings. RAM 12 672 B, Flash 6 788 B tras la corrección del divisor. CA1 cumplido en PC.
- **Placa (2026-12-27, prueba del autor):** la captura funciona, pero al pedir 1 Msps en PulseView las señales se comprimen: frecuencia efectiva de muestreo 160 kHz (16 MHz / 100). Causa: el driver `ols` calcula el divisor con referencia de 100 MHz (envía divider 99 para 1 Msps), y la primera versión del firmware usaba `ticks = divider + 1` (100 ticks). Corregido a `ticks = reloj_timer * (divider + 1) / 100 MHz`.
- **Placa (2026-12-27, prueba del autor tras corrección):** captura y frecuencias correctas en PulseView con ~1 % de error, aceptado por el autor.
- **Placa (pendiente):** completar y anotar CA4–CA7 si no se han verificado individualmente.
