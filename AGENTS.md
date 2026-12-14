# Instrucciones para agentes (y personas)

Antes de escribir en el repo, leer:

1. **`docs/obsidian-vault/quark-vault/05-Meta/Append-Only-Standard.md`** (ver su Update 2026-11-14) — solo la **zona de evidencia** es append-only (capturas, Claims-Ledger, Test-Status, Cycle-Log, ADR, el estándar y la guía de trabajo; lista en `EVIDENCE` de `tooling/check_append_only.py`). El resto del vault y el informe entregable se **editan en el lugar**; el historial es git (sin `--force` ni `amend` sobre lo publicado, mensajes de commit que digan qué y por qué). Verificar con `python tooling/check_append_only.py --worktree` (hooks del repo, obligatorios antes de pushear: `git config core.hooksPath .githooks`; ver «Ramas y push»).
2. **`.../05-Meta/Working-Guidelines.md`** — cómo trabajamos de aquí a la defensa (ciclos, evidencia, qué no afirmar).
3. **`.agents/AGENTS.md`** (rama `Dev`) — reglas de código C y `make lint`.

Reglas rápidas:
- El vault es la fuente de verdad; `docs/*.md` son stubs.
- No afirmar nada que no esté medido o citado (commit, `archivo:línea`, captura). Marcar `UNVERIFIED` lo inferido.
- Leer el estado de `origin/Dev` (`git fetch`) antes de describir qué hace el código; la rama local puede estar atrasada.
- Firmar entradas como `agent:<modelo>`; fechas reales, nunca retroactivas.

## El repo es la fuente de verdad (regla de Gabriel, 2026-12-14)
> «el repo es la fuente de verdad. nada de los documentos que generemos acá puede quedar sólo acá sin estar al repo porque el repo nos da trazabilidad de manera barata y una única fuente de conocimiento para alinearme a mi stefano y nuestros agentes llm» (Gabriel, 2026-12-14)

- Todo documento generado con un agente (Claude Docs, artefactos, chats, notas de trabajo, parches) termina en el repo, en el vault y en Markdown. Un documento que existe solo fuera del repo no cuenta como hecho.
- Cada nota lleva fecha y origen: dónde se generó, con qué herramienta, a pedido de quién, y el enlace al original si lo hay. Desde que entra al repo, la versión vigente es la del repo.
- Se sube directo a `main`, sin PR, porque es documentación (ver «Ramas y push»).
- La sesión que genera el documento también deja su entrada en `06-Cycles/AI-Prompt-Log.md`.

## Ramas y push (regla de Gabriel, 2026-12-14)
> «El objetivo era no tener que esperar ni hacer pr con documentación así que no te apruebo eso. quedará como disciplina de nosotros y los agentes. Sí te apruebo un hook o algun script para que corran agentes siempre antes de pushear para darles tiempo de hacer ammend a los commits y no pushear nada que no sea sólo docs, directo a main» (Gabriel, 2026-12-14)

- **Documentación** (todo lo que está en `docs/` y cualquier archivo `.md`): directo a `main`, sin PR y sin esperar CI. Cada commit toca solo documentación.
- **Código** (todo lo demás, incluidos `.githooks/`, `tooling/` y `.github/`): rama corta desde `main` y PR; lo revisa Stefano.
- **Antes de pushear**, toda persona o agente activa los hooks una vez por clon: `git config core.hooksPath .githooks`. El `pre-push` (entra con el PR #10) aborta un push a `main` si algún commit nuevo toca algo que no es documentación, y lista commit y archivos. Se corrige antes de que salga: sacar esos archivos con `git commit --amend` o `git rebase -i`, o llevar el cambio a una rama con PR. No usar `--no-verify`.
- Traer `main` del remoto antes de pushear (`git pull`) y nunca `--force`.
- Es disciplina del equipo, no un bloqueo de GitHub: en este repo (público, de cuenta personal) GitHub no ofrece reglas que bloqueen un push por carpeta, y un check obligatorio haría esperar a la documentación.

## Requisito de entrega: TODOS los capítulos deben estar desarrollados
Fuente: `docs/RR-97-23-Reglamento-de-Proyecto-Integrador-Final.md` (Art. 22 y Art. 24) y exigencia explícita de la cátedra (2026-11-14): sin **todos** los capítulos completados no se habilita la defensa.

- Deben tener contenido real: Resumen, Índice, **Cap. I a XIII**, **Conclusiones**, **Bibliografía** (APA) y **Anexos I–III**. Un "[A completar]", "Pendiente" o una lista de secciones previstas **no cuenta** como capítulo desarrollado.
- Cada capítulo debe cubrir los puntos que el Art. 24.3 enumera para él (p. ej. Cap. II: fuentes, instrumentos, datos, gráficos, análisis, conclusiones; Cap. VIII: marca, clases internacionales, búsqueda INPI; Cap. XI: CANVAS y oportunidades; Cap. XII: aspectos positivos y a mejorar).
- Honestidad antes que relleno: si un dato no existe (p. ej. una encuesta no hecha), el capítulo se desarrolla con lo que sí hay (relevamiento documental, método, alcance, limitaciones) y lo dice; no se inventan datos, fechas ni citas. Las búsquedas INPI y datos de encuestas las debe aportar una persona.
- Forma de redacción (Art. 21): **impersonal**, verbos en **presente y afirmativo**, formato uniforme, sin desarrollos teóricos ni discusiones ajenas al proyecto.
- Forma del documento (Art. 20): A4; márgenes sup/inf 2,5 cm, izq/der 3 cm; interlineado doble; Times New Roman 12 (notas 10); cada capítulo en hoja aparte con carátula de capítulo; bibliografía APA; anexos con numeración propia "página X de Y"; unidades SI/SIMELA.
- Entrega: copia del PIF por correo a la Dirección de Carrera **5 días hábiles antes** de la defensa (Art. 14); defensa pública de hasta **45 min** (Art. 16); nota mínima 6.
- Generar el documento para revisión con `sh tooling/build_informe.sh` (pandoc + tectonic); fuente única: el informe del vault.
- Estado al 2026-11-14 de lo que sigue en placeholder en `Informe-PIF-Avance.md`: Cap. II (encuesta), IV (mapeo de competencia), VII, VIII, IX (modelo de datos, infraestructura), XI (CANVAS), XII, Conclusiones, Anexo I. Verificar con `grep -n "A completar\|Pendiente"` antes de dar el informe por listo. Los agregados van como `## Update` (append-only) o en una nota consolidada `Informe-PIF-v2` acordada por ambos.

## Autodocumentación de prompts (CAT-IA)
Las sesiones de terminal no tienen enlace compartible. Al terminar cada tarea, agregar una entrada **resumida** (no textual) a `docs/obsidian-vault/quark-vault/06-Cycles/AI-Prompt-Log.md`: qué se pidió y qué se produjo. Si el prompt remite a un archivo ("ejecutá X"), resumir las instrucciones de ese archivo con su ruta. Detalle y reglas en ese registro; la declaración de uso de IA del informe se apoya en él.
