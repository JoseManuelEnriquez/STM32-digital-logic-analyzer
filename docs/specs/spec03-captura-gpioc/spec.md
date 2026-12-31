# Spec 003 — Captura de GPIOC (PC0–PC7)

Estado: aprobada · 2026-12-31
Origen: petición del autor (2026-12-31); RM0383, DS10314 Rev 8 y UM1724 Rev 17.

## Problema

El puerto A comparte PA2 y PA3 con USART2, por lo que solo 6 de sus 8
canales bajos son entradas de usuario (PA0, PA1 y PA4–PA7). Se quiere un
puerto alternativo que permita aprovechar los 8 canales sin cambiar el
formato de muestra.

En la NUCLEO-F411RE (STM32F411RET6, LQFP64):

- El puerto D solo tiene PD2; el resto de PD0–PD7 no está disponible en
  este encapsulado.
- El puerto B pierde PB11 y tiene PB3 unido al SWO del ST-LINK por defecto
  (SB15 ON).
- El puerto C expone PC0–PC12 libres en el conector ST Morpho; PC13 está
  conectado al botón B1 y PC14/PC15 al cristal de 32 kHz. Los 8 bits bajos,
  PC0–PC7, son contiguos, accesibles y no tienen conflicto con la
  configuración actual (USART2 en PA2/PA3, SWD en PA13/PA14, LED en PA5).

## Objetivo

Que la captura del analizador se realice sobre las 8 entradas PC0–PC7 del
puerto C, con el mismo funcionamiento de muestreo, disparo y envío SUMP,
sin ocupar pines usados por la UART ni por la depuración.

## Requisitos

- **R1.** Las muestras de los 8 bits bajos de `GPIOC->IDR` se transfieren
  por DMA2, disparado por TIM1, sin intervención de la CPU por muestra.
- **R2.** El canal `n` de PulseView (n = 0..7) corresponde a `PCn`. Las 8
  entradas PC0–PC7 son utilizables y cada una aparece únicamente en su canal.
- **R3.** Los metadatos SUMP siguen anunciando 8 canales, ahora todos
  utilizables.
- **R4.** Se mantiene la frecuencia de muestreo pedida por PulseView hasta
  1 Msps, así como el tamaño máximo de captura de 4096 muestras.
- **R5.** No cambian el orden de envío de las muestras, la captura con y sin
  trigger, la ventana pre/post-trigger, la detección de errores DMA ni el
  protocolo SUMP.
- **R6.** USART2 permanece en PA2/PA3 para el transporte con el ST-LINK;
  PA0/PA1/PA4–PA7 dejan de configurarse como entradas de captura.
- **R7.** No se usan PC13, PC14 ni PC15, ni se modifica ningún puente de
  soldadura de la placa.

## Criterios de aceptación (en placa)

- [ ] **CA1.** El proyecto compila con `pio run` sin warnings nuevos.
- [ ] **CA2.** Una captura de 4096 muestras a 1 Msps termina y aparece en
  PulseView, sin entrar en `DMA_GPIO_Error` ni en `Error_Handler`.
- [ ] **CA3.** Una señal de 1 kHz conectada por turnos a cada una de las 8
  entradas PC0–PC7 aparece en el canal correcto (0 a 7) y no en los demás.
- [ ] **CA4.** Con la señal de 1 kHz en una entrada, cada periodo mide
  1000 muestras ±2 % a 1 Msps y 100 muestras ±2 % a 100 kSps.
- [ ] **CA5.** No hay saltos ni periodos cortados dentro de una captura, y
  la captura con trigger de nivel sigue funcionando.
- [ ] **CA6.** Diez capturas seguidas, alternando con y sin trigger, llegan
  completas y con los canales correctos sin reiniciar la placa.
- [ ] **CA7.** La UART con el ST-LINK (PA2/PA3) sigue respondiendo durante
  todo el proceso; el LED de usuario (PA5) y los pines de A no interfieren
  con la captura.

## Fuera de alcance

- Más de 8 canales o habilitar PC8–PC12 en esta spec.
- Usar PC13–PC15 o retirar/modificar componentes o puentes de soldadura
  (botón B1, cristal X2, SWO de PB3).
- Cambiar el puerto de captura a D, B o A.
- Cambiar TIM1, DMA2 Stream 5, el flujo de trigger, RLE, la recepción UART
  por sondeo, los metadatos de frecuencia máxima o las pruebas automáticas.
- Modificar el driver `ols` o el protocolo SUMP.

## Riesgos a resolver en el plan

- **Acceso DMA a GPIOC:** confirmar que el puerto C, en AHB1, se lee por el
  mismo `DMA2_Stream5` (petición `TIM1_UP`) que ya funciona con GPIOA, y
  habilitar `GPIOCEN` sin dejar sin reloj a GPIOA para USART2.
- **Pines compartidos con Arduino:** PC0 y PC1 comparten A4/A5 por SB51/SB56;
  documentar que la verificación se hace en ST Morpho y sin shield que
  cargue esas líneas.
- **Mapeo de canales y documentación:** actualizar constitución (§1 y §3:
  `PCn` en lugar de `PAn`), README y referencias de `DMA_GPIO`, una vez
  aprobada esta spec y con autorización para modificar la constitución.
- **Configuración eléctrica:** PC0–PC7 como entradas con pull-down, igual que
  el puerto A, y verificar que las 8 entradas son accesibles en el conector
  ST Morpho (CN7 y CN10).

## Necesario para verificar

NUCLEO-F411RE, PulseView y una fuente de señal de 1 kHz a 3,3 V (generador u
otra placa, con masa común), además de cables para conectar a PC0–PC7 en el
conector ST Morpho.
