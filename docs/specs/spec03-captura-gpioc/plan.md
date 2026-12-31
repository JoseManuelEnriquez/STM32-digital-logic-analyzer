# Plan 003 — Captura de GPIOC (PC0–PC7)

Estado: aprobado · 2026-12-31
Spec: `spec.md`

## Módulos afectados

| Módulo | Cambio |
|---|---|
| `DMA_GPIO` (`src/DMA_GPIO.c`, `include/DMA_GPIO.h`) | Configurar PC0–PC7 como entradas y leer `GPIOC->IDR` en lugar de `GPIOA->IDR`; habilitar el reloj de GPIOC; actualizar comentarios y Doxygen. |
| `SUMP` (`src/SUMP.c`) | Sin cambios funcionales: sigue enviando muestras de 8 bits y anunciando 8 canales. |
| `TIMER` (`src/TIMER.c`, `include/TIMER.h`) | Sin cambios: TIM1 y su reloj APB2 se mantienen. |
| `LOGGER` (`src/LOGGER.c`, `include/LOGGER.h`) | Sin cambios: USART2 sigue en PA2/PA3 y su `HAL_UART_MspInit` mantiene el reloj de GPIOA. |
| `main.c`, `platformio.ini` | Sin cambios. |
| `docs/constitution.md`, `README.md` | Actualizar el mapeo de canales de `PAn` a `PCn`, la tabla de cableado y el diagrama de captura; requiere autorización para modificar la constitución. |

## Periféricos y recursos

- **Captura**: `GPIOC->IDR` (8 bits bajos, PC0–PC7) → buffer en SRAM mediante DMA.
  - `GPIOC` está en AHB1 en `0x4002 0800` (RM0383, tabla 1, pág. 38); `GPIOx_IDR` está en el offset `0x10` (RM0383, §8.4.5, pág. 160). Dirección de lectura resultante: `0x4002 0810`.
  - PC0–PC7 son 8 pines contiguos, existentes en LQFP64 y accesibles en el conector ST Morpho: PC0–PC3 y PC10–PC12 en CN7; PC4–PC9 en CN10 (UM1724 Rev 17, figura 18 pág. 33 y tabla 29 pág. 59).
- **Reloj de GPIO**: habilitar GPIOC con `RCC_AHB1ENR.GPIOCEN`, bit 2 (RM0383, §6.3.9, pág. 118). No se elimina la habilitación de GPIOA de `LOGGER`, necesaria para PA2/PA3.
- **Timer y DMA**: sin cambios. `TIM1_UP` sigue disparando `DMA2_Stream5`, canal 6 (RM0383, tabla 28, pág. 171).
  - `GPIOA` y `GPIOC` están ambos en AHB1; `DMA2` ya accede a `GPIOA->IDR` por su puerto periférico (RM0383, §2.1, págs. 36-37; §9.3.1 y nota de la figura 23, pág. 169; plan 001).
- **UART**: USART2 en PA2/PA3, sin cambios. SWD en PA13/PA14, LED en PA5, botón en PC13 y cristal de 32 kHz en PC14/PC15 quedan fuera del puerto de captura.
- **Pines no usados**: PC8–PC12 quedan libres para un futuro aumento de canales; PC13–PC15 no se configuran.
- **Puentes de soldadura**: no se modifican. `SB51`/`SB56` (ON por defecto) conectan PC0/PC1 también a A4/A5 de Arduino; en la verificación se usará el conector ST Morpho sin shield conectado.

## Decisiones de diseño

1. **Mantener la API y el formato de 8 bits.** `DMA_GPIO` conserva sus funciones públicas y su buffer `uint8_t`; solo cambian el puerto, la máscara de pines, el reloj y la dirección de origen del DMA. `SUMP` no necesita cambios.
2. **Mapeo directo `canal n` → `PCn` (n = 0..7).** Los 8 bits bajos de `GPIOC->IDR` se envían tal cual, igual que hoy con GPIOA. Los metadatos siguen anunciando 8 canales, que ahora son los 8 reales.
3. **Misma configuración eléctrica.** PC0–PC7 se configuran como `GPIO_MODE_INPUT` con `GPIO_PULLDOWN`, igual que las entradas actuales; se usan máscaras de pin explícitas para PC0–PC7, sin incluir PC8–PC15.
4. **Un solo responsable del reloj de cada puerto.** `DMA_GPIO_Init` habilita solo el reloj de GPIOC; `LOGGER` sigue habilitando el de GPIOA para USART2. No se duplica ni se elimina ninguna habilitación existente.
5. **Documentación coherente.** Se actualizan las referencias vigentes a `PAn`/`GPIOA` en constitución, README y Doxygen de `DMA_GPIO`. Las specs y tareas históricas 001/002 no se reescriben.
6. **Sin cambios en `TIMER`, `SUMP`, `LOGGER` ni `main.c`.** El alcance queda limitado al puerto de captura y su documentación.

## Tareas previstas (se detallarán en `tasks.md`)

1. Cambiar `DMA_GPIO` a GPIOC: reloj `GPIOCEN`, pines PC0–PC7 como entradas con pull-down y origen DMA `GPIOC->IDR`; actualizar cabecera y comentarios.
2. Actualizar `docs/constitution.md` (§1 y §3: `GPIOC`/`PCn`), `README.md` (diagrama, cableado y canales) y cualquier comentario vigente que siga citando `GPIOA`/`PAn`.
3. Compilar con `pio run` y revisar warnings.
4. Verificar en placa CA2–CA7 con la NUCLEO-F411RE, PulseView y la fuente de 1 kHz.

## Riesgos y mitigaciones

- **Acceso DMA a GPIOC:** es un periférico AHB1 igual que GPIOA y debe funcionar por `DMA2_Stream5` sin cambiar de stream ni canal; se confirma en CA2/CA3. Si el DMA no leyera GPIOC, habrá que detenerse y replantear la spec, no cambiar de periférico sin aprobación.
- **Olvidar el reloj de GPIOC:** `GPIOA` ya no se usa para captura; si no se habilita `GPIOCEN`, las lecturas serán cero. Mitigación: habilitar GPIOC en `DMA_GPIO_Init` y comprobar CA3 en los 8 canales. Mantener el reloj de GPIOA en `LOGGER` para no romper USART2 (CA7).
- **PC0/PC1 compartidos con A4/A5:** un shield conectado a A4/A5 podría cargar o forzar esas líneas. Mitigación: documentar en README que la captura usa el conector ST Morpho y verificar sin shield; no se modifican puentes de soldadura.
- **Mapeo de canales incorrecto o documentación desactualizada:** cambiar solo el puerto en el código dejaría README/constitución citando `PAn`. Mitigación: buscar todas las referencias vigentes a `GPIOA`/`PAn` antes de cerrar las tareas y comprobar CA3 canal por canal.
- **Verificación incompleta de los 8 canales:** una señal periódica en una sola entrada no demuestra el mapeo completo. Mitigación: conectar la señal por turnos a PC0–PC7 y anotar el resultado en `tasks.md`; no dar por bueno hardware sin prueba del autor.
- **Coste y comportamiento temporal:** no cambia el camino TIM1 + DMA2 ni el tamaño de muestra; no se espera impacto en 1 Msps. Se comprueba con CA4/CA6.
