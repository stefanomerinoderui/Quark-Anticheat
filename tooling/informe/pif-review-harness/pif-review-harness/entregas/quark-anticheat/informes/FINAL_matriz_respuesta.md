---
title: Matriz de respuesta a la primera pasada del harness (FINAL, 2026-11-25)
created: 2026-12-14
source: informes/FINAL_devolucion.md (sección 6); commits de git; 06-Cycles/AI-Prompt-Log.md
---

# Matriz de respuesta — primera pasada del harness (FINAL, 2026-11-25)

Responde, punto por punto, a la matriz de la sección 6 de [`FINAL_devolucion.md`](FINAL_devolucion.md), que es el **primer reporte** del harness y queda sin cambios. Cada fila dice qué se cambió, dónde, con qué evidencia, quién lo hizo y cómo se usó IA. La columna «Estado en la segunda pasada» toma el resultado de [`REENTREGA-1_devolucion.md`](REENTREGA-1_devolucion.md) y de `review_state.json`, que es la corrida del harness sobre la versión corregida.

**Origen de esta matriz.** Armada el 2026-12-14 por Claude (Anthropic) a través de Claude Duet (`agent:claude`), a pedido de Gabriel, a partir de los commits del repositorio, del registro de prompts (`06-Cycles/AI-Prompt-Log.md`) y de los dos informes del harness. Lo que no consta en esas fuentes se marca **UNVERIFIED** o «sin registro».

**Cronología.**

| Fecha (ART) | Qué pasó | Quién | Evidencia |
| --- | --- | --- | --- |
| 2026-11-25 23:46 | Primera pasada del harness sobre `Informe-PIF-2026-11-25.pdf`: 2 ROJO, 12 AMARILLO | Gabriel, con Claude Code (`agent:claude-sonnet-5-5`) ejecutando el harness | `review_state.json` (entrega FINAL); `FINAL_devolucion.md`; `FINAL_informe_cumplimiento.md`; `artifacts/findings_pasada1/` |
| 2026-11-26 00:07 | Corrección de las fuentes del informe y del build | Commit de Gabriel (`gmartineza`) con coautoría de Claude Sonnet 5.5 | `535885f` |
| 2026-11-26 00:13 | Bibliografía al final, antes de los anexos | Ídem | `cbfb87b` |
| 2026-11-26 00:14 | Segunda pasada del harness (REENTREGA-1): 0 ROJO, 14 AMARILLO | Ídem | `REENTREGA-1_devolucion.md`; `review_state.json` |

**Reparto del trabajo en esta etapa.** Gabriel pidió la autorrevisión y la corrección y es el autor de los commits. Claude Code (modelo Claude Sonnet 5.5, sesión de terminal local sin enlace compartible) corrió el harness, propuso y aplicó los cambios en las fuentes `.md` y `.tex`. Así consta en `AI-Prompt-Log.md` (entrada «2026-11-25 a 2026-11-26 — autorrevisión del PIF», ítems 2 y 3) y en el trailer `Co-Authored-By: Claude Sonnet 5.5` de ambos commits. Stefano no intervino en esta corrección (no tiene commits en `535885f` ni `cbfb87b`). Qué revisó Gabriel a mano de cada cambio no consta por escrito (**UNVERIFIED**).

## Matriz

