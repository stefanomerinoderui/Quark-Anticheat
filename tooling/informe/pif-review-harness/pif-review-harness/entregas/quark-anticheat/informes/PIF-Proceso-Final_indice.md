---
title: Índice de la carpeta «PIF - Proceso Final» del Drive
created: 2026-12-14
source: pedido del profesor Lapertosa (WhatsApp, 2026-12-04), transmitido por Gabriel
---

# PIF - Proceso Final — índice

Carpeta pedida por el profesor Sergio Lapertosa el 2026-12-04 para revisar el proceso de corrección del PIF de Quark Anticheat. Pidió que contenga: la versión de trabajo; lo que entregó el harness de corrección, en formato editable, con su matriz; las observaciones corregidas, con los comentarios en la matriz, y la salida de cada nueva corrida del harness.

La fuente de verdad es el repositorio `https://github.com/stefanomerinoderui/Quark-Anticheat`, rama `main`. Cada documento de esta carpeta es una copia, con el archivo y el commit de origen indicados abajo.

| Archivo de la carpeta | Qué es | Origen en el repositorio |
| --- | --- | --- |
| 1 - Versión de trabajo - Informe PIF | Informe al 2026-12-14, en Google Docs para leer y comentar. El PDF oficial se genera con `sh tooling/build_informe.sh` (carátula, márgenes y tipografía del Art. 20) | `docs/obsidian-vault/quark-vault/01-Project/Informe-PIF-Avance.md` en `main@4c5372a` |
| 2a - Harness, primera pasada (FINAL, 2026-11-25) | Primer reporte del harness, con su matriz vacía, editable | `tooling/informe/pif-review-harness/pif-review-harness/entregas/quark-anticheat/informes/FINAL_devolucion.md` |
| 2a - FINAL_devolucion (PDF original) | El mismo primer reporte, en el PDF subido al Drive el 2026-11-26 | Copia del archivo de la carpeta «trabajo-autonomo» |
| 2b - Harness, segunda pasada (REENTREGA-1, 2026-11-26) | Reporte de la corrida sobre la versión corregida, con su matriz vacía | `.../informes/REENTREGA-1_devolucion.md` |
| 3a - Matriz de respuesta, primera pasada | Cómo se corrigió cada observación del primer reporte: cambio, ubicación, evidencia, responsable y uso de IA | `.../informes/FINAL_matriz_respuesta.md` |
| 3b - Matriz de respuesta, segunda pasada | Lo mismo para cada observación vigente del segundo reporte, corregidas el 2026-12-14 | `.../informes/REENTREGA-1_matriz_respuesta.md` |
| 4 - Nueva corrida del harness | **Pendiente.** Se agrega como archivo nuevo, con su fecha, sin reemplazar los anteriores | `.../informes/` |

**Estado de la nueva corrida (2026-12-14).** El harness lee el PDF generado con `tooling/build_informe.sh`. Ese PDF no se pudo generar en el entorno de Claude, porque tectonic no pudo descargar sus archivos de TeX (el servidor no estaba permitido en esa red). Se genera en la PC de Gabriel, que además puede usar Times New Roman (OBS-10).

**Quién hizo qué en esta carpeta.** La armó Claude (Anthropic) a través de Claude Duet, a pedido de Gabriel, el 2026-12-14. Las matrices dicen, fila por fila, quién hizo cada corrección.
