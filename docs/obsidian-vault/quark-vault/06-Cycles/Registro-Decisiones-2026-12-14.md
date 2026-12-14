---
title: Registro de decisiones del 2026-12-14
tags: [decision, ledger, entrega, tags, ci, ramas, fuente-de-verdad]
status: canonical
created: 2026-12-14
source: mensajes de Gabriel en Claude Duet del 2026-12-14 (citados textuales); GitHub API de stefanomerinoderui/Quark-Anticheat (consultada el 2026-12-14)
---

# Registro de decisiones del 2026-12-14

**Origen.** Registro armado por `agent:claude` (Claude, de Anthropic, a través de Claude Duet) el 2026-12-14, a pedido de Gabriel. Las decisiones de Gabriel se citan textuales, con la hora de Buenos Aires (UTC−3) en que las escribió. Lo que es propuesta y no decisión se marca como tal.

Es un ledger: está en la zona de evidencia (`EVIDENCE` de `tooling/check_append_only.py`). Las entradas nuevas van al final con el formato `## AAAA-MM-DD HH:MM — autor — título`; lo escrito no se edita.

Relacionadas: [[Informe-PIF-Avance]] (6.3, Cap. XIII) · [[Challenge-Response-Diseno]] · [[Relato-Kernel-Recompilado]] · [[EACv2-vs-Quark]] · [[AI-Prompt-Log]].

## 2026-12-14 18:53 — Gabriel — Regla de entrega: se entrega siempre el tag más reciente

**Estado:** decidido por Gabriel. Falta que Stefano lo conozca.

Texto de Gabriel:

> el tag que se entrega siempre es el más reciente. en caso de que a último momento un tag más reciente no ande y uno más viejo sí, se presentan los dos, porque al jurado le interesa que nosotros 1: presentemos un problema y por qúe es relevante y vale la pena resolverse, 2: si lo estamos resolviendo, y cómo, de manera que se pueda demostrar que lo hicimos "ingenierilmente". espero que esa pequeña descripción que es sumamente importante para guiar nuestro futuro trabajo se alínee en tu comprendimiento con que se entrega siempre el último tag, y si hay 2 uno que anda y otro más reciente que no anda se presentan los dos mostrando qué llegó bien y andando en el viejo y qué no se pudo resolver en el más nuevo

**Consecuencias (lectura de `agent:claude`, a confirmar por el equipo):**

