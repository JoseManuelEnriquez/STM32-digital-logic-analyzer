# Spec 001 — Captura de GPIOA mediante DMA2

Estado: aprobada · 2026-12-27
Origen: constitution, sección 6, punto 1 (resuelto por esta spec)

## Problema

La captura usa DMA1, cuyo puerto periférico no puede acceder a GPIOA (RM0383). El analizador no puede obtener muestras.

## Objetivo

Que una captura sin trigger lanzada desde PulseView devuelva las señales reales presentes en los pines.

## Requisitos

- **R1.** Las muestras de `GPIOA->IDR` se transfieren por DMA2, disparado por un timer, sin intervención de la CPU por muestra.
- **R2.** El canal `n` corresponde a `PAn`. Entradas de usuario: PA0, PA1 y PA4–PA7.
- **R3.** La frecuencia de muestreo es la pedida por PulseView, hasta 1 Msps.
- **R4.** Las muestras enviadas son consecutivas y en orden cronológico.
- **R5.** Un error de DMA sigue detectándose y no se ignora.

## Criterios de aceptación (en placa)

- [ ] **CA1.** El proyecto compila con `pio run` sin warnings nuevos.
- [ ] **CA2.** Una captura de 4096 muestras a 1 Msps termina y aparece en PulseView, sin entrar en `DMA_GPIO_Error` ni en `Error_Handler`.
- [ ] **CA3.** Con una señal cuadrada de 1 kHz en una entrada, cada periodo mide 1000 muestras ±2 %.
- [ ] **CA4.** Esa señal, conectada por turnos a cada entrada de R2, aparece en el canal correcto.
- [ ] **CA5.** No hay saltos ni periodos cortados dentro de una captura.
- [ ] **CA6.** Diez capturas seguidas funcionan sin reiniciar la placa.
- [ ] **CA7.** CA3 se cumple también a 100 kHz de muestreo (una muestra cada 10 µs, periodo de 100 muestras).

## Fuera de alcance

Triggers, frecuencias superiores a 1 Msps, metadatos de frecuencia máxima, recepción UART y pruebas automáticas (puntos 2 a 5 de la sección 6).

## Riesgos a resolver en el plan

- El timer disponible para DMA2 está en otro bus (APB2): hay que recalcular su reloj.
- **Posible sobrescritura:** el DMA sigue en modo circular mientras el firmware recorre las muestras y solo se detiene al acabar. Con la CPU a 16 MHz, puede pisar las primeras antes de enviarlas y romper CA5. Si ocurre, corregirlo entra en esta spec.

## Necesario para verificar

NUCLEO-F411RE, PulseView y una fuente de señal de 1 kHz a 3,3 V (generador u otra placa, con masa común).