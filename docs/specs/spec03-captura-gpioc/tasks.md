# Tareas 003 — Captura de GPIOC (PC0–PC7)

Estado: completada; CA1 verificado en PC y CA2–CA7 dados por buenos por el autor · 2026-12-31

- [x] **T1.** En `src/DMA_GPIO.c`, sustituir GPIOA por GPIOC: habilitar el
  reloj `GPIOCEN`, configurar PC0–PC7 como entradas con pull-down y usar
  `GPIOC->IDR` como origen de `DMA2_Stream5`. Actualizar los comentarios de
  `src/DMA_GPIO.c` e `include/DMA_GPIO.h`. Compilar con `pio run`.
- [x] **T2.** Actualizar `docs/constitution.md` (§1 y §3: `GPIOC` y canal `n`
  = `PCn`; PA2/PA3 siguen reservados para USART2) y `README.md` (diagrama,
  cableado de PC0–PC7 y 8 canales utilizables), sin reescribir las specs
  históricas 001/002. Revisar referencias vigentes a `GPIOA`/`PAn`.
- [x] **T3.** Verificar en PC CA1: `pio run -t clean` y `pio run` terminan
  con `SUCCESS` y sin warnings nuevos; anotar el resultado.
- [x] **T4.** Verificar en placa CA2–CA7 con NUCLEO-F411RE, PulseView y una
  fuente de 1 kHz conectada por turnos a PC0–PC7 en ST Morpho, sin shield.
  Anotar el resultado y la señal usada.

## Verificación

- **PC T1 (2026-12-31):** `pio run` termina con `SUCCESS`; recompila
  `DMA_GPIO.c` sin warnings. RAM 12 740 B, Flash 11 860 B.
- **PC T2 (2026-12-31):** actualizados `docs/constitution.md` (v1.1.0:
  GPIOC, canal `n` = `PCn`, PC13–PC15 fuera de captura y nota de la spec 003)
  y `README.md` (diagrama, tabla de PC0–PC7 con pines ST Morpho, 8 canales y
  aviso de A4/A5). Añadido comentario en `DMA_GPIO_Init()` sobre el reloj de
  GPIOA en `LOGGER`. Revisadas las referencias restantes: solo quedan en
  specs, planes y tareas históricas o de la propia spec 003. `pio run`
  termina con `SUCCESS` sin warnings; RAM 12 740 B, Flash 11 860 B.
- **PC T3 (2026-12-31):** `pio run -t clean` elimina `.pio/build` y
  `pio run` recompila todo el framework, HAL, `DMA_GPIO.c`, `LOGGER.c`,
  `SUMP.c`, `TIMER.c` y `main.c` con `SUCCESS` y sin warnings. RAM 12 740 B,
  Flash 11 860 B. CA1 cumplido en PC.
- **Placa T4 (2026-12-31, autor):** CA2–CA7 dados por buenos por el autor.
  No consta en esta conversación el detalle de las pruebas realizadas
  (señal, conexiones y resultados por canal).
