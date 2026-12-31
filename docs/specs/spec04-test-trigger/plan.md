# Plan 004 — Pruebas automáticas de SUMP_CheckTrigger

Estado: propuesto, pendiente de aprobación · 2026-12-31
Spec: `spec.md`

## Módulos afectados

| Módulo | Cambio |
|---|---|
| `test/test_sump_trigger/test_sump_trigger.c` | Nueva suite Unity: pruebas de `SUMP_HasTrigger`, `SUMP_CheckTrigger` y cálculo de configuración pre/post mediante `SUMP_HandleCommand`. |
| `test/stubs/` | Cabeceras mínimas de HAL (`stm32f4xx_hal.h`, `_uart.h`, `_dma.h`, `_tim.h`) para compilar `SUMP.c` en el PC sin el framework STM32. |
| `platformio.ini` | Añadir `[env:native]` para `pio test -e native` y el compilador de host. Requiere autorización expresa por cambiar `platformio.ini` y añadir una dependencia. |
| `test/README` | Instrucciones para ejecutar la suite en PC. |
| `src/SUMP.c`, `include/SUMP.h` | Sin cambios funcionales. Solo se tocará si la suite revela un defecto y el autor aprueba la corrección; las pruebas deben poder acceder al código real sin duplicarlo. |
| `docs/specs/spec04-test-trigger/`, `README.md` | Esta spec y plan; actualizar el README del proyecto solo si se documenta el comando de pruebas. |

## Entorno y recursos

- **Plataforma de test:** `platform = native` (ya instalada como plataforma de
  PlatformIO), framework de test Unity incluido en PlatformIO y compilador de
  host. En este equipo no hay `gcc` en `PATH` ni toolchain nativo instalado;
  el plan prevé `platform_packages = platformio/toolchain-gccmingw32` si el
  autor autoriza añadir la dependencia. Alternativa: usar un GCC de host ya
  instalado sin tocar `platformio.ini`, pero habría que disponer de él.
- **Sin periféricos ni recursos del STM32:** no se compila HAL ni CMSIS en el
  entorno nativo. La memoria y los buffers del test son estáticos o de pila;
  no se usa memoria dinámica.
- **Aislamiento:** `test_build_src = no` en `[env:native]` evita compilar
  `src/*.c` para STM32; el test incluye explícitamente `../../src/SUMP.c`.
  El entorno `genericSTM32F411RE` no cambia.

## Diseño de las pruebas

### Acceso al código real sin refactorizar

El test incluye directamente el archivo de producción:

```c
#include "../../src/SUMP.c"
```

Al estar en la misma unidad de traducción, puede llamar a las funciones
`static` `SUMP_HasTrigger` y `SUMP_CheckTrigger` y preparar sus variables
`static` (`requested_samples`, `post_trigger_samples`, `trigger_masks`,
`trigger_values`, `trigger_stage_count`, `trigger_fire_stage`,
`trigger_fire_configured`, `trigger_current_stage`, `trigger_found`,
`capture_start_index`, `capture_end_index`) sin cambiar la API ni añadir
código de producción. Los stubs de `test/stubs/` sustituyen las cabeceras HAL
y el test define implementaciones vacías de `HAL_UART_*`, `TIMER_*` y
`DMA_GPIO_*` para satisfacer el enlazador.

Esto evita un refactor de `SUMP.c` antes de saber si hay un fallo y garantiza
que las pruebas ejercitan la implementación real. Si el acoplamiento con los
stubs crece o impide probar el trigger con claridad, se valorará extraer la
lógica de trigger a un módulo puro en una tarea aparte, no dentro de esta.

### Preparación de cada test

- Un `setUp()` de Unity deja el estado estático en valores deterministas
  (por ejemplo `requested_samples = 4096U`, `post_trigger_samples = 4096U`,
  máscaras y valores a cero y todos los flags a cero) sin llamar a DMA,
  timer ni UART reales.
- Para las pruebas de cálculo de pre/post se envían los 5 bytes del comando
  `0x81` a `SUMP_HandleCommand` y se comprueban `requested_samples` y
  `post_trigger_samples`, incluyendo el redondeo a grupos de 4, el límite de
  4096 y el recorte de `post` a `requested`.
- Para las pruebas de trigger se configuran directamente los campos de
  trigger (o se envían los comandos `0xC0`–`0xCE`) y se llama a
  `SUMP_CheckTrigger(indice, muestra)`.

### Casos que debe cubrir la suite

1. **`SUMP_HasTrigger`:**
   - sin etapa final configurada o con etapa final fuera de `stage_count` →
     no hay trigger;
   - todas las máscaras hasta la etapa final con bits bajos a cero → no hay
     trigger;
   - una máscara con algún bit en los 8 canales → hay trigger;
   - máscara con bits solo por encima del canal 7 → no hay trigger.
