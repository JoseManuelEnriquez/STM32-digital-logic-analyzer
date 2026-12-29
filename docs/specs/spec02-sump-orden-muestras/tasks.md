# Tareas 002 — Orden de muestras en el protocolo SUMP

Estado: pendiente de aprobación · 2026-12-29

- [x] **T1.** En `src/SUMP.c`, adaptar `SUMP_SendCapture` para recorrer la
  ventana de captura de la muestra más reciente a la más antigua, enviando
  bloques de hasta `SUMP_UART_CHUNK_SIZE` muestras. Añadir el buffer estático
  de transmisión y una función privada que invierta cada bloque. Mantener sin
  cambios la API pública y la semántica de XON/XOFF. Compilar con `pio run`.
- [x] **T2.** Verificar en PC CA1: `pio run` termina con `SUCCESS` y sin
  warnings nuevos en `SUMP.c`. Revisar que no quedan variables ni macros sin
  usar.
- [ ] **T3.** Verificar en placa CA2–CA5 con NUCLEO-F411RE, PulseView y una
  señal asimétrica (contador binario de 4 bits o pulsos únicos): captura sin
  trigger, captura con trigger y varios tamaños y posiciones de trigger.
  Anotar el resultado y la señal usada.
- [ ] **T4.** Verificar en placa CA6–CA7: pausa/reanudación con XOFF/XON y diez
  capturas alternando con y sin trigger. Anotar el resultado y la herramienta
  usada para enviar XOFF/XON.
- [x] **T5.** Revisar el README y la constitución; actualizar solo si alguna
  descripción contradice el nuevo orden de envío.

## Verificación

- **PC T1 (2026-12-29):** `pio run` con `%USERPROFILE%\.platformio\penv\Scripts\pio.exe` termina con `SUCCESS`; compila `SUMP.c` sin warnings. RAM 12 736 B, Flash 6 788 B.
- **PC T2 (2026-12-29):** compilación limpia (`pio run -t clean` y `pio run`) termina con `SUCCESS` sin warnings en ningún fichero del proyecto; RAM 12 736 B, Flash 6 788 B. CA1 cumplido en PC.
- **Documentación T5 (2026-12-29):** revisados `README.md` y `docs/constitution.md`; ninguno describe el orden de envío de muestras, así que no requieren cambios.
- **Placa (pendiente, autor):** T3–T4.
