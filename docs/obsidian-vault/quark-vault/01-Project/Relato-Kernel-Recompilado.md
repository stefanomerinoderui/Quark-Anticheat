---
title: La idea temprana del kernel recompilado
tags: [historia, decision, kernel, lsm, eacv2, testimonio]
status: canonical
created: 2026-12-14
source: Claude Doc «Quark: la idea temprana del kernel recompilado» (https://claude.ai/artifact/FaPZqD3WPEpD8CGd6GVe5m), más el testimonio de Gabriel del 2026-12-14
---

# La idea temprana del kernel recompilado

**Origen.** Documento redactado el 2026-12-14 con Claude (Anthropic) a través de Claude Duet, a pedido de Gabriel, y pasado al repo el mismo día por `agent:claude`. Esta nota es la versión vigente: incorpora el testimonio de Gabriel que el Claude Doc original todavía marcaba como «a confirmar». El doc queda como copia de trabajo.

Relacionadas: [[EACv2-vs-Quark]] · [[Registro-Decisiones-2026-12-14]] · [[Informe-PIF-Avance]] (Cap. XII, 9.7, 2.4.6).

## Resumen

- **Testimonio del autor (2026-12-14).** Al principio del proyecto, en una conversación en persona y fuera de línea mientras leían documentación sobre Linux Security Modules, se planteó cumplir las promesas de seguridad de Quark con kernels recompilados con opciones (flags) pensadas para que Quark funcionara. Se descartó por ambiciosa: no parecía serio presentar un anticheat que exigiera a cada distribución publicar un kernel propio. Gabriel fecha esa conversación «circa la primera o segunda semana de documentación heavy de investigación para quark». No hay nota escrita de esa conversación.
- **Registro escrito.** El camino del kernel propio aparece por escrito en junio de 2026: el borrador del paper del 9 y 10 de junio ya propone BPF-LSM «sin modificar ni recompilar» el kernel, y el chat de trabajo del paper, cerrado a más tardar el 16 de junio, descarta «un LSM tradicional compilado dentro de un kernel propio» por costo y riesgo de *kernel panic*. El 25 de junio el código ya usa un `kretprobe` cargable (`174e467`).
- **Motivo de distribución por escrito.** Aparece el 30 o 31 de agosto de 2026 (decisión D4 de la bitácora AE1), aplicado a BPF-LSM: `CONFIG_BPF_LSM` y `lsm=bpf` no vienen activos por defecto en la mayoría de las distribuciones.
- **Epic.** Anunció EAC Linux v2 el 14 de octubre de 2026, con BPF-LSM y requisitos de plataforma (Secure Boot, TPM 2.0, lockdown, IOMMU). CachyOS publicó en noviembre un kernel dedicado, `linux-cachyos-eac`, con los scripts `eac-setup` y `eac-status` (fuentes en [[EACv2-vs-Quark]]). Todas las decisiones de esta nota son anteriores al anuncio.

## Fecha de la conversación

Gabriel la ubica «circa la primera o segunda semana de documentación heavy de investigación para quark». Lo que dicen las fuentes sobre cuándo fue esa etapa:

| Ancla | Fecha | Fuente |
|---|---|---|
| Propuesta del proyecto (TP1 de Gestión de Proyectos) | 2026-04-09 | Drive, documento creado ese día (citado en [[EACv2-vs-Quark]]) |
| Plan: Etapa 1 «Análisis técnico», con E1.1 «Estudio de API Kernel» (2,2 semanas esperadas) | mayo de 2026 | `TPI-GP-Avance_Proyecto_Final_Grado-Martinez_Merino.md` (raíz del repo, fechado «Mayo de 2026»), §5.4 Tabla I y §5.5 Tabla II |
| Gantt en planilla, con «Especificación de hooks de seguridad e intercepción» | 2026-05-15 | Drive, `quark.xlsx` |
| Material de investigación cargado al Drive del proyecto (carpeta de bibliografía: documento «Links» y tres tesis sobre LKM, escáneres de memoria y ocultación de código) | 2026-06-09 | Drive, fecha de creación de los archivos |
| Borrador del paper: BPF-LSM «sin modificar ni recompilar» | 2026-06-09/10 | Drive, «notas-prompts-responses» |
| Primer commit del repo | 2026-06-11 | `a0700dd`, `9b9aa22` |
| Chat del paper: kernel propio con LSM tradicional, descartado | a más tardar 2026-06-16 | chat «parcial de gilda: paper de Quark» |

**Lectura (inferida).** El repo y el vault no registran el inicio de la investigación documental; solo el plan de mayo y el primer commit del 11 de junio. Con las anclas de arriba, la conversación cae entre mediados de mayo de 2026 (inicio planificado de la Etapa 1) y el 9 de junio de 2026 (el borrador del paper ya da por descartado recompilar). Si la «documentación heavy» es la del paper del parcial, cuyo material de lectura se cargó el 9 de junio, la conversación es de la semana del 8 de junio. Formulación segura para el informe: «a comienzos de la investigación documental, entre mayo y principios de junio de 2026». UNVERIFIED cuál de los dos extremos es el correcto; lo decide la memoria del autor.

## Relato

Quark nació con una promesa de seguridad que se apoyaba en el framework de Linux Security Modules. La primera descripción del proyecto en el repositorio, del 11 de junio de 2026, dice que el módulo de kernel «utiliza el framework LSM para interceptar y bloquear operaciones sensibles», como `ptrace` o la apertura de `/proc/<PID>/mem`. El avance del TPI planificaba «hooks LSM básicos» y prefería LSM por ser una interfaz estable entre versiones (riesgos R2 y R4).

Leyendo esa documentación apareció el obstáculo: un LSM clásico no se carga como módulo. Se registra durante el arranque del kernel, de modo que la única forma de tener ganchos LSM propios era compilar el kernel con Quark adentro. Según Gabriel, la idea que se discutió entonces, en persona, iba más lejos: kernels recompilados con opciones pensadas para que Quark funcionara, que cada distribución tendría que publicar. El equipo la juzgó demasiado ambiciosa, porque no parecía serio presentar un anticheat con la condición «vamos a pedirles a todas las distros que shipeen un kernel quark-anticheat, si no no les va a andar Quark» (testimonio del autor, 2026-12-14).

El registro escrito llega poco después. En la conversación de trabajo sobre el paper del parcial, cerrada a más tardar el 16 de junio, el camino aparece con nombre propio, «un LSM tradicional compilado dentro de un kernel propio», y se descarta por costo y por riesgo de *kernel panic*; se recomienda BPF-LSM, que no exige recompilar. El 25 de junio el código ya había resuelto el problema por otro lado: un `kretprobe` sobre `ptrace_may_access`, cargable como módulo y «sin depender de funciones no exportadas».

A fines de agosto, al escribir el artículo AE1, el equipo dejó asentado el razonamiento de distribución, esta vez para BPF-LSM: requiere `CONFIG_BPF_LSM` y el parámetro de arranque `lsm=bpf`, ausentes por defecto en la mayoría de las distribuciones, mientras que un módulo cargable no impone esa precondición. BPF-LSM quedó como trabajo futuro y entró al código el 5 de octubre como capa *best-effort* que depende de que el usuario lo active.

Nueve días después, el 14 de octubre, Epic anunció EAC para Linux v2: sin módulo de kernel, con BPF-LSM y con requisitos de plataforma que incluyen *lockdown*, Secure Boot y TPM. Epic aceptó la precondición de configuración del kernel que Quark había considerado demasiado exigente para pedirle a las distribuciones, y CachyOS publicó en noviembre un kernel firmado y configurado para cumplirla. Gabriel lo resume así: «justamente eso es lo que está haciendo actualmente EACv2 que en cachyos ya funciona luego de preparar tu pc vos mismo con un helper script que mantiene cachy».

## Línea de tiempo con fuentes

«Documentado» significa que la fuente lo dice con esas palabras en esa fecha; «inferido», que la fecha se deduce; «testimonio», que solo lo afirma el autor.

| Fecha | Qué pasó | Tipo | Fuente |
|---|---|---|---|
| mayo a principios de junio de 2026 | Conversación en persona: kernels recompilados con flags para Quark; se descarta por exigir un kernel a cada distribución | Testimonio (fecha inferida) | Gabriel, 2026-12-14; anclas en la sección anterior |
| 2026-06-09/10 | El borrador del paper propone eBPF sobre un hook LSM «sin modificar ni recompilar» el kernel y pide verificar que el soporte esté compilado y activo por parámetros de arranque | Documentado | Drive, «notas-prompts-responses» |
| 2026-06-11 | Primer commit con descripción: el módulo «utiliza el framework LSM». El avance del TPI planifica «hooks LSM básicos» (13 SP) | Documentado | `9b9aa22`: `docs/contexto_proyecto.md` y `TPI-GP-Avance_Proyecto_Final_Grado-Martinez_Merino.md` |
| 2026-06-12 | El póster del parcial todavía describe «ganchos LSM» y un módulo en Rust y C | Documentado | Drive, `parcial-martinez-merino-poster.pptx`, `Poster_Martinez_Merino.pdf` |
| a más tardar 2026-06-16 | BPF-LSM «sin modificar ni recompilar el kernel» (recomendado) frente a «un LSM tradicional compilado dentro de un kernel propio» (descartado: «no lo justifico») | Documentado | Chat «parcial de gilda: paper de Quark» (última actividad 16 de junio) |
| entre 2026-06-11 y 2026-06-25 | Se abandona el LSM dentro del módulo | Inferido | Diferencia entre `9b9aa22` y `174e467` en `docs/contexto_proyecto.md` |
| 2026-06-25 | El código pasa a un `kretprobe` sobre `ptrace_may_access` | Documentado | `174e467` |
| 2026-07-09 | El estudio de la API del kernel (E1.1) anota que un LSM se elige al compilar el kernel; cada cambio de hook exige recompilar y reiniciar | Documentado | Chat «quark20260709-EjecPost1erCuat» |
| 2026-08-30/31 | Decisión D4: BPF-LSM requiere `CONFIG_BPF_LSM` y `lsm=bpf`, ausentes por defecto en la mayoría de las distribuciones; queda como trabajo futuro | Documentado | Chat «Kernel-level anticheat development for Linux», bitácora AE1 |
| 2026-09-30 | `docs/features.md`: el `kretprobe` se eligió «sobre un hook LSM» porque los internos no se exportan a un módulo fuera del árbol | Documentado | `40a788a` |
| 2026-10-05 | BPF-LSM entra como capa *best-effort* desde el demonio | Documentado | PR #2, `e497dbf`, `quark_daemon/src/bpf/quark.bpf.c` |
| 2026-10-14 | Epic anuncia EAC Linux v2 sobre BPF-LSM, sin módulo de kernel | Documentado (prensa) | [[EACv2-vs-Quark]]; Informe §2.4.6 |
| 2026-11 | CachyOS publica `linux-cachyos-eac` con `eac-setup` y `eac-status` | Documentado (prensa y wiki) | [[EACv2-vs-Quark]] |
| 2026-11-11 | El informe registra el cambio como REPLACES: «framework LSM» por `kretprobe` más BPF-LSM | Documentado | [[Informe-PIF-Avance]]; [[Claims-Ledger]] fila 13 |

En Trello no hay rastro del kernel recompilado (la tarjeta 47, «Definición e implementación de Hooks LSM y telemetría eBPF», está en HECHO, sprint 2026-W39). El [[Cycle-Log]] es una reconstrucción del 11 de noviembre y no lo menciona.

## Qué es documento y qué es testimonio

- **Documentado:** el camino técnico. Un LSM clásico exige kernel propio; se descartó en junio por costo y riesgo; se eligió `kretprobe` y luego BPF-LSM; el motivo de distribución se escribió en agosto para BPF-LSM.
- **Testimonio del autor (2026-12-14):** que la idea incluía kernels recompilados con flags para Quark y no solo un kernel propio en la VM; que el motivo del descarte fue no poder pedírselo a todas las distribuciones; que fue una conversación en persona, fuera de línea, durante la lectura de documentación de LSM, sin nota escrita; y su fecha aproximada. El autor habla en plural («leíamos»); quiénes participaron no consta por escrito.
- **Resuelto por otra nota:** el dato de CachyOS y su script de preparación, verificado en [[EACv2-vs-Quark]] con la wiki de CachyOS, Phoronix y GamingOnLinux.

En el informe se dice como testimonio: «a comienzos de la investigación documental, entre mayo y principios de junio de 2026, el equipo consideró y descartó...», con el chat de junio y la decisión D4 como respaldo escrito.

## Dónde va en el informe y texto propuesto

Lugar principal: Capítulo XII, como lección nueva después de 12.2.7, porque es una alternativa evaluada y descartada que el anuncio de Epic vuelve a poner en discusión. Además, una fila en la tabla de decisiones de 9.7 y una frase en 2.4.6. Pendiente de aplicar al informe: esta nota no lo modifica.

**Cap. XII, nueva 12.2.8 (borrador):**

> **12.2.8. Una alternativa descartada por costo de despliegue reaparece en la industria.** A comienzos de la investigación documental, entre mayo y principios de junio de 2026, al estudiar cómo cumplir la promesa de bloqueo mediante LSM, el equipo evaluó distribuir kernels recompilados con opciones específicas para Quark, ya que un LSM clásico no se carga como módulo. Se descartó porque no era razonable exigir a cada distribución un kernel preparado para Quark (testimonio del autor), y por costo y riesgo de inestabilidad (chat de trabajo del paper, a más tardar 2026-06-16). El 2026-06-25 el módulo adoptó un `kretprobe` cargable, y el 2026-08-30 se registró que BPF-LSM tampoco está activo por defecto en la mayoría de las distribuciones, por lo que quedó como capa *best-effort* (decisión D4, bitácora AE1; PR #2). El 2026-10-14 Epic anunció EAC para Linux v2, que exige BPF-LSM, *lockdown* y Secure Boot como requisitos de plataforma, y en noviembre CachyOS publicó un kernel dedicado para cumplirlos. Lección: una precondición de configuración del kernel que un proyecto académico no puede imponer sí la puede imponer un actor con peso de mercado; documentar las alternativas descartadas, con fecha y motivo, permite contrastarlas después con la evolución de la industria.

**Cap. IX, 9.7, fila nueva (a continuación de «`kretprobe` en lugar de gancho LSM en el módulo»):**

| Decisión | Motivo documentado | Fuente |
|---|---|---|
| No distribuir un kernel recompilado para Quark | Un LSM clásico exige compilarse dentro del kernel; descartado por costo, riesgo de *kernel panic* y por no poder exigirlo a las distribuciones | Chat de trabajo del paper (junio de 2026); decisión D4 (agosto de 2026); testimonio del autor (2026-12-14) |

**Cap. II, 2.4.6, frase al final (opcional):** «Esa precondición de configuración del kernel es la que el proyecto había considerado inviable de exigir a comienzos de 2026 (ver 12.2.8).»

## Fechas para la comparación con EACv2

- **mayo a principios de junio de 2026:** conversación en persona sobre kernels recompilados (testimonio, fecha inferida).
- **2026-06-09/10:** se propone BPF-LSM «sin recompilar» el kernel (Drive, borrador del paper).
- **a más tardar 2026-06-16:** se descarta el kernel propio con LSM tradicional (chat del paper).
- **2026-06-25:** el módulo adopta `kretprobe` cargable (`174e467`).
- **2026-08-30/31:** BPF-LSM necesita `CONFIG_BPF_LSM` y `lsm=bpf`, ausentes por defecto (D4, bitácora AE1).
- **2026-10-05:** BPF-LSM entra como capa *best-effort* (PR #2, `e497dbf`).
- **2026-10-14:** Epic anuncia EAC Linux v2 sobre BPF-LSM.

La fecha del 16 de junio es un límite superior: es la última actividad del chat, y la conversación no muestra la hora de cada mensaje. Los chats y los archivos de Drive citados no están en el repo; sus fechas se leyeron el 2026-12-14.
