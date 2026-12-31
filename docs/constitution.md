# Constitution — STM32 Digital Logic Analyzer

Versión 1.1.0 · 2026-12-31

Reglas que toda spec, plan y cambio de código deben cumplir. Si algo choca con este documento, se consulta al autor o se cambia la propuesta.

## 1. Propósito y alcance

Firmware para STM32F411RE (NUCLEO-F411RE) que captura señales digitales y las envía a PulseView/sigrok mediante el protocolo SUMP (Openbench Logic Sniffer).

Dentro del alcance actual: muestreo por hardware (timer + DMA) de GPIOC, triggers básicos por máscara/valor y transporte por UART.

Fuera del alcance hasta que una spec lo apruebe: triggers por flanco o avanzados, RLE, USB, más de 8 canales y un driver propio de libsigrok.

## 2. Principios

1. **El hardware muestrea, la CPU no.** La captura se hace con timer + DMA, nunca con bucles o interrupciones por muestra.
2. **El manual manda.** Toda elección de timer, stream, canal, pin o reloj cita la sección del RM0383 o del datasheet que la justifica.
3. **Compatibilidad con PulseView.** El protocolo se implementa como lo espera el driver `ols` de libsigrok, sin extensiones propias.
4. **No anunciar lo que no se cumple.** Los metadatos (canales, memoria, frecuencia máxima) reflejan límites medidos en la placa.
5. **Medido antes que supuesto.** Una función está terminada cuando se ha verificado en hardware y queda anotado cómo.
6. **Simplicidad.** No se añaden capas ni abstracciones sin una spec que las necesite.

## 3. Restricciones técnicas

- Lenguaje C, framework STM32Cube (HAL), PlatformIO.
- Sin memoria dinámica. Buffers estáticos con tamaño definido por macros.
- El canal `n` de PulseView (n = 0..7) corresponde a `PCn`.
- PA2 y PA3 están ocupados por USART2; no sirven como entradas de usuario.
- PC13, PC14 y PC15 no se usan para captura: están conectados al botón B1 y al cristal de 32 kHz.
- UART del protocolo: 115200 8N1. Es un canal binario: **prohibido escribir logs en él**.
- Las ISR son cortas: actualizan contadores o flags. Lo compartido con ellas es `volatile`.
- Ningún error de HAL se ignora en silencio.

## 4. Arquitectura

| Módulo | Responsabilidad |
|---|---|
| `main.c` | Inicialización y bucle principal |
| `TIMER` | Reloj de muestreo (TIM1 en APB2) y divisor |
| `DMA_GPIO` | Entradas, buffer circular y DMA |
| `SUMP` | Protocolo, estado de captura y trigger |
| `LOGGER` | UART2 |

`SUMP` usa la captura solo a través de las cabeceras de `TIMER` y `DMA_GPIO`, sin tocar sus registros.

## 5. Calidad y flujo

- Flujo SDD: **spec → plan → tareas → implementación → verificación**. No se escribe código de una función sin spec aprobada.
- La lógica sin hardware (parseo de comandos, ventana de trigger) debe poder probarse en el PC.
- Ramas: `main` (estable y verificada en placa), `develop` (integración), `feat/*`, `fix/*`.
- Commits con prefijo `feat:`, `fix:`, `refactor:`, `docs:`, `test:`.

## 6. Incumplimientos conocidos (a 2026-12-27, rama `develop`)

Salen de leer el código y el RM0383, no de probar en placa.

1. La frecuencia máxima anunciada es el reloj del timer (16 MHz por defecto), no una frecuencia medida (principio 4). `MAX_FREQUENCY_SUMP` está definida y no se usa.
2. El trigger se evalúa por software muestra a muestra. A 16 MHz de CPU y 1 Msps hay 16 ciclos por muestra, previsiblemente insuficientes.
3. La recepción UART por sondeo puede perder bytes de comandos seguidos.
4. No hay pruebas automáticas.
5. `main` no contiene todavía el analizador.

Resuelto en spec 001: DMA1 no podía leer GPIOA; la captura usa ahora `TIM1_UP` con `DMA2_Stream5`, canal 6, y `TIM1` se relojea desde APB2.
La spec 003 mueve la captura a GPIOC (`PC0`–`PC7`) con el mismo timer y DMA; USART2 sigue en PA2/PA3.