- Hoy el único tag es `v0.1.0`, sobre `84335fb` (merge del PR #6, empaquetado para Arch, 2026-11-26). Es anterior a `gameStartProtection` (PR #8, `main@804ac70`, 2026-12-10). Con esta regla, hoy se entregaría `v0.1.0`.
- Para que `gameStartProtection` y el challenge firmado entren en lo que ve el jurado hace falta un tag nuevo sobre `main` (por ejemplo `v0.2.0`). Es una propuesta; nadie lo decidió.
- El informe (Cap. XIII, «Repositorio oficial y versión entregada») dice que la versión entregada es `Dev@35c6031` y que se identifica por commit, no por tag. Queda desactualizado: hay que cambiarlo, y la regla conviene escribirla en 6.3 Gestión de la Configuración.

## 2026-12-14 18:53 — Gabriel / agent:claude — Estado de los tags y del CI

**Estado:** verificado. Gabriel pasó la lista de la página de GitHub Actions; `agent:claude` la contrastó con `gh api repos/stefanomerinoderui/quark-anticheat/actions/runs` y coincide. Workflow: «Arch packages» (`arch-packages.yml`). Horas en UTC−3.

| Corrida | Evento | Rama o tag | Commit | Fecha | Resultado |
|---|---|---|---|---|---|
| #1 | PR #6 abierto | `feat/arch-packaging` | `e9f8c00` | 2026-11-26 19:06 | falló |
| #2 | PR #6 sincronizado | `feat/arch-packaging` | `db83eb5` | 2026-11-26 19:15 | ok |
| #3 | push | `main` | `84335fb` | 2026-11-26 19:18 | ok |
| #4 | push de tag | `v0.1.0` | `84335fb` | 2026-11-26 19:20 | ok (release y repositorio de pacman firmados) |
| #5 | PR #7 abierto | `docs/arch-quickstart` | `4f8a3ab` | 2026-11-26 20:42 | ok |
| #6 | push | `main` | `312c3a2` | 2026-11-26 20:51 | ok |
| #7 a #10 | PR #8 abierto y sincronizado | `feature/gameStartProtection` | `cf2558f`, `05551a3`, `74dd2db`, `1499c48` | 2026-12-10 00:15 a 01:25 | ok |
| #11 | push | `main` | `804ac70` | 2026-12-10 09:57 | ok |
| #12 | PR #9 abierto | `build/recoil-sdk-bump` | `8b0020d` | 2026-12-10 10:34 | ok |

La única corrida en rojo es la #1, el primer intento del PR #6; la #2 ya pasó y no afecta lo entregado. El release de `v0.1.0` (corrida #4) salió bien. Lo que el CI comprueba es que los paquetes de Arch compilan, y con el tag además los firma y publica; no corre las pruebas en la VM.

## 2026-12-14 18:18 — Gabriel — Ramas: pasar a desarrollo basado en trunk, al menos para la documentación

**Estado:** propuesta, pendiente de acuerdo con Stefano. No se escribió todavía en el informe.

Texto de Gabriel:

> recordame el estado actual de las ramas para ver en que rama subo las imagenes. mi local está en la rama dev/docs pero me parece que tenemos que pasar a un desarrollo basado en trunk capaz al menos con la documentación, o subirla directamente a main. esa decisión también es relevante para dejar documentada, bien fundamentada y que llegue al informe final en el capitulo que corresponda

**Propuesta (`agent:claude`):** ramas cortas desde `main` que vuelven por PR, una por tema (por ejemplo `docs/capturas-inpi`, `docs/origen-nombre-quark`, `docs/registro-2026-12-14`). Motivos: `dev/docs` está 16 commits detrás de `main` y tiene solo 2 propios; las ramas cortas ya son trunk-based en la práctica y así funcionó la del origen del nombre; un PR deja revisión y CI antes de entrar a `main`, mientras que subir directo a `main` saltea las dos cosas. Los 2 commits de `dev/docs` pueden pasar a `main` por PR y la rama se cierra. Va al Cap. VI, 6.3 Gestión de la Configuración, que hoy solo dice que se usa control de versiones. Como Stefano también sube a `main`, la decisión necesita su acuerdo.

## 2026-12-14 18:45 — Gabriel — Challenge firmado: primero sin TPM, después investigar TPM

**Estado:** decidido por Gabriel.

Texto de Gabriel:

> propongo ir de a pasos. primero implementar la solucion sin tpm que propones, antes de que stefano la mire para que su ok no sea bloqueante ya que no estamos empujando nada crítico y business logic breaking a ningún entorno producción. luego quiero aprender suficiente de la implemetación como para poder practicamente afirmar que yo la hice, y una vez cumplido eso iniciar i+d en la solución que incluya tpm porque me parece válida ahora ya que EACv2 la usa.

**Consecuencias:** el paso 1 se implementó el mismo día en la rama `feature/attest-challenge` (sin subir al cierre de este registro). Diseño en [[Challenge-Response-Diseno]]; el protocolo implementado se documenta en `02-Technical/Attestation-Challenge.md` de esa rama. La investigación con TPM queda para después de que Gabriel domine la implementación.

## 2026-12-14 18:56 — Gabriel — El repo es la fuente de verdad

**Estado:** decidido por Gabriel. Escrito como regla en `AGENTS.md` y en [[Vault-Guide]].

Texto de Gabriel:

> metelo al repo. el repo es la fuente de verdad. nada de los documentos que generemos acá puede quedar sólo acá sin estar al repo porque el repo nos da trazabilidad de manera barata y una única fuente de conocimiento para alinearme a mi stefano y nuestros agentes llm

**Consecuencias:** todo documento generado con agentes (Claude Docs, chats, notas de trabajo) se pasa al vault en Markdown, con fecha y origen. Los cinco documentos del día entraron como notas: [[Relato-Kernel-Recompilado]], [[EACv2-vs-Quark]], [[Challenge-Response-Diseno]], [[Encuesta-Reddit]] y [[Cuenta-X]].

## 2026-12-14 19:37 — Gabriel — Integración diferenciada: documentación directo a main, código por PR

**Estado:** decidido por Gabriel; cierra la entrada de las 18:18. Falta que Stefano lo conozca. La regla técnica en GitHub queda pendiente de verificar.

Textos de Gabriel:

> Sí, mergealas a main

(19:34, en respuesta a la propuesta de registrar la documentación directamente en `main` y fusionar las ramas de documentación del día.)

> a ese choque me referia con analizar una estrategia de ramas que no ralentice ni entorpezca porque la documentación no es necesario que pase por un PR hacia main en este proyecto

(19:33.)

> Agregá esta decisión de prs diferenciados a main al informe donde corresponda incluyendo por qué apareció como punto de dolor. Estaría bueno si se puede poner una regla en el repo que creo que sólo stefano puede pero verificá, de no permitir push a main a menos que solo modifique los dirs de documentación.

(19:37.)

**Hechos que motivaron la decisión (`agent:claude`, leídos en git el 2026-12-14):** cuatro ramas abiertas el mismo día tocaban documentación (`docs/origen-nombre-quark`, `docs/registro-2026-12-14`, `docs/ecc-firma-challenge` y `feature/attest-challenge`, esta con código y notas mezclados) y las cuatro agregaban entradas al final de [[AI-Prompt-Log]], con lo que chocaban entre sí al integrarse. `dev/docs` tenía 2 commits propios y 16 de atraso respecto de `main@804ac70`.

**Dónde quedó:** [[Informe-PIF-Avance]] 6.3 («Ramas desde el 2026-12-14: integración diferenciada según el tipo de cambio») y lección 12.3.9.

**Pendiente:** verificar si GitHub permite rechazar *push* directos a `main` que toquen fuera de los directorios de documentación en un repositorio público de una cuenta personal, y quién puede configurarlo (el repositorio es de la cuenta de Stefano).

## 2026-12-14 19:46 — Gabriel — Sin regla de GitHub: disciplina y hook antes del push

**Estado:** decidido por Gabriel; resuelve el pendiente de la entrada de las 19:37.

Texto de Gabriel:

> El objetivo era no tener que esperar ni hacer pr con documentación así que no te apruebo eso. quedará como disciplina de nosotros y los agentes. Sí te apruebo un hook o algun script para que corran agentes siempre antes de pushear para darles tiempo de hacer ammend a los commits y no pushear nada que no sea sólo docs, directo a main

Sin *ruleset* de GitHub ni controles de CI que obliguen a esperar. Según la verificación de otra sesión del 2026-12-14, GitHub no permite restringir por carpetas en este repositorio, público y de una cuenta personal. La regla queda como disciplina del equipo y de los agentes, con un *hook* `pre-push` local que bloquea un *push* a `main` con cambios fuera de la documentación; el *hook* lo arma otra sesión. Reflejado en [[Informe-PIF-Avance]] 6.3 («Cómo se hace cumplir») y 12.3.9.
