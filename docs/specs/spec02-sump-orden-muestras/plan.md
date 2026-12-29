# Plan 002 — Orden de muestras en el protocolo SUMP

Estado: propuesto, pendiente de aprobación · 2026-12-29
Spec: `spec.md`

## Módulos afectados

| Módulo | Cambio |
|---|---|
| `SUMP` (`src/SUMP.c`) | `SUMP_SendCapture` recorre la ventana de captura de la muestra más reciente a la más antigua y envía cada bloque en orden inverso. |
| `include/SUMP.h` | Sin cambios: la API pública no se modifica. |
| `DMA_GPIO`, `TIMER`, `LOGGER`, `main.c` | Sin cambios. |

## Periféricos y recursos

- Ningún periférico cambia. Se sigue usando USART2 a 115200 8N1, TIM1 como
  reloj de muestreo y DMA2 Stream 5 para capturar `GPIOA->IDR`.
- No se toca `platformio.ini`, pines, relojes ni interrupciones.
- Se añade un buffer estático de transmisión de `SUMP_UART_CHUNK_SIZE` bytes
  (64 B) en `SUMP.c` para invertir cada bloque antes de pasarlo a
  `HAL_UART_Transmit`. No hay memoria dinámica.

## Referencias

- Spec 002 (`spec.md`), R1–R7.
- Constitución, principio 3: el protocolo se implementa como lo espera el
  driver `ols` de libsigrok.
- libsigrok, `src/hardware/openbench-logic-sniffer/protocol.c`
  (`ols_receive_data`): el driver guarda cada muestra recibida en
  `raw_sample_buf[(limit_samples - num_samples) * unitsize]`, es decir,
  espera la muestra más reciente primero y la más antigua al final.
- Especificación SUMP (sump.org): `0x81` define el número de muestras totales
  (Read Count) y las posteriores al trigger (Delay Count); esa semántica no se
  modifica.

## Decisiones de diseño

1. **Invertir solo en el envío.** El DMA y el buffer de captura siguen
   almacenando las muestras en orden cronológico. La inversión se hace en
   `SUMP_SendCapture`, después de detener la captura, para no alterar la
   detección de trigger ni la contabilidad de muestras.
2. **Recorrido inverso seguro.** Se lleva un contador `samples_pending` que
   empieza en `requested_samples` y solo disminuye cuando un bloque se ha
   enviado. En cada iteración, la muestra física a enviar es
   `(capture_start_index + samples_pending - 1) % DMA_GPIO_BUFFER_SAMPLES`.
   Así se evita restar índices sin signo y se cubre el caso de ventana que
   cruza el final del buffer circular.
3. **Bloques contiguos hacia atrás.** El tamaño de cada bloque se limita a:
   - `samples_pending`,
   - `índice_físico + 1` (muestras disponibles hasta el inicio del buffer),
   - `SUMP_UART_CHUNK_SIZE`.
   Para cada bloque se copian las muestras en orden inverso al buffer de
   transmisión y se envía con `SUMP_Send`. Las muestras se invierten de una
   en una; no se altera el orden de los canales dentro de cada muestra.
4. **XON/XOFF sin cambios de semántica.** Antes de enviar cada bloque se
   atiende la pausa igual que hoy: mientras `flow_paused` esté activo se espera
   a XON. Tras enviar un bloque se sondea XOFF; si llega, se marca pausa y el
   siguiente bloque será el de las muestras inversas inmediatamente anteriores.
   Como `samples_pending` no cambia durante la pausa, no se duplican ni saltan
   muestras.
5. **Error de transmisión.** Si `SUMP_Send` falla, se conserva el
   comportamiento actual: estado a `SUMP_STATE_IDLE` y se devuelve el error HAL.

## Tareas previstas (se detallarán en `tasks.md`)

1. Adaptar `SUMP_SendCapture` al recorrido inverso con bloques y buffer de
   inversión.
2. Compilar con `pio run` y revisar warnings.
3. Verificar en placa CA2–CA7.
4. Actualizar documentación solo si alguna descripción del README queda
   desactualizada.

## Riesgos y mitigaciones

- **Off-by-one o subdesbordamiento** al recorrer la ventana hacia atrás y al
  cruzar el inicio del buffer circular. Mitigación: contador de pendientes,
  límite del bloque por `índice_físico + 1` y prueba con tamaños 4, 64 y 4096
  y con ventanas que crucen el final del buffer (CA4, CA5).
- **Duplicados o saltos al pausar con XOFF.** Mitigación: avanzar el contador
  solo tras transmitir correctamente el bloque y mantener la pausa antes de
  calcular el siguiente (CA6).
- **Sobrescritura del buffer por el DMA durante el envío.** No ocurre: el envío
  solo empieza tras `SUMP_StopAcquisition`; este riesgo ya está cubierto por la
  captura actual (CA2, CA7).
- **Coste de copiar cada bloque.** Despreciable frente a los ~5,5 ms que tarda
  un bloque de 64 bytes a 115200 baudios.
- **Verificación de la señal de prueba.** Una cuadrada periódica no revela la
  inversión temporal; hay que usar una señal asimétrica como indica CA2.
