---
title: Respuesta a la devolución de la reentrega 1
tags: [entrega, reentrega, observaciones, seguimiento]
status: working
created: 2026-12-14
source: tooling/informe/pif-review-harness/pif-review-harness/entregas/quark-anticheat/informes/REENTREGA-1_devolucion.md; cambios del 2026-12-14 en el informe
---

# Respuesta a la devolución de la reentrega 1

Estado de cada observación al 2026-12-14, después de los cambios de ese día en [[Informe-PIF-Avance]]. Armado por `agent:claude` (Claude, de Anthropic, a través de Claude Duet). La matriz de respuesta completa, una fila por observación con cambio, ubicación, evidencia, responsable y uso de IA, está junto a los informes del harness: `tooling/informe/pif-review-harness/pif-review-harness/entregas/quark-anticheat/informes/REENTREGA-1_matriz_respuesta.md` (y `FINAL_matriz_respuesta.md` para la primera pasada). Esta nota se edita a medida que se cierran observaciones; el registro de lo decidido está en [[Registro-Decisiones-2026-12-14]] y el uso de IA, en [[AI-Prompt-Log]].

| Observación | Qué se hizo | Dónde | Qué falta y quién | Uso de IA |
| --- | --- | --- | --- | --- |
| OBS-03/16 y OBS-14/21 (repositorio, versión, licencia, tablero) | Cap. XIII con `main`, licencia GPLv3, tag `v0.1.0` y sus paquetes, próximo tag y regla de entrega; tablero de Trello como entregable | 13.1, Tabla XIII-1, 6.3 | Crear el tag `v0.2.0` sobre `main` (Gabriel y Stefano) | Sí |
| OBS-18 (roles y responsabilidades, riesgo de integrante, terminado, retrospectiva) | Tabla V-3 con evidencia, riesgo R15, definición de terminado y retrospectiva | 5.3, 5.7, 6.6, 6.7 | Confirmar 6.6 y 6.7, que están como propuestas; confirmar permisos de administración del repositorio para R15 (ambos) | Sí |
| OBS-19 (costos y modelo de negocio) | Horas estimadas en tres escenarios con método, tarifa del CPCILAR y costos por rubro; hipótesis con métrica, umbral y criterio para pivotar | 10.1, 10.3 (Tablas X-1 y X-2), 11.3 (Tabla XI-2) | Declarar el costo de las suscripciones de IA; fijar los umbrales de rendimiento y de protección antes de medir (ambos) | Sí |
| OBS-13 (referencias) | Autor, fecha y fecha de consulta de las cinco no localizadas y de las que tenían datos tomados de resúmenes | Bibliografía y citas en el texto | `proton-anticheats` citado como repositorio no publicado: si se publica, agregar la URL (Gabriel); las dos referencias «con discrepancias» del harness no se identificaron porque el harness no guarda la lista | Sí |
| OBS-10 (Times New Roman 12) | Cambio en `tooling/build_informe.sh`: Times New Roman con xelatex si el sistema la tiene; si no, TeX Gyre Termes. Como es código, va por la rama `tooling/caratula-logo-fuente` y un PR | `tooling/build_informe.sh` (rama) | Revisar e integrar el PR (Stefano); generar el PDF en la PC de Gabriel con la fuente instalada; si no se puede, pedir al docente que acepte TeX Gyre Termes (ver abajo) | Sí |
| OBS-17 (logo de la UCP) | Logo del Drive de Gabriel en `docs/figuras/ucp/`; la carátula lo incluye con el cambio de `tooling/informe/header.tex`, en la misma rama y PR que OBS-10 | `docs/figuras/ucp/`, `tooling/informe/header.tex` (rama) | Integrar el PR y revisar la carátula en el PDF generado (Gabriel y Stefano) | Sí |
| OBS-02/15 (declaración de IA) | Entrada 16 del registro de sesiones; enlaces faltantes declarados | Declaración de uso de IA | Compartir los enlaces `claude.ai/artifact/...`, hoy privados; si la cátedra exige enlaces `claude.ai/share`, generarlos desde la cuenta de Gabriel | Sí |
| OBS-12/20 (manual en VM limpia) | — | — | Ejecutar el manual en una VM limpia y guardar el registro (Gabriel o Stefano) | — |
| OBS-01 (control negativo) | — | — | Rehacer el control negativo sobre `main` o acotar la afirmación a `35c6031` (Gabriel y Stefano) | — |
| OBS-08 (INPI) | — | — | Capturas de la búsqueda en el INPI (Gabriel) | — |
| OBS-07 (encuesta y alcance documental) | Instrumento y plan de análisis listos ([[Encuesta-Reddit]]) | Cap. II | Acordar con el profesor Lapertosa el alcance documental y los umbrales, con acta (Gabriel) | Sí |

## OBS-10: alternativa si no se puede usar Times New Roman

El Reglamento (Art. 20) pide Times New Roman 12. Times New Roman es una fuente de Microsoft que no viene en las distribuciones de Linux; en Arch o CachyOS se instala desde el paquete `ttf-ms-fonts` del AUR, que acepta la licencia de Microsoft. Con la fuente instalada y `xelatex` disponible, `sh tooling/build_informe.sh` la usa sola.

Si no se instala, el script usa TeX Gyre Termes, un clon métrico de Times: cada carácter ocupa el mismo ancho, así que la cantidad de líneas y de páginas debería ser la misma que con Times New Roman 12 (no se comparó un PDF con cada fuente). La propuesta para el docente es aceptar TeX Gyre Termes 12 como equivalente en el PDF, con esta justificación, y dejar constancia de su respuesta en esta nota.
