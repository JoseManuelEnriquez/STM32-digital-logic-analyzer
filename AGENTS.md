# AGENTS.md

Guía para agentes de IA que trabajen en este repositorio. Lee `constitution.md` antes de cualquier tarea.

## Proyecto

Analizador lógico en STM32F411RE compatible con PulseView mediante SUMP. C, STM32Cube HAL, PlatformIO. El desarrollo está en la rama `develop`.

## Estructura

```
src/  include/     firmware
test/              pruebas
lib/               librerias privadas  
docs/              documentación de referencia
docs/specs/NN-nombre/  spec.md, plan.md, tasks.md
```

## Comandos

```bash
pio run              # compilar
```

## Flujo SDD

1. **Spec** (`spec.md`): qué y por qué, comportamiento esperado, criterios de aceptación comprobables y fuera de alcance. Sin código.
2. **Plan** (`plan.md`): módulos afectados, periféricos, referencias al manual, riesgos.
3. **Tareas** (`tasks.md`): pasos pequeños, cada uno compilable y verificable.
4. **Implementación**: una tarea cada vez.
5. **Verificación**: anotar en `tasks.md` qué se probó, con qué y el resultado.

Detente al final de cada fase (y de cada tarea) y espera la aprobación del autor. Si falta información, pregunta; no la inventes.

## Cómo colaborar

- Responde en español.
- Explica el porqué de cada cambio; el autor quiere entenderlo, no solo copiarlo.
- Ajusta la extensión de la explicación al tamaño del problema.

## Estilo de código

- Funciones públicas con prefijo de módulo (`SUMP_Init`, `DMA_GPIO_Start`); privadas `static`.
- Devuelve `HAL_StatusTypeDef` en operaciones que puedan fallar.
- Macros para constantes, sin números mágicos.
- Comentarios Doxygen en español.

## Límites

**Siempre:** compilar antes de dar una tarea por hecha y actualizar el README si cambia el comportamiento.

**Pregunta antes:** cambiar de periférico, pines, reloj o `platformio.ini`; añadir dependencias; modificar la constitution.

**Nunca:** hacer commit directo en `main`, afirmar que algo funciona en hardware sin que el autor lo haya probado.
