# Spec 002 — Orden de muestras en el protocolo SUMP

Estado: propuesta · 2026-12-29
Origen: prueba en placa del autor; comportamiento del driver `ols` de libsigrok.

## Problema

El firmware envía las muestras capturadas en orden cronológico: de la más
antigua a la más reciente. El driver `ols` de libsigrok espera lo contrario,
porque el Openbench Logic Sniffer real transmite su buffer de muestras al revés
(la más reciente primero) y el driver se encarga de invertirlas al recibirlas.
Como resultado, PulseView muestra las capturas espejadas en el tiempo, tanto en
capturas sin trigger como con trigger.

## Objetivo

Que PulseView muestre cada captura en el orden temporal correcto sin cambiar el
driver ni el formato de los datos.

## Requisitos

- **R1.** El firmware transmite las muestras de cada captura de la más reciente
  a la más antigua: empieza por la última muestra de la ventana y termina por la
  primera.
- **R2.** Se aplica a toda captura: con y sin trigger, y a cualquier tamaño
  solicitado por el host (múltiplo de 4 según SUMP) hasta el máximo anunciado.
- **R3.** La ventana de muestras no cambia, solo su orden de envío. En una
  captura con trigger, la primera muestra enviada es el final de la ventana
  post-trigger y la última es el inicio de la ventana pre-trigger.
- **R4.** Se invierte el orden de las muestras, no la correspondencia de
  canales: el canal `n` sigue siendo `PAn` y cada muestra conserva sus 8 bits.
- **R5.** El número total de bytes enviados sigue siendo el número de muestras
  solicitadas.
- **R6.** XON/XOFF sigue funcionando durante el envío: la pausa puede ocurrir en
  cualquier punto y, al reanudar, la transmisión continúa por la muestra
  inversa siguiente sin duplicar ni saltar ninguna.
- **R7.** No cambian metadatos, ID, divisor, configuración de trigger ni
  detección de trigger.

## Criterios de aceptación (en placa)

- [ ] **CA1.** El proyecto compila con `pio run` sin warnings nuevos.
- [ ] **CA2.** En una captura sin trigger con una señal asimétrica en el tiempo
  (por ejemplo, un contador binario de 4 bits en varias entradas o un pulso
  único), PulseView muestra la secuencia en su orden cronológico real. Una
  señal cuadrada periódica no sirve para detectar la inversión.
- [ ] **CA3.** En una captura con trigger de nivel, la marca de trigger de
  PulseView cae sobre la muestra que cumple la condición configurada, con las
  muestras anteriores a la marca y las posteriores después.
- [ ] **CA4.** El orden es correcto en capturas sin trigger de varios tamaños,
  desde 4 muestras hasta 4096.
- [ ] **CA5.** El orden es correcto en capturas con trigger en varias posiciones
  del trigger (mayoría de muestras previas, mitad y mayoría de posteriores).
- [ ] **CA6.** Una pausa XOFF durante el envío y su posterior XON no pierden ni
  duplican muestras; la captura llega completa y en orden.
- [ ] **CA7.** Diez capturas seguidas, alternando con y sin trigger, llegan
  completas y bien ordenadas sin reiniciar la placa.

## Fuera de alcance

- RLE, filtros, multiplexado, más de 8 canales y grupos de canales adicionales.
- Triggers por flanco y triggers avanzados.
- Recepción UART por sondeo y pérdida de comandos.
- Metadatos de frecuencia máxima.
- Modificar el driver `ols` o usar extensiones propias del protocolo SUMP.
- El resto de incumplimientos conocidos de la constitución, sección 6.

## Riesgos a resolver en el plan

- El recorrido inverso de la ventana debe evitar desbordamientos de índices sin
  signo y condiciones de parada ambiguas al llegar a la primera muestra.
- Al invertir el envío, los bloques deben respetar la contigüidad del buffer
  circular y el límite máximo por bloque usado para atender XON/XOFF.
- Una pausa XOFF debe reanudarse exactamente en la muestra inversa siguiente,
  sin repetir ni saltar bytes.

## Necesario para verificar

NUCLEO-F411RE, PulseView y una fuente de señal asimétrica en el tiempo (un
contador binario de 4 bits o pulsos con intervalos distintos) a 3,3 V con masa
común. Para CA6, una herramienta capaz de enviar XOFF (0x13) y XON (0x11) por el
puerto serie durante la transmisión.
