# Tareas 004 — Pruebas automáticas de SUMP_CheckTrigger

Estado: completada; CA1–CA6 verificados en PC · 2026-12-31

- [x] **T1.** Añadir `[env:native]` a `platformio.ini` con Unity,
  `test_build_src = no`, `platformio/toolchain-gccmingw32` e includes para
  `test/stubs` e `include`. Crear los stubs mínimos
  `stm32f4xx_hal.h`, `_uart.h`, `_dma.h` y `_tim.h`. Verificar que PlatformIO
  instala el entorno nativo.
- [x] **T2.** Crear `test/test_sump_trigger/test_sump_trigger.c` con las
  pruebas de `SUMP_HasTrigger`, configuración pre/post del comando `0x81`,
  ventana pre/post de `SUMP_CheckTrigger`, máscara/valor, historial previo,
  etapas y trigger fijado. Incluir `src/SUMP.c` real y definir los dobles de
  HAL/UART/TIMER/DMA necesarios para enlazar.
- [x] **T3.** Ejecutar `pio test -e native` y corregir solo el arnés de test.
  Si aparece un defecto real de `SUMP_CheckTrigger`, anotarlo y detenerse
  para pedir autorización antes de modificar la lógica de producción.
- [x] **T4.** Verificar CA5 con mutaciones temporales de la resta pre/post y
  de la comparación de máscara/valor: la suite debe fallar; restaurar
  `src/SUMP.c` y comprobar que vuelve a pasar.
- [x] **T5.** Verificar CA6 con `pio run` para `genericSTM32F411RE` sin
  warnings nuevos, actualizar `test/README` con el comando de ejecución y
  cerrar la verificación en `tasks.md`.

## Verificación

- **PC T1 (2026-12-31):** añadido `[env:native]` con
  `platformio/toolchain-gccmingw32`, Unity, `test_build_src = no` e includes
  `test/stubs`/`include`; creados los 4 stubs HAL. `pio pkg install -e native`
  instala `toolchain-gccmingw32 @ 1.50100.0` correctamente.
- **PC T2 (2026-12-31):** creada la suite Unity con 8 tests que incluyen
  `src/SUMP.c` real y definen dobles de HAL/UART/TIMER/DMA; cubre
  `SUMP_HasTrigger`, comando `0x81`, ventana pre/post, máscara/valor,
  historial previo, etapas, trigger fijado y caso `post == requested`.
- **PC T3 (2026-12-31):** primera ejecución falló por dos errores del arnés
  (etapa final 2 con `stage_count = 2` y `capture_end_index` sin inicializar
  tras cambiar `requested_samples`); corregidos en el test, sin tocar
  `SUMP.c`. Añadido `scripts/native_toolchain.py` para poner en `PATH` el
  `bin` de `toolchain-gccmingw32`. `pio test -e native` pasa los 8 tests:
  8 succeeded, 0 failed. CA1 cumplido.
- **PC T4 (2026-12-31):** mutación 1, cambio de `-` a `+` en
  `samples_before_trigger`: 6 tests fallan (ventana y detección). Mutación 2,
  sustituir la comparación con máscara por `sample != value`: 3 tests fallan
  (bits fuera de máscara y etapas). Restaurado `src/SUMP.c` (sin diferencias
  frente a HEAD): `pio test -e native` vuelve a pasar los 8 tests.
  CA5 cumplido.
- **PC T5 (2026-12-31):** añadido `[platformio] default_envs =
  genericSTM32F411RE` para que `pio run` compile solo el firmware STM32 y
  `test_ignore = *` en ese entorno para que no ejecute los tests nativos.
  `pio run` termina con `SUCCESS` (RAM 12 740 B, Flash 11 860 B) sin warnings
  nuevos; `pio test -e native` pasa los 8 tests (8 succeeded). Actualizado
  `test/README` con el comando de ejecución. CA6 cumplido.