2. **Configuración pre/post (comando 0x81):**
   - `read_groups = 25`, `post_groups = 7` → `requested = 100`,
     `post = 28` y `pre = 72` (se comprueba el efecto en
     `SUMP_CheckTrigger` para un trigger en `T = 150`: inicio 78, fin 178);
   - valor máximo de `read` → `requested` limitado a 4096;
   - `post` mayor que `requested` → recortado a `requested`;
   - `post == requested` → `pre = 0` y un trigger en `T = 0` fija
     `[0, requested)`.
3. **Historial previo:**
   - con `requested = 100`, `post = 28` (`pre = 72`), una muestra
     coincidente en `T = 71` no dispara;
   - la misma muestra en `T = 72` dispara con inicio 0 y fin 100;
   - una muestra coincidente en `T = 150` dispara con inicio 78 y fin 178.
4. **Máscara y valor:**
   - muestra con `(sample & mask) == (value & mask)` → dispara;
   - un bit enmascarado distinto del valor → no dispara;
   - bits fuera de la máscara con valor distinto → ignorados;
   - `mask == 0` en la etapa activa y sin otra máscara válida → no dispara.
5. **Etapas:**
   - etapa 0 coincidente avanza a etapa 1 sin fijar ventana ni
     `trigger_found`;
   - etapa 1 coincidente con `fire_stage = 1` fija la ventana usando el
     índice de esa segunda muestra;
   - una muestra que no coincide en una etapa no avanza la etapa.
6. **Trigger fijado:**
   - tras un disparo, otra muestra coincidente en un índice posterior no
     modifica `capture_start_index`, `capture_end_index` ni `trigger_found`.
7. **Prueba de mutación (verificación, no se deja en el repo):**
   - cambiar temporalmente `samples_before_trigger = requested_samples -
     post_trigger_samples` por una suma u otro valor debe hacer fallar los
     tests de ventana;
   - cambiar la comparación de máscara/valor por una igualdad sin máscara o
     por `true` debe hacer fallar los tests de detección;
   - restaurar `SUMP.c` y volver a ejecutar la suite en verde.

## Decisiones de diseño

1. **Probar el `SUMP.c` real, no una copia.** Se incluye el `.c` de
   producción en la unidad de traducción del test; los únicos dobles son los
   periféricos/HAL que no intervienen en la lógica de trigger.
2. **No extraer todavía un módulo de trigger.** La spec pide comprobar la
   función actual; un refactor añade riesgo y cambio de arquitectura sin
   necesidad. Solo se considerará si el acoplamiento lo exige.
3. **Semántica fijada explícitamente.** `post_trigger_samples` es el número
   de muestras desde la muestra del trigger (incluida) hasta el final de la
   ventana; `pre = requested - post`. Los tests documentan y protegen esa
   convención.
4. **Entorno nativo mínimo.** Solo se añade `[env:native]` y los stubs
   necesarios; el entorno de firmware y `platformio.ini` del STM32 no se
   modifican en su configuración de compilación.
5. **Verificación de que los tests muerden.** Además de pasar en verde, se
   comprueba con una mutación temporal que la suite falla al romper el
   cálculo pre/post o la comparación de trigger (R7/CA5).

## Tareas previstas (se detallarán en `tasks.md`)

1. Añadir `[env:native]` y la configuración mínima de test a `platformio.ini`,
   previa autorización del autor, y crear los stubs HAL necesarios.
2. Implementar la suite Unity con los casos de `SUMP_HasTrigger`,
   configuración pre/post, ventana, máscara/valor, etapas y trigger fijado.
3. Ejecutar `pio test -e native` y corregir solo los problemas del arnés de
   test; si aparece un defecto real de `SUMP_CheckTrigger`, documentarlo y
   pedir decisión antes de cambiar producción.
4. Hacer la prueba de mutación temporal de la fórmula y de la comparación,
   restaurar `SUMP.c` y volver a pasar la suite.
5. Verificar que `pio run` para `genericSTM32F411RE` sigue compilando con
   `SUCCESS` y sin warnings nuevos; actualizar `test/README` y `tasks.md`.

## Riesgos y mitigaciones

- **Stubs incompletos o deriva con HAL:** se limitan a los tipos y funciones
  usados por `SUMP.c`; `pio run` sigue comprobando el firmware real con HAL.
  Cualquier cambio de firmas en `SUMP.h`/HAL que rompa el test se detecta al
  ejecutar la suite.
- **Incluir un `.c` en el test puede ocultar errores de enlazado:** el test
  define stubs de todas las funciones externas referenciadas por `SUMP.c`;
  el enlazador falla si falta alguna, y el firmware se compila por separado.
- **Tests que pasan siempre:** se mitiga con casos negativos (no debe
  disparar) y con la prueba de mutación de CA5.
- **Interpretación de `post_trigger_samples`:** si el autor confirma que
  debe excluir la muestra del trigger, esta spec fija la convención actual y
  la corrección se hará en una spec aparte.
- **Dependencia de compilador nativo en Windows:** si no se autoriza
  `platformio/toolchain-gccmingw32`, se buscará un GCC ya instalado en el
  equipo; sin compilador de host no se puede cumplir CA1 y se detiene la
  implementación.
