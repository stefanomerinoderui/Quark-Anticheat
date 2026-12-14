---
title: Encuesta de Reddit lista para publicar
tags: [validacion, encuesta, reddit, comunidad]
status: canonical
created: 2026-12-14
source: Claude Doc (https://claude.ai/artifact/J1kA6hPteBJRgUWGjqxFF2)
---

# Encuesta de Reddit lista para publicar

**Origen.** Documento redactado el 2026-12-14 con Claude (Anthropic) a través de Claude Duet, a pedido de Gabriel, y pasado al repo el mismo día por `agent:claude` sin cambios de contenido, salvo este encabezado. Desde ahora la versión vigente es esta nota; el Claude Doc queda como copia de trabajo.

Relacionadas: [[Cuenta-X]] · [[Informe-PIF-Avance]] (2.3, 2.4.3, 2.5.1, 7.4, 8.5).

**Estado al 2026-12-14.** Nada publicado. El post enlaza `github.com/billones142/quark-anticheat`; la nota [[Cuenta-X]] usa `github.com/stefanomerinoderui/Quark-Anticheat`, que es a donde lleva hoy el repositorio. Conviene unificar el enlace antes de publicar.

La encuesta principal pasa de unos 50 ítems a 25 o 26 según el perfil, con 17 en escala Likert, y cada ítem responde a una hipótesis del Cap. II (H-D1 a H-D3) o a un criterio de refutación (R3, R4). Se suma una encuesta breve de 8 ítems para desarrolladores. Nada está publicado: crear el formulario, escribir a moderadores y postear queda para cuando lo decidas.

## Qué cambió respecto del borrador

El punto de partida es el cuestionario completo del documento "borrador" de Drive (5 de octubre de 2026), unos 50 ítems, y el recorte que ya proponían las diapositivas del 30 de septiembre: 25 ítems, 6 características, 5 condiciones de adopción, 2 preguntas abiertas y una encuesta aparte para desarrolladores. Se aplicó ese recorte y se ataron los ítems a las hipótesis del Cap. II.

| Cambio | Motivo |
| --- | --- |
| Características de 9 a 6: se unen canal firmado con atestación, y monitoreo de variables con fallo cerrado; el SDK pasa a la encuesta de desarrolladores | Es el recorte de las diapositivas; el SDK solo lo puede valorar quien integra juegos |
| Salen distribución (1.4), motivos para usar Linux (1.5), las cuatro preguntas abiertas de 2.4.1, 3.2.1, 4.3 y 4.4, y la pregunta de la característica que más rechazo genera (2.4) | No responden a ninguna hipótesis; el rechazo ya lo cubren el ítem R1 y la abierta AB2 |
| De la actitud hacia los anticheats de kernel quedan privacidad y seguridad (2.2b y 2.2c); salen eficacia y rendimiento | Son las dos objeciones que pueden refutar (R3) |
| De la actitud hacia el código abierto quedan confianza y evasión (2.3a y 2.3b); salen 2.3c y 2.3d | 2.3c pregunta dos cosas a la vez; 2.3d repite la característica "límites publicados" |
| "En ninguna circunstancia instalaría un módulo de kernel de terceros" deja de ser una condición y pasa a ser un ítem propio (R1) | Es la medida directa del criterio de refutación R3 |
| Sale "desinstalar con un solo comando" (3.1f) | Las diapositivas fijan 5 condiciones |
| Windows: queda solo "dejaría de usar Windows por completo" (3.2a), y para quien usa solo Linux, "empezaría a jugar títulos que hoy evito" (3.3a) | Cada persona ve uno de los dos; ambos se presentan como intención declarada |
| La pregunta de la comunidad de origen se reemplaza por un enlace distinto por subreddit con esa respuesta ya completada | Ahorra un ítem y permite comparar comunidades |
| El texto que describe Quark se corrige: el módulo de kernel está en C (el borrador decía Rust), el demonio en Rust, y se agrega BPF-LSM | Coincide con el README de main a la fecha |
| La encuesta de desarrolladores suma un ítem sobre la licencia GPLv3 del SDK | Una biblioteca GPLv3 enlazada obliga a liberar el juego, y eso puede pesar en R4 más que el interés técnico |

El tiempo de respuesta estimado baja de 10 a 12 minutos a unos 6 o 7, pero es una estimación (UNVERIFIED hasta el piloto). En el post se anuncia el tiempo que mida el piloto.

## Encuesta principal (español)

Cada persona responde 25 ítems si usa solo Linux y 26 si no (P7 es condicional), más la pantalla de consentimiento. La columna Hipótesis dice qué mide cada ítem; "Segmento" son las variables de perfil para cruzar.

**Pantalla de inicio.** Esta encuesta forma parte del proyecto final de grado de dos estudiantes de Ingeniería en Sistemas de Información de la Universidad de la Cuenca del Plata (Argentina). Es anónima y voluntaria: no pedimos nombre, correo ni usuario de Reddit, y podés dejarla cuando quieras. Las respuestas se analizan solo en forma agregada.

**C0.** ¿Tenés 18 años o más y aceptás participar? Sí / No (con No, la encuesta termina).

### Bloque 1. Perfil

| ID | Pregunta | Respuestas | Hipótesis |
| --- | --- | --- | --- |
| P1 | ¿Cómo describirías tu nivel técnico? | Usuario: evito la terminal / Usuario avanzado: uso la terminal con ayuda de guías / Técnico: administro sistemas, programo o compilo software / Especialista: kernel, drivers, seguridad o bajo nivel | Segmento |
| P2 | ¿Qué roles te describen? (varias) | Jugador casual / Jugador competitivo / Desarrollador de videojuegos / Desarrollador de otro software / Administrador de sistemas / Seguridad informática / Contribuidor de software libre / Estudiante / Otro | Segmento; quien marca "Desarrollador de videojuegos" ve al final el enlace a la encuesta breve |
| P3 | ¿Hace cuánto usás GNU/Linux? | Menos de 1 año / 1 a 3 / 3 a 5 / 5 a 10 / Más de 10 | Segmento |
| P4 | ¿Cómo usás Linux hoy? | Solo Linux en todos mis equipos / Linux principal con Windows en dual boot / Linux principal con Windows en máquina virtual / Linux y Windows en equipos distintos / Windows principal y Linux de vez en cuando | H-D1, H-D2; filtro de P7, W1 y W2 |
| P5 | ¿Con qué frecuencia jugás multijugador en línea? | Nunca / Algunas veces al año / Mensualmente / Semanalmente / Diariamente | Filtro del indicador de H-D1 |
| P6 | ¿Dejaste de jugar, o nunca pudiste jugar, algún título por su anticheat? | Sí / No / No sé | H-D1 |
| P7 | (Si en P4 no eligió "Solo Linux") ¿Qué te impide usar solo Linux? (varias) | Juegos con anticheat incompatible / Otros juegos incompatibles / Software de trabajo o estudio / Software creativo / Hardware o drivers / Costumbre / Otro | H-D1 |

### Texto que se muestra antes del bloque 2

Quark Anticheat es un prototipo académico formado por un módulo de kernel (en C), un servicio en espacio de usuario (en Rust) que también usa programas BPF-LSM, y una biblioteca para que los juegos lo integren. Sus características son:

- Código abierto (GPLv3): cualquiera puede revisar qué hace, qué datos usa y qué privilegios pide.
- Protección de memoria desde el kernel: otros programas no pueden leer ni modificar la memoria del juego, tampoco los que corren como root.
- Integridad del juego: el juego puede pedir que se vigilen valores como la salud o la munición, y se cierra si alguien los altera o si el anticheat deja de funcionar.
- Detección de máquinas virtuales: la versión final se niega a proteger juegos dentro de una VM.
- Canal firmado y atestación: solo la herramienta oficial, con firma criptográfica, activa o desactiva la protección, y el sistema informa al juego si está activo y si es una versión de prueba.
- Límites publicados: el proyecto documenta qué no puede detectar.

### Bloque 2. Interés y actitudes

I1 a I6: escala de 1 (Nada interesante) a 5 (Muy interesante), más "No sé / No entiendo". Filas en orden aleatorio. A1 a O2: escala de 1 (Totalmente en desacuerdo) a 5 (Totalmente de acuerdo).

| ID | Ítem | Hipótesis |
| --- | --- | --- |
| I1 | Código abierto y auditable | H-D3 (apertura) |
| I2 | Protección de memoria desde el kernel | H-D3 (mecanismo, para comparar) |
| I3 | Integridad del juego: vigilancia de valores y cierre si el anticheat falla | H-D3 (mecanismo) |
| I4 | Detección de máquinas virtuales | H-D3 (mecanismo) |
| I5 | Canal firmado y atestación del estado de protección | H-D3 (mecanismo) |
| I6 | Publicación de lo que el sistema no puede detectar | H-D3 (apertura) |
| A1 | Un anticheat de kernel es un riesgo para mi privacidad. | R3 |
| A2 | Un anticheat de kernel es un riesgo para la seguridad de mi sistema. | R3 |
| O1 | Confiaría más en un anticheat de kernel de código abierto que en uno cerrado. | H-D3, supuesto S4 |
| O2 | Publicar el código de un anticheat facilita que los tramposos lo evadan. | R3 (ítem en contra del proyecto, a propósito) |

### Bloque 3. Adopción

C1 a C5: "¿Qué tan probable es que instales Quark…?", de 1 (Muy improbable) a 5 (Muy probable). R1, W1 y W2: escala de acuerdo.

| ID | Ítem | Hipótesis |
| --- | --- | --- |
| C1 | …si un juego que quiero jugar lo requiere. | H-D1 (línea base) |
| C2 | …si está en los repositorios oficiales de mi distribución. | Diseño |
| C3 | …si el módulo solo se carga mientras el juego está abierto. | Diseño (hoy el paquete DKMS lo carga al arranque) |
| C4 | …si funciona con Secure Boot mediante un módulo firmado. | Diseño |
| C5 | …si una auditoría de seguridad independiente lo revisó. | H-D3 |
| R1 | En ninguna circunstancia instalaría un módulo de kernel de terceros para jugar. | R3 (control: se espera inverso a C1–C5) |
| W1 | (Si no usa solo Linux) Si los juegos que hoy te hacen usar Windows funcionaran en Linux, dejaría de usar Windows por completo. | H-D1, H-D2 (intención declarada) |
| W2 | (Si usa solo Linux) Si Quark existiera, empezaría a jugar títulos que hoy evito por su anticheat. | H-D1 (intención declarada) |

### Bloque 4. Propuestas (opcionales)

| ID | Pregunta | Hipótesis |
| --- | --- | --- |
| AB1 | ¿Qué agregarías o cambiarías de Quark? | Diseño |
| AB2 | ¿Qué haría que nunca lo instales? | R3 (cualitativo) |

### Cierre

¡Gracias! Si querés seguir el proyecto o proponer algo: repositorio en GitHub (issues y discussions) y, para recibir los resultados, un formulario aparte que no se vincula con tus respuestas. Si desarrollás videojuegos, hay una encuesta de 2 minutos para vos: \[enlace a la encuesta de desarrolladores\].

## Encuesta breve para desarrolladores

Ocho ítems, unos 2 minutos (UNVERIFIED hasta el piloto). Se difunde en r/gamedev y desde el cierre de la encuesta principal. Lleva la misma pantalla de consentimiento (C0). D4 a D7 usan la escala de acuerdo de 1 a 5.

| ID | Pregunta | Respuestas | Hipótesis |
| --- | --- | --- | --- |
| D1 | ¿En qué contexto desarrollás juegos? | Hobby / Indie (solo o equipo chico) / Estudio mediano o grande / Proyecto de código abierto / Estudiante | Segmento |
| D2 | ¿Tu juego actual o el último en que trabajaste tiene multijugador en línea competitivo? | Sí / No / En planes | Segmento |
| D3 | ¿Ese juego funciona en Linux? | Sí, nativo / Sí, vía Proton / No / No sé | H-D1 (oferta) |
| D4 | La falta de un anticheat que funcione en Linux influyó en no dar soporte a Linux en algún proyecto mío. | Acuerdo 1 a 5 | H-D1 (oferta) |
| D5 | Consideraría integrar en mi juego un SDK anticheat de código abierto. | Acuerdo 1 a 5 | R4 |
| D6 | Que el SDK tenga licencia GPLv3 sería un impedimento para usarlo en mi juego. | Acuerdo 1 a 5 | R4 |
| D7 | Necesitaría una verificación del lado del servidor para confiar en el estado del anticheat. | Acuerdo 1 a 5 | Diseño (atestación) |
| D8 | ¿Qué técnicas de trampa ves en tu juego, o qué le pedirías a un anticheat para Linux? (opcional) | Abierta | Diseño |

D6 merece tu decisión: hoy todo el proyecto es GPLv3 (Cap. VIII), y un juego cerrado que enlace el SDK tendría que liberarse. Si en D6 domina el acuerdo, el Cap. VIII puede discutir una licencia más permisiva solo para el SDK; no se cambia nada sin que lo decidan vos y Stefano.

## Plan de análisis por hipótesis

OBS-07 pide datos con n y análisis. Este plan fija, antes de publicar, qué indicador decide cada hipótesis y con qué umbral, para que el resultado no se interprete a posteriori. Los umbrales son una propuesta del equipo y conviene confirmarlos con el profesor Lapertosa antes de abrir la encuesta.

| Hipótesis | Indicador | Se sostiene si (propuesta) | Se debilita o refuta si |
| --- | --- | --- | --- |
| H-D1 demanda insatisfecha | % "Sí" en P6 entre quienes juegan en línea al menos una vez por mes (P5); % que marca "anticheat incompatible" en P7; mediana de C1; % de acuerdo (4 o 5) en W1 y W2; D4 en desarrolladores | P6 "Sí" ≥ 50 % y "anticheat incompatible" es una de las dos barreras más marcadas en P7 | P6 "Sí" < 25 %: el anticheat no es una barrera frecuente en la muestra |
| H-D2 segmento creciente | Reparto de P4; % de acuerdo en W1 entre quienes usan Windows | La encuesta no mide la cuota de mercado: H-D2 sigue apoyada en la Steam Survey, y la encuesta solo aporta el potencial de migración (intención declarada) | Ninguno desde la encuesta |
| H-D3 la apertura es el diferencial | % de acuerdo en O1; mediana de I1 e I6 frente a I2–I5 (prueba de rangos con signo de Wilcoxon, pareada por persona); mediana de C5 | O1 de acuerdo ≥ 60 % e I1 no menor que la mayor de I2–I5 | O1 de acuerdo < 40 %, o I1 claramente menor que el mecanismo |
| R3 rechazo al kernel o a la apertura | % de acuerdo en R1 y en O2; A1 y A2; temas de AB2 | — | R1 de acuerdo > 50 % refuta; O2 de acuerdo > 50 % debilita H-D3 |
| R4 desinterés de desarrolladores | D5 y D6 | — | Ningún desarrollador con D5 de acuerdo, o D6 de acuerdo en la mayoría |

**Cómo se informa.** Para cada ítem: n válido, porcentaje de acuerdo (4 o 5 en la escala) con intervalo de confianza del 95 % (Wilson) y mediana. Cruces por perfil: P1 (nivel técnico) y P4 (solo Linux o no), con prueba de chi cuadrado o de Mann-Whitney. También se informan respuestas iniciadas y completas, tasa de finalización, tiempo mediano y n por comunidad de origen.

**Cuántas respuestas hacen falta.** Para un porcentaje cercano al 50 %, el margen de error al 95 % es de unos ±18 puntos con 30 respuestas, ±14 con 50 y ±10 con 100. La meta propuesta es 100 respuestas completas en la principal; con menos de 30 desarrolladores, la encuesta breve se informa de forma descriptiva. Como el muestreo es por autoselección, el margen es solo orientativo y los resultados no se extrapolan a todos los usuarios de Linux (limitación ya declarada en 2.3).

**Qué va al informe.** Cap. II 2.4 suma una subsección con estos indicadores, 2.5.1 pasa de hipótesis provisional a contrastada, y el Anexo I.4 recibe las respuestas exportadas sin editar.

## Subreddits candidatos

Las reglas de cada comunidad las lee Gabriel en Firefox: Reddit no se puede abrir desde el navegador de Claude, así que nada de lo que sigue sobre reglas está verificado. Hasta leerlas, la recomendación es escribir a los moderadores de todas antes de postear, como ya prevén el Cap. II (2.3) y el Cap. VII (7.4), y publicar una sola vez por comunidad.

| Comunidad | Encuesta | Por qué | Prioridad |
| --- | --- | --- | --- |
| r/linux\_gaming | Principal | Público central de H-D1; ya figura en el Cap. VII | Alta |
| r/SteamDeck | Principal | Jugadores en Linux que no necesariamente se identifican como usuarios de Linux; reduce el sesgo técnico | Alta |
| r/gamedev | Desarrolladores | Único canal previsto para R4; ya figura en el Cap. VII | Alta |
| r/linux | Principal | Usuarios de Linux en general, más críticos con los componentes de kernel: sirve para R3 | Media |
| r/opensource | Principal | Mide si la apertura pesa fuera del público gamer (H-D3) | Media |
| r/NobaraProject | Principal | Distribución de referencia del proyecto, orientada a juegos | Baja |
| r/SampleSize | Principal | Comunidad dedicada a encuestas (de memoria, sin verificar); suma n pero con población menos específica, así que se analiza aparte | Baja |
| Comunidades en español | Principal en español | El español suma 4,52 % de Steam (Cap. II 2.4.3); falta identificar cuáles tienen público de Linux o juegos | Media, a identificar |

**Qué revisar en el reglamento de cada una.** Las reglas suelen estar en la barra lateral o en la wiki del subreddit. Para cada comunidad: si permite encuestas o las limita a ciertos días o a un flair; si pide aprobación previa de los moderadores; si la autopromoción (enlazar el repositorio propio) tiene límites; qué idioma acepta; y si exige antigüedad o karma mínimos a la cuenta que postea.

| Comunidad | ¿Permite encuestas? | ¿Pide aprobación de mods? | Flair o día | Idioma | Mínimo de cuenta | Notas |
| --- | --- | --- | --- | --- | --- | --- |
| r/linux\_gaming |  |  |  |  |  |  |
| r/SteamDeck |  |  |  |  |  |  |
| r/gamedev |  |  |  |  |  |  |
| r/linux |  |  |  |  |  |  |
| r/opensource |  |  |  |  |  |  |
| r/NobaraProject |  |  |  |  |  |  |
| r/SampleSize |  |  |  |  |  |  |

Si un reglamento no dice nada sobre encuestas, el mensaje a moderadores de la sección siguiente sirve igual para preguntar.

## Borrador del post

Parte del texto del borrador de octubre. Cambios: se dice desde el título que el proyecto es propio (las reglas de autopromoción suelen pedirlo), se aclara que no se vende nada, se promete volver con los resultados y se corrige el enlace del repositorio. El tiempo entre corchetes se reemplaza por el que mida el piloto.

### Español

**Título:** \[Encuesta académica, anónima, \~7 min\] ¿Instalarías un anticheat de kernel para Linux si fuera de código abierto?

Somos Gabriel y Stefano, estudiantes de Ingeniería en Sistemas en la Universidad de la Cuenca del Plata (Argentina). Nuestro proyecto final es Quark Anticheat, un prototipo de anticheat de kernel para Linux, de código abierto (GPLv3). Empezó porque los dos usamos Linux y hay juegos competitivos que no podemos jugar por su anticheat.

Queremos saber qué piensan quienes usan Linux, juegan o desarrollan juegos: qué les interesa, qué les preocupa y qué haría falta para que lo instalen. Las críticas nos sirven tanto como el apoyo; hay preguntas pensadas para que nos digas que la idea no te convence.

Es anónima (no pedimos nombre, correo ni usuario), dura unos \[7\] minutos y no vendemos nada. Cuando cerremos, publicamos los resultados agregados en este mismo subreddit.

Encuesta: \[enlace\]\
Código: github.com/billones142/quark-anticheat

### English

**Title:** \[Academic survey, anonymous, \~7 min\] Would you install a kernel-level anticheat on Linux if it were open source?

We're Gabriel and Stefano, Systems Engineering students at Universidad de la Cuenca del Plata (Argentina). Our final-year project is Quark Anticheat, a prototype kernel-level anticheat for Linux, open source under GPLv3. It started because we both run Linux and can't play some competitive games because of their anticheat.

We'd like to hear from people who use Linux, play games or make them: what interests you, what worries you, and what it would take for you to install something like this. Criticism is as useful to us as support; some questions are there precisely so you can tell us the idea doesn't convince you.

It's anonymous (no name, email or username), takes about \[7\] minutes, and we're not selling anything. When it closes, we'll post the aggregated results here.

Survey: \[link\]\
Code: github.com/billones142/quark-anticheat

### Mensaje a moderadores (inglés)

**Asunto:** Permission to post an academic survey

Hi, we're two Systems Engineering students from Argentina working on our final-year project, an open-source (GPLv3) kernel-level anticheat prototype for Linux. We'd like to post a single anonymous survey (about \[7\] minutes, no personal data, nothing for sale) asking the community what they think of the idea, including whether they'd reject it. We'd post once, answer comments, and share the aggregated results here afterwards. Below is the draft post. Would that be OK under your rules, and is there a day or flair you'd prefer? Thanks for your time.

El post para r/gamedev es el mismo con el enlace a la encuesta de desarrolladores y "takes about 2 minutes".

## Versión en inglés

Mismos IDs, mismas escalas y misma lógica condicional que la versión en español.

### Main survey

**Start screen.** This survey is part of the final-year project of two Systems Engineering students at Universidad de la Cuenca del Plata (Argentina). It is anonymous and voluntary: we don't ask for your name, email or Reddit username, and you can stop at any time. Answers are only analysed in aggregate.

**C0.** Are you 18 or older and do you agree to take part? Yes / No

**About you**

- **P1.** How would you describe your technical level? User: I avoid the terminal / Power user: I use the terminal with guides / Technical: I administer systems, program or compile software / Specialist: kernel, drivers, security or low-level work
- **P2.** Which roles describe you? (select all) Casual player / Competitive player / Game developer / Other software developer / Sysadmin / Security / Free software contributor / Student / Other
- **P3.** How long have you used GNU/Linux? Less than 1 year / 1–3 / 3–5 / 5–10 / More than 10
- **P4.** How do you use Linux today? Only Linux on all my machines / Linux main, Windows in dual boot / Linux main, Windows in a VM / Linux and Windows on different machines / Windows main, Linux occasionally
- **P5.** How often do you play online multiplayer games? Never / A few times a year / Monthly / Weekly / Daily
- **P6.** Have you stopped playing, or never been able to play, a game because of its anticheat? Yes / No / Not sure
- **P7.** (If not "Only Linux") What keeps you from using only Linux? (select all) Games with incompatible anticheat / Other incompatible games / Work or study software / Creative software / Hardware or drivers / Habit / Other

**About Quark** (text shown before the next block). Quark Anticheat is an academic prototype made of a kernel module (C), a userspace service (Rust) that also uses BPF-LSM programs, and a library games use to integrate it. Its features: open source (GPLv3), so anyone can check what it does, what data it uses and what privileges it needs; kernel-level memory protection, so other programs, root included, can't read or modify the game's memory; game integrity, so the game can ask to watch values like health or ammo and closes if they're tampered with or if the anticheat stops; virtual machine detection, so the final build refuses to protect games inside a VM; signed control channel and attestation, so only the official signed tool can turn protection on or off and the game is told whether it's active and whether it's a test build; published limits, so the project documents what it can't detect.

**Interest and attitudes.** I1–I6: 1 (Not interesting at all) to 5 (Very interesting), plus "Don't know / don't understand", rows in random order. A1–O2: 1 (Strongly disagree) to 5 (Strongly agree).

- **I1** Open source and auditable · **I2** Kernel-level memory protection · **I3** Game integrity: watched values and closing if the anticheat fails · **I4** Virtual machine detection · **I5** Signed control channel and attestation · **I6** Publishing what the system can't detect
- **A1** A kernel-level anticheat is a risk to my privacy.
- **A2** A kernel-level anticheat is a risk to my system's security.
- **O1** I would trust an open-source kernel anticheat more than a closed one.
- **O2** Publishing an anticheat's source code makes it easier for cheaters to bypass it.

**Adoption.** C1–C5: "How likely would you be to install Quark…", 1 (Very unlikely) to 5 (Very likely). R1, W1, W2: agreement.

- **C1** …if a game I want to play requires it. · **C2** …if it's in my distribution's official repositories. · **C3** …if the module only loads while the game is running. · **C4** …if it works with Secure Boot through a signed module. · **C5** …if an independent security audit reviewed it.
- **R1** I would never install a third-party kernel module to play games.
- **W1** (If not "Only Linux") If the games that keep me on Windows worked on Linux, I would stop using Windows entirely.
- **W2** (If "Only Linux") If Quark existed, I would start playing games I avoid today because of their anticheat.

**Your ideas** (optional). **AB1** What would you add to or change in Quark? **AB2** What would make you never install it?

**Closing.** Thanks! To follow the project or suggest something: GitHub repository (issues and discussions). To get the results, use this separate form, which isn't linked to your answers: \[link\]. If you make games, there's a 2-minute survey for you: \[link\].

### Game developer survey

- **D1.** In what context do you make games? Hobby / Indie (solo or small team) / Mid-size or large studio / Open-source project / Student
- **D2.** Does your current or most recent game have competitive online multiplayer? Yes / No / Planned
- **D3.** Does that game run on Linux? Yes, native / Yes, through Proton / No / Not sure
- **D4.** The lack of an anticheat that works on Linux influenced not supporting Linux in a project of mine. (1–5)
- **D5.** I would consider integrating an open-source anticheat SDK into my game. (1–5)
- **D6.** The SDK being GPLv3 would be an obstacle to using it in my game. (1–5)
- **D7.** I would need server-side verification to trust the anticheat's status. (1–5)
- **D8.** What cheating techniques do you see in your game, or what would you ask of a Linux anticheat? (optional)

## Pasos antes de publicar

Con la defensa entre principios y mediados de febrero de 2027 y la copia del PIF a la Dirección 5 días hábiles antes, la encuesta necesita estar abierta en la segunda quincena de diciembre para juntar respuestas durante unas tres semanas y analizarlas a fines de enero. Si eso no entra, la otra salida de OBS-07 es acordar con la cátedra un alcance documental.

- [ ] Confirmar con el profesor Lapertosa el instrumento, los umbrales del plan de análisis y si hace falta un aval institucional para encuestar a terceros (el borrador de octubre lo dejaba como condición)
- [ ] Revisar con Stefano el texto de presentación de Quark y decidir sobre D6 (licencia del SDK)
- [ ] Armar los dos formularios en Google Forms: sin recolectar correos, sin "limitar a 1 respuesta" (exige iniciar sesión), filas de I1–I6 en orden aleatorio, lógica condicional de P7, W1 y W2, y un formulario aparte para quien quiera los resultados
- [ ] Agregar al final de cada formulario una pregunta de origen y generar un enlace precompletado por comunidad
- [ ] Piloto con 5 a 10 personas: medir el tiempo real y corregir lo que confunda; actualizar el tiempo del post
- [ ] Leer las reglas de cada subreddit y escribir a los moderadores con el mensaje de arriba
- [ ] Publicar un post por comunidad, en inglés y español según corresponda, desde una cuenta propia
- [ ] Cerrar, exportar las respuestas sin editar al Anexo I.4 y completar el Cap. II con el plan de análisis

## Fuentes

- Repositorio billones142/quark-anticheat, rama main, commit 804ac70 (10 de diciembre de 2026): docs/Quark\_Encuesta\_Diapositivas.txt; Informe-PIF-Avance.md, Cap. II 2.3, 2.4.3 y 2.5.1, Cap. VII 7.4, Cap. VIII 8.5; README.md; devolución REENTREGA-1 del harness (OBS-07); Handoff-Plan-Largo-Plazo-2026-11-26.md
- Google Drive: documento "borrador" (5 de octubre de 2026), sección "Instrumento de relevamiento: encuesta a stakeholders"; presentación Quark\_Encuesta\_Diapositivas (30 de septiembre de 2026)
- Trello, tablero Quark-anticheat: tarjeta "diseñar encuesta reddit" (Backlog)
