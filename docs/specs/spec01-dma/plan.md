# Plan 001 — Captura de GPIOA mediante DMA2

Estado: implementado, pendiente de verificación en placa · 2026-12-27
Spec: `spec.md`

## Módulos afectados

| Módulo | Cambio |
|---|---|
| `TIMER` (sustituye a `TIMER4`) | Reloj de muestreo con `TIM1`, reloj APB2 y corrección del divisor |
| `DMA_GPIO` | Transferencias con `DMA2_Stream5`, modo normal/circular y contabilidad de callbacks |
| `SUMP` | Arranque según trigger, espera sin escaneo en modo normal, metadatos con reloj del timer |
| `main.c` | Inicialización con `TIMER_Init()` |
| `docs/constitution.md`, `README.md` | Reflejar TIM1 + DMA2 y el comportamiento de captura |

## Periféricos y recursos

- **Captura**: `GPIOA->IDR` (8 bits bajos, PA0–PA7) → buffer en SRAM mediante DMA.
- **Timer**: `TIM1` (APB2), evento de actualización `TIM1_UP` → `DMA2_Stream5`, canal 6.
  - RM0383, tabla 28 «DMA2 request mapping (STM32F411xC/E)», pág. 171: `TIM1_UP` está en Stream 5, canal 6.
  - RM0383, tabla 27 «DMA1 request mapping», pág. 171: no hay petición de GPIO en DMA1; DMA1 no tiene acceso a GPIOA por su puerto periférico (nota de arquitectura del sistema DMA).
  - RM0383, capítulo RCC: reloj de temporizadores de APB2 = PCLK2 si el prescaler APB2 es 1; PCLK2 × 2 en caso contrario.
  - RM0383, sección de `TIM1` (timer avanzado): petición DMA por evento de actualización mediante `TIM_DIER.UDE`.
- **UART**: USART2 en PA2/PA3, sin cambios.
- **Entradas de usuario**: PA0, PA1, PA4–PA7, sin cambios.
- **Reloj del sistema**: sin cambios (`HAL_Init()`, HSI 16 MHz).
- **`platformio.ini`**: sin cambios.

## Decisiones de diseño

1. **Módulo `TIMER` genérico**: API pública `TIMER_Init`, `TIMER_SetDivider`,
   `TIMER_Start`, `TIMER_Stop` y `TIMER_GetClockHz`. Internamente usa TIM1.
   `SUMP` sigue sin tocar registros de timer ni RCC.
2. **Divisor correcto**: el driver `ols` de libsigrok usa una referencia fija de
   100 MHz (`CLOCK_RATE`) para calcular `divider = 100 MHz / frecuencia_deseada - 1`,
   no la frecuencia anunciada en metadatos. El timer debe contar
   `ticks = reloj_timer * (divider + 1) / 100 MHz` por muestra, con redondeo.
   Con 16 MHz: 1 Msps (divider 99) → 16 ticks (`PSC = 0`, `ARR = 15`);
   100 kSps (divider 999) → 160 ticks (`PSC = 0`, `ARR = 159`).
   El reparto entre PSC y ARR mantiene el redondeo existente.
   (Corregido tras prueba en placa: la primera versión usó `ticks = divider + 1`
   y produjo 160 kHz al pedir 1 Msps.)
3. **Sobrescritura**: para capturas sin trigger se usa DMA en **modo normal** con
   longitud `requested_samples`; el DMA se detiene al completar la transferencia,
   no sobrescribe el buffer y no hace falta que la CPU escanee muestras.
   Para capturas con trigger se conserva el buffer circular de 3×4096 muestras.
4. **Contabilidad de callbacks**: en modo normal, `Complete` fija
   `completed_samples = normal_transfer_samples` y `HalfComplete` no suma; en modo
   circular, ambos suman `DMA_GPIO_BUFFER_SAMPLES / 2`. Los flags DMA se limpian al
   arrancar (ya lo hace `HAL_DMA_Start_IT`).
5. **Parada segura**: `DMA_GPIO_Stop` devuelve `HAL_OK` si el stream ya está en
   `HAL_DMA_STATE_READY` (transferencia normal terminada) para no convertir el fin
   de captura en error.

## Riesgos y mitigaciones

- **API de DMA cambia** (`DMA_GPIO_Start(samples, mode)`): único consumidor es `SUMP`.
- **TIM1 es avanzado**: no se usan canales ni salidas; solo update event + DMA, no
  requiere `BDTR`/MOE. Confirmar en placa CA2/CA3.
- **Trigger circular**: sigue evaluándose por software; fuera de alcance de esta spec.
- **UART por sondeo**: fuera de alcance; si CA2/CA6 fallan por pérdida de comandos,
  abrir nueva spec.
- **Metadatos de frecuencia máxima**: siguen anunciando el reloj del timer (16 MHz),
  no una frecuencia medida; fuera de alcance de esta spec.
