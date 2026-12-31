# Spec 004 — Pruebas automáticas de SUMP_CheckTrigger

Estado: aprobada · 2026-12-31
Origen: duda del autor sobre el cálculo de la ventana pre/post-trigger y la
detección de muestras de trigger; constitución §5 (lógica de trigger
comprobable en PC) y §6.4 (no hay pruebas automáticas).

## Problema

`SUMP_CheckTrigger` decide si una muestra dispara el trigger y fija los
índices de inicio y fin de la ventana que se envía al host. No existe ninguna
prueba automática que compruebe:

- que las muestras previas y posteriores se calculan a partir de
  `requested_samples` y `post_trigger_samples`;
- que la máscara y el valor de la etapa comparan solo los bits habilitados;
- que una muestra solo se considera trigger si existe configuración válida,
  hay historial previo suficiente y coinciden máscara y valor;
- que el trigger no se vuelve a calcular una vez encontrado;
- que la selección de etapas avanza y dispara en la etapa configurada.

Un error en esta lógica puede enviar una ventana desplazada, con un número
incorrecto de muestras antes o después del trigger, o disparar con una muestra
que no cumple la condición configurada.

## Objetivo

Disponer de una suite de pruebas unitarias en el PC que ejecute el código real
de `SUMP_CheckTrigger` y de la lógica de trigger de `SUMP.c`, y que detecte
errores en el cálculo pre/post y en la comparación de muestras, sin necesitar
la NUCLEO-F411RE.

## Requisitos

- **R1.** Las pruebas se ejecutan en el PC con PlatformIO y el código de
  `src/SUMP.c` real, sin copiar ni reimplementar la lógica en el test. Solo se
  sustituyen HAL, UART, DMA y TIMER por dobles de prueba.
- **R2.** Se comprueba el cálculo de pre y post a partir de los comandos SUMP:
  `pre = requested_samples - post_trigger_samples`, con `requested_samples`
  en múltiplos de 4 y `post_trigger_samples` limitado a `requested_samples`.
- **R3.** Para un trigger en el índice `T` con historial suficiente:
  `capture_start_index = T - pre` y
  `capture_end_index = capture_start_index + requested_samples`. La ventana
  contiene exactamente `requested_samples` muestras; el trigger ocupa la
  posición `pre` de la ventana.
- **R4.** Si `T < pre`, la muestra no dispara aunque coincida; si `T >= pre`
  y coincide, dispara. Un trigger fijado no se desplaza al llegar otra muestra
  coincidente.
- **R5.** La comparación de una muestra usa solo los bits habilitados:
  `(sample & mask) == (value & mask)`. Los bits fuera de la máscara se
  ignoran y se comparan los valores después de aplicar la máscara.
- **R6.** No hay trigger si no hay etapa final configurada, si la etapa final
  no es válida o si todas las máscaras hasta la etapa final son cero en los
  8 canales. Las etapas intermedias avanzan al coincidir y la captura se
  dispara al coincidir la etapa final, usando la muestra de esa etapa para
  el cálculo de la ventana.
- **R7.** La suite debe fallar si se altera la fórmula pre/post o la
  comparación de máscara/valor; no basta con que pase con una implementación
  siempre verdadera o siempre falsa.
- **R8.** No cambia el comportamiento del firmware ni el protocolo SUMP. Los
  stubs y las pruebas no se compilan en el entorno STM32; `pio run` sigue
  compilando el firmware sin warnings nuevos.

## Criterios de aceptación (en PC)

- [ ] **CA1.** `pio test -e native` ejecuta la suite y termina con todos los
  tests en verde.
- [ ] **CA2.** La suite incluye casos de ventana pre/post con trigger en el
  primer índice posible, con historial intermedio y con `post` igual que
  `requested`; en todos se comprueban `capture_start_index`,
  `capture_end_index` y la posición relativa del trigger.
- [ ] **CA3.** La suite incluye casos de muestra que coincide, que no coincide
  por un bit enmascarado, que coincide con bits fuera de la máscara distintos,
  y de máscara cero; el resultado de disparo es el esperado en cada caso.
- [ ] **CA4.** La suite comprueba las etapas intermedias y la etapa final, y
  que tras disparar no se recalcula la ventana con otra muestra coincidente.
- [ ] **CA5.** Al alterar temporalmente la resta pre/post o la comparación de
  máscara/valor en `SUMP.c`, al menos un test falla; al restaurar el código,
  la suite vuelve a pasar.
- [ ] **CA6.** `pio run` para `genericSTM32F411RE` termina con `SUCCESS` y sin
  warnings nuevos.

## Fuera de alcance

- Probar el DMA, el timer, la UART, la placa o el protocolo SUMP completo.
- Cambiar la semántica de `post_trigger_samples` o el orden de envío.
- Añadir triggers por flanco, filtros, RLE o más de 4 etapas.
- Configurar integración continua o instalar un framework de test externo.
- Corregir un fallo de `SUMP_CheckTrigger` sin autorización: si la suite
  detecta uno, se anota y se decide antes de tocar la lógica de producción.

## Riesgos a resolver en el plan

- **Funciones estáticas y dependencias HAL:** `SUMP_CheckTrigger` y
  `SUMP_HasTrigger` son `static` y `SUMP.c` depende de HAL, DMA y TIMER. El
  plan debe indicar cómo compilar el archivo real en el PC sin arrastrar el
  framework STM32 ni duplicar la lógica.
- **Entorno nativo en Windows:** hace falta un entorno PlatformIO `native` y
  un compilador de host; el proyecto actual no tiene ninguno configurado.
  Añadir el entorno o una dependencia a `platformio.ini` requiere
  autorización del autor.
- **Semántica de pre/post:** la suite fijará la fórmula y la convención
  actuales (la muestra del trigger ocupa la posición `pre` de la ventana, con
  `post` muestras desde ella hasta el final). Si el autor espera que `post`
  cuente muestras estrictamente posteriores, habrá que abrir una corrección
  aparte.
- **Tests que no detectan errores:** hay que verificar con una mutación
  temporal de la fórmula y de la comparación que la suite falla (R7/CA5).

## Necesario para verificar

PC con PlatformIO y compilador de host; no se necesita hardware.