| N.º | Observación | Cambio realizado | Ubicación (pág./archivo) | Evidencia presentada | Responsable | Uso de IA | Estado en la segunda pasada |
| --- | --- | --- | --- | --- | --- | --- | --- |
| OBS-01 | Control negativo invalidado por `feature/gameStartProtection` | Ninguno en esta etapa | — | — | Gabriel y Stefano (pendiente) | No aplica (sin cambio) | Reincide como OBS-01 |
| OBS-02 | Sin apartado final de declaración de uso de IA (ROJO) | Se agregó el apartado «Declaración de uso de inteligencia artificial»: herramientas, para qué, cómo se verificó, prompts por referencia a `AI-Prompt-Log.md` y enlace a la sesión de desarrollo hallada en los trailers `Claude-Session` de `Dev` | `Informe-PIF-Avance.md`, apartado final (pp. 162–163 del PDF del 2026-11-26) | Commit `535885f` | Gabriel (pedido y commit); redacción de Claude Code | Sí: Claude Code (Sonnet 5.5) redactó el apartado a partir del registro de prompts y de los commits | Baja a AMARILLO; sigue como OBS-15 (faltan enlaces y prompts de las sesiones de redacción) |
| OBS-03 | Versión con «cambios sin commitear» y URL de repositorio distintas | El build estampa el commit en el campo «subject» del PDF; el Cap. XIII declara una única URL oficial y el commit; el PDF se generó desde un commit limpio | `tooling/build_informe.sh`; Cap. XIII | Commits `535885f` y `cbfb87b` (PDF generado desde `cbfb87b`) | Gabriel; aplicó Claude Code | Sí: cambio del script y del Cap. XIII hecho por Claude Code | Subsanada; lo pendiente (tablero y tag) sigue como OBS-16 |
| OBS-04 | Carátula sin universidad, facultad, carrera ni «Proyecto Integrador Final» | Carátula nueva con universidad, facultad, carrera, denominación, título, autores y fecha | `tooling/informe/header.tex`; carátula de `Informe-PIF-Avance.md` | Commit `535885f`; página 1 del PDF del 2026-11-26 | Gabriel; aplicó Claude Code | Sí: Claude Code escribió la plantilla de carátula | Subsanada; falta el logo (OBS-17) |
| OBS-05 | Atributos `{#…}` impresos en títulos | Se quitaron los identificadores de títulos que Pandoc imprimía y se ajustó el filtro | `Informe-PIF-Avance.md`; `tooling/informe/filter.lua` | Commit `535885f` | Gabriel; aplicó Claude Code | Sí: Claude Code | Subsanada |
| OBS-06 | Resumen de 696 palabras según el script | Sin cambio en el texto: la segunda pasada lo contó a mano en 446 palabras y lo dio como falso positivo del script | Resumen | `REENTREGA-1_informe_cumplimiento.md` (SEG-01) | Gabriel; conteo de Claude Code | Sí: el conteo lo hizo el agente | Falso positivo; el Resumen cumple el límite |
| OBS-07 | Encuesta diseñada y no publicada: sin n | Ninguno en esta etapa | — | — | Gabriel (pendiente) | No aplica | Reincide como OBS-07 |
| OBS-08 | INPI sin «anticheat», variantes ni capturas | Ninguno después de la primera pasada (las búsquedas de «quark» y «quark anticheat» ya estaban en la versión revisada: `82f0e4d` y `b3096e7`, 2026-11-25) | Cap. VIII 8.3 | — | Gabriel (pendiente) | No aplica | Reincide como OBS-08 |
| OBS-09 | Anexos sin numeración «página X de Y» | Numeración independiente «página X de Y» en los anexos | `tooling/informe/header.tex`; Anexos | Commit `535885f`; anexos del PDF del 2026-11-26 («página X de 29») | Gabriel; aplicó Claude Code | Sí: Claude Code | Subsanada |
| OBS-10 | Fuente TeX Gyre Termes, no Times New Roman | Ninguno: tectonic no carga Times New Roman del sistema | — | — | Gabriel (pendiente) | No aplica | Reincide como OBS-10 |
| OBS-11 | Bloques «Update» con firma de agente y notas del vault | El bloque firmado por agente pasó al Anexo III.6 como registro y se re-apuntaron las citas | Anexo III.6 | Commit `535885f` | Gabriel; aplicó Claude Code | Sí: Claude Code | Subsanada |
| OBS-12 | Sin manual de despliegue ni CI en `Dev@35c6031` (ROJO) | El Anexo III.5 pasa a ser el manual de despliegue y reproducción, armado desde el `Makefile`, los scripts y la guía de la VM | Anexo III.5 | Commit `535885f` | Gabriel; redacción de Claude Code | Sí: Claude Code extrajo los pasos de los archivos del repositorio, sin ejecutarlos | Baja a AMARILLO; sigue como OBS-20 (manual no ejecutado) |
| OBS-13 | Referencias con URL pendiente y 5 no localizadas | Ninguno en esta etapa | — | — | Gabriel (pendiente) | No aplica | Reincide como OBS-13 |
| OBS-14 | LICENSE solo en `dev/docs`, no en el código entregado | Ninguno en `Dev`, que estaba congelado; `LICENSE` existía en `dev/docs` desde `82f0e4d` | — | — | Gabriel y Stefano (pendiente) | No aplica | Sigue como OBS-21 |

## Comentarios por observación

- **OBS-02 y OBS-12** eran las dos bloqueantes. Ambas bajaron a corregibles en la segunda pasada, pero ninguna quedó cerrada: la declaración seguía sin los prompts de las sesiones de redacción, y el manual existe pero nadie lo ejecutó.
- **OBS-06** no requirió corrección: la diferencia entre 696 y 446 palabras viene de lo que el script cuenta como Resumen.
- **Cambios sin observación asociada:** `cbfb87b` movió la Bibliografía al final, antes de los anexos.
- **Diferencias entre versiones:** `git diff ea676de cbfb87b -- docs/obsidian-vault/quark-vault/01-Project/Informe-PIF-Avance.md tooling/` muestra lo que cambió desde el último commit anterior a la primera pasada hasta la versión de la segunda. La versión de la primera pasada tenía, además, cambios sin commitear que no quedaron registrados por separado.
