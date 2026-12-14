---
title: EACv2 y Quark: comparación y línea de tiempo de decisiones
tags: [investigacion, eacv2, bpf-lsm, comparacion, decision]
status: canonical
created: 2026-12-14
source: Claude Doc (https://claude.ai/artifact/S9r6QvcYNUpDzg9AXngy3C)
---

# EACv2 y Quark: comparación y línea de tiempo de decisiones

**Origen.** Documento redactado el 2026-12-14 con Claude (Anthropic) a través de Claude Duet, a pedido de Gabriel, y pasado al repo el mismo día por `agent:claude` sin cambios de contenido, salvo este encabezado. Desde ahora la versión vigente es esta nota; el Claude Doc queda como copia de trabajo.

Relacionadas: [[Relato-Kernel-Recompilado]] · [[Proton-Anticheat-Research]] · [[Challenge-Response-Diseno]] · [[Informe-PIF-Avance]] (2.4.6, Cap. XII).

## Resumen

Quark eligió LSM y eBPF como interfaces del kernel en mayo de 2026 y tuvo BPF-LSM funcionando el 5 de octubre de 2026. Epic anunció EAC Linux v2, basado en BPF-LSM y sin módulo de kernel, el 14 de octubre de 2026, nueve días después, y lo lanzó en beta con Fortnite el 2 de diciembre de 2026.

La coincidencia más fuerte es esa: los dos proyectos llegaron por separado a BPF-LSM como mecanismo central para proteger el proceso del juego en Linux. Hay coincidencias parciales en otras tres decisiones: un servicio que corre solo mientras el juego está abierto, el problema del ancla de confianza (quien juega controla su propio kernel y sus parámetros de arranque) y la verificación del estado de protección.

También hay diferencias que conviene decir de frente. Quark mantiene un módulo de kernel propio (kretprobe sobre ptrace\_may\_access) y todavía no exige Secure Boot, TPM 2.0, lockdown, IOMMU ni kexec deshabilitado. EAC v2 no carga ningún módulo, pero exige esas ocho condiciones y las comprueba al iniciar el juego. Es decir, Epic resolvió el ancla de confianza que Quark identificó y dejó como trabajo futuro.

Sobre "EAC v2 opera a nivel de usuario": es correcto a medias. No instala módulo de kernel y su servicio corre en espacio de usuario, pero sus programas eBPF se ejecutan dentro del kernel, enganchados al framework LSM. La descripción más precisa es "sin módulo de kernel propio, con lógica eBPF en el kernel".

La idea temprana de un kernel recompilado para Quark se parece a lo que hizo CachyOS con linux-cachyos-eac, pero esa historia la documenta otro trabajo y acá solo se cita.

## Cómo está implementado EAC Linux v2

### Fechas

| Fecha | Hecho | Fuente | Tipo |
| --- | --- | --- | --- |
| 14 jun 2026 | Epic publica una búsqueda laboral para impulsar capacidades antitrampas en Linux, sin detalles técnicos | GamingOnLinux | Secundaria |
| 14 oct 2026 | Epic anuncia EAC Linux v2: servicio systemd, eBPF, sin módulo de kernel, piloto con Fortnite | Phoronix, GamingOnLinux (citan el anuncio de Epic) | Secundaria; el post de Epic no se pudo leer directo |
| 24 oct 2026 | Se abre un borrador en la wiki de CachyOS para documentar EAC v2 | Repositorio de la wiki de CachyOS | Primaria |
| 29 oct 2026 | CachyOS anuncia que arma un kernel dedicado, linux-cachyos-eac | GamingOnLinux | Secundaria |
| 22 nov 2026 | Release de noviembre de CachyOS con linux-cachyos-eac, eac-setup y eac-status | Phoronix, GamingOnLinux, wiki de CachyOS | Primaria y secundaria |
| 2 dic 2026 | Beta de Fortnite en Linux con EAC v2 | Epic Games (página oficial) | Primaria |

### Qué corre en el kernel y qué en espacio de usuario

- **Espacio de usuario:** un servicio systemd del antitrampas que se inicia solo mientras corre el juego protegido. Verificado en la FAQ de Epic del 2 de diciembre, que dice que EAC v2 no instala ni carga un módulo de kernel.
- **Kernel:** programas eBPF propios de Epic enganchados a BPF-LSM, más funciones de seguridad que ya trae el kernel mainline (lockdown, verificación de firmas, IOMMU). Verificado en la misma FAQ ("mainline kernel features" más eBPF).
- **Arranque y hardware:** Secure Boot y TPM 2.0 con arranque medido para que el antitrampas pueda confiar en que el kernel no fue modificado. Lo reportan Phoronix y GamingOnLinux citando el anuncio.

### Requisitos que comprueba al iniciar el juego

1. Kernel y módulos firmados con claves de confianza.
2. TPM 2.0.
3. Secure Boot con claves de confianza.
4. Arranque medido.
5. IOMMU activo, sin modo passthrough.
6. Lockdown en modo integrity.
7. kexec deshabilitado.
8. BPF LSM activo.

La lista de ocho viene de un resumen de terceros (braindetox, 16 de octubre) y coincide con las comprobaciones que documenta la wiki de CachyOS. Las claves aceptadas, según Phoronix, son las de Canonical, Fedora, Universal Blue, Debian, SUSE, Rocky y la CA UEFI de Microsoft. GamingOnLinux cita a Epic pidiendo "signed kernel, signed kernel modules, and secure boot with attestation" y nombra Ubuntu 22.04 o posterior, Fedora 43 o posterior y Debian 12 o posterior como base.

### Instalación en CachyOS

CachyOS es la distribución con soporte más armado. Desde la versión de noviembre ofrece un kernel opcional, linux-cachyos-eac, firmado por CachyOS, junto con eac-setup (prepara el sistema), eac-status (comprueba los requisitos), un systemd-boot firmado y la clave de firma de CachyOS. Según su wiki, el kernel arranca con estos parámetros:

```
lockdown=integrity
lsm=landlock,lockdown,yama,integrity,bpf
iommu.passthrough=0
intel_iommu=on
module.sig_enforce=1
sysctl.kernel.kexec_load_disabled=1
```

Tres consecuencias prácticas que menciona la wiki: los módulos DKMS no cargan en ese kernel porque no están firmados con la clave de confianza, hay que tener cuidado con BitLocker o LUKS atados al TPM al cambiar la cadena de arranque, y el Steam Deck no está soportado.

### Lo que todavía no ofrece

La FAQ de Epic dice que los torneos no están soportados en Linux y que falta el paso de Valve ("The ball is in Valve's court"). Epic dice haberlo probado en Bazzite, CachyOS, Fedora, Omarchy y Ubuntu. Para Ubuntu, OMG Ubuntu informa que hace falta 26.04 o posterior y un archivo de configuración de GRUB.

## Decisiones de diseño de Quark, con fecha

Cada fecha sale de un documento o un commit que se puede abrir. Donde la fuente es un borrador o una conversación y no una decisión del equipo, se dice. Los commits están en hora de Buenos Aires.

### Antes del anuncio de Epic (hasta el 13 de octubre de 2026)

| Fecha | Qué dijimos o hicimos | Fuente | Fuerza de la evidencia |
| --- | --- | --- | --- |
| 9 abr 2026 | Propuesta: antitrampas de código abierto como módulo de kernel (LKM, Ring 0) | TP1 de Gestión de Proyectos en Drive, creado ese día | Documento contemporáneo |
| 15 may 2026 | El Gantt incluye la tarea "Especificación de hooks de seguridad e intercepción" | quark.xlsx en Drive | Documento contemporáneo |
| may 2026 | LSM, eBPF y Netfilter se nombran como las interfaces del kernel a evaluar; el plan incluye "implementación de hooks LSM básicos" y "supervisión de procesos con eBPF"; el riesgo R4 prioriza LSM por portabilidad; arquitectura en tres piezas (módulo, servicio, SDK) | TPI-GP Avance, fechado "Mayo de 2026" (copia en Drive del 9 de junio, commit 9b9aa22 del 11 de junio) | Documento contemporáneo |
| jun 2026 | Paper y póster del parcial: objetivo "desarrollar un módulo de kernel con ganchos LSM y programas eBPF"; palabras clave Anticheat, eBPF, LSM | Paper (9 jun) y póster (12 jun) en Drive | Documento contemporáneo. Describe el objetivo antes que el código |
| 25 jun 2026 | Primer código de protección en kernel: kretprobes y canal Netlink | Commit 174e467 | Commit |
| hasta el 31 ago 2026 | En una conversación de investigación con un asistente se propone BPF LSM como camino principal, TPM 2.0 y arranque medido como ancla de confianza, y el IOMMU contra ataques DMA | Chat "Kernel-level anticheat development for Linux", última actualización 31 ago | Dirección explorada, no decisión del equipo. Solo se sabe la fecha de la última respuesta |
| 27 ago 2026 | Servicio en espacio de usuario que arranca a demanda por activación de socket de systemd | Commit 6b05ad7 | Commit |
| 31 ago 2026 | Canal de control firmado (ECDSA P-256 con nonce), rechazo a correr dentro de una máquina virtual y reporte de versión verificable | Commits 48cc3f6 y 333bbe2 | Commit |
| 15 sep 2026 | Tarjeta #47 "Definición e implementación de hooks LSM y telemetría eBPF" | Trello, tablero Quark-anticheat | Registro contemporáneo |
| 30 sep 2026 | La documentación de funciones lista "LSM hooks / eBPF telemetry" como pendiente | Commit 40a788a, docs/features.md | Commit |
| 5 oct 2026 | BPF-LSM implementado: hook sobre bpf\_prog\_load, autoprotección, telemetría por ring buffer y bandera bpf\_lsm\_active en la confirmación firmada. El commit anota que se puede desactivar arrancando sin bpf en lsm= | Commit e497dbf (20:05), PR #2 fusionado 20:33 | Commit |
| 5 oct 2026 | La encuesta incluye "atestación del estado de protección", "canal de control firmado", "si el módulo solo se carga mientras el juego está abierto" y "si es compatible con Secure Boot mediante un módulo firmado" | Borrador de encuesta en Drive y chat "Origen del proyecto storytelling" | Borrador contemporáneo |
| hasta el 5 oct 2026 | El análisis de vectores dice que la firma de módulos y el modo lockdown reducen la superficie, pero que el usuario puede compilar su propio kernel, y que eso es un límite estructural | Chat "Origen del proyecto storytelling" | Texto de trabajo, no commit |

### Después del anuncio (desde el 14 de octubre de 2026)

Estas decisiones ya no predicen nada, porque Epic ya había hablado. Sirven para mostrar que el diseño siguió en la misma dirección.

| Fecha | Qué hicimos | Fuente |
| --- | --- | --- |
| 5 nov 2026 | El instalador avisa si BPF-LSM está inactivo y el juego de prueba se niega a correr sin BPF-LSM ("quien hace trampa controla los parámetros de arranque de su propia máquina") | Commits 9741595 y 69cdab6 |
| 13 nov 2026 | Decisión de bitácora: mantener el enfoque de kernel como diferencial porque la industria converge hacia BPF-LSM; TPM 2.0 entra al backlog | Bitácora 20261113, nota Proton-Anticheat-Research, commit 648696d |
| 26 nov 2026 | Paquetes de Arch firmados, con DKMS y una clave por máquina | Commit bdb0c4e |
| 14 dic 2026 | Diseño del desafío de verificación: firma del kernel y confianza en el primer uso ahora, TPM en una segunda fase | Documento de diseño del desafío |

### Una aclaración sobre los ciclos

El Cycle-Log del vault reconstruyó los ciclos C1 a C6 desde git el 11 de noviembre, así que no es una fuente contemporánea. Para fechar decisiones conviene citar el commit o el documento original, no el ciclo. También hubo un hueco sin commits entre el 26 de junio y el 27 de agosto.

## Línea de tiempo

Los diez hitos de abril a diciembre de 2026 están en las dos tablas de la sección anterior. El Claude Doc original los muestra en un gráfico que no se exporta a Markdown: todo lo anterior al 14 de octubre de 2026 lo decidió o lo hizo Quark antes de que Epic dijera cómo iba a ser EAC v2 (BPF-LSM en Quark el 5 de octubre, nueve días antes). Lo posterior ya no predice nada, pero muestra que el diseño siguió en la misma dirección.

## Comparación y qué validó Epic

### Lado a lado

| Aspecto | Quark (diciembre 2026) | EAC Linux v2 (beta, diciembre 2026) |
| --- | --- | --- |
| Módulo de kernel propio | Sí: módulo en C con kretprobe sobre ptrace\_may\_access | No |
| BPF-LSM | Sí, desde el 5 de octubre; el juego de prueba lo exige desde el 5 de noviembre | Sí, es el núcleo; requisito obligatorio |
| Servicio en espacio de usuario | Daemon en Rust activado por socket de systemd, a demanda | Servicio systemd que corre solo con el juego |
| Canal kernel y usuario | Netlink firmado con ECDSA P-256 y nonce | No documentado públicamente |
| Secure Boot y firma de kernel | No exigido; paquetes firmados con clave por máquina | Obligatorio, con claves de distribuciones o de Microsoft |
| TPM 2.0 y arranque medido | En el backlog y en la fase 2 del desafío | Obligatorio |
| Lockdown, IOMMU, kexec | No exigidos | Obligatorios |
| Máquinas virtuales | Rechaza correr con el bit de hipervisor de CPUID | No hay dato público verificado |
| Licencia | Código abierto, GPLv3 | Propietario |
| Distribución | Paquetes de Arch con DKMS | Kernels firmados por cada distribución; CachyOS arma uno dedicado |

### Decisiones que Epic validó de forma independiente

1. **BPF-LSM como mecanismo central (validación fuerte):** Quark lo eligió como dirección en mayo de 2026 y lo implementó el 5 de octubre. Epic lo anunció el 14 de octubre. Las dos fechas de Quark son anteriores a cualquier dato público sobre la arquitectura de EAC v2; la búsqueda laboral de junio no decía nada técnico.
2. **Servicio que corre solo mientras dura el juego (validación parcial):** Quark activa su daemon a demanda por socket desde el 27 de agosto, y la encuesta del 5 de octubre ya preguntaba si importa que la protección se cargue solo durante el juego. EAC v2 hace lo mismo con su servicio. Es parcial porque el módulo de kernel de Quark sí queda cargado.
3. **El ancla de confianza como problema central (validación del diagnóstico, no de la solución):** en agosto se exploró TPM y arranque medido como respuesta, y el análisis de vectores de octubre dijo que el usuario puede compilar su propio kernel. EAC v2 responde exactamente a eso con Secure Boot, TPM y arranque medido. Quark nombró el problema; Epic lo resolvió.
4. **Verificar el estado de la protección (validación parcial):** Quark firma la confirmación al juego e incluye la bandera bpf\_lsm\_active desde el 5 de octubre. EAC v2 comprueba ocho condiciones al iniciar. La idea es la misma, pero Quark lo verifica en local y sin hardware de confianza.

### Lo que no se puede afirmar

- Que Epic conociera Quark o se inspirara en él. No hay ninguna evidencia de eso. Lo que se puede decir es que dos equipos llegaron a la misma respuesta por separado.
- Que Quark previera los ocho requisitos. Solo BPF LSM coincide de lleno; IOMMU aparece como idea explorada en el chat de agosto, y lockdown y firma de módulos como mitigaciones conocidas, no como requisitos de Quark.
- Que EAC v2 opere solo en espacio de usuario. Su lógica eBPF corre en el kernel.

### El kernel recompilado

Gabriel cuenta que al principio del proyecto se exploró pedir un kernel compilado con opciones específicas para Quark, y que se descartó por poco realista. CachyOS hizo algo muy parecido con linux-cachyos-eac en noviembre, aunque con una diferencia: no es un kernel para un antitrampas en particular, sino uno firmado y configurado para cumplir los requisitos de EAC v2. La fecha y las fuentes de esa idea las documenta otro trabajo; no se verificaron acá.

## Dónde va en el informe

Propongo repartirlo en tres capítulos, porque cada parte responde a una pregunta distinta.

- **Capítulo II, mercado (§2.4.6):** actualizar la entrada de EAC v2. Hoy cita "(Phoronix, s. f.; It's FOSS, 2026)" y dice que no se informó fecha de lanzamiento. Las dos cosas quedaron viejas: el artículo de Phoronix es del 14 de octubre de 2026 y la beta salió el 2 de diciembre. Acá va la descripción técnica de EAC v2 y la fila actualizada de la tabla de competencia.
- **Capítulo IX, diseño:** un recuadro de justificación con la línea de tiempo, que muestre que la elección de BPF-LSM es de mayo y su implementación del 5 de octubre, antes del anuncio. Es el lugar más fuerte para el argumento, porque justifica una decisión propia con evidencia externa.
- **Capítulo XI, oportunidades:** TPM 2.0, arranque medido y Secure Boot como la próxima etapa, presentados como el camino que EAC v2 ya probó en producción. Encaja con la oportunidad ya escrita de "atestación verificada por servidor".

Una frase posible para el Capítulo IX: "En mayo de 2026 el equipo eligió LSM y eBPF como interfaces del kernel, y el 5 de octubre de 2026 integró BPF-LSM. Nueve días después, Epic Games anunció EAC Linux v2 sobre el mismo mecanismo y sin módulo de kernel (Larabel, 2026), lo que valida de forma independiente esa elección."

### Referencias en formato APA

Epic Games. (2026a, 14 de octubre). *Introducing Easy Anti-Cheat Linux v2*. https://onlineservices.epicgames.com/news/introducing-easy-anti-cheat-linux-v2

Epic Games. (2026b, 2 de diciembre). *EAC Linux v2 brings Fortnite to Linux in beta*. https://onlineservices.epicgames.com/news/eac-linux-v2-brings-fortnite-to-linux-in-beta

Larabel, M. (2026a, 14 de octubre). Epic Games to improve Easy Anti-Cheat on Linux with anti-cheat systemd service & eBPF. *Phoronix*. https://phoronix.com/news/Easy-Anti-Cheat-Better-Linux

Larabel, M. (2026b, 22 de noviembre). CachyOS November 2026 released with EAC Linux v2 support, new recovery tool. *Phoronix*. https://phoronix.com/news/CachyOS-November-2026

GamingOnLinux. (2026a, 29 de octubre). CachyOS Linux working on a dedicated kernel for supporting Easy Anti-Cheat v2. https://www.gamingonlinux.com/2026/10/cachyos-linux-working-on-a-dedicated-kernel-for-supporting-easy-anti-cheat-v2/

GamingOnLinux. (2026b, 22 de noviembre). CachyOS November 2026 release brings support for Easy Anti-Cheat Linux v2. https://www.gamingonlinux.com/2026/11/cachyos-november-2026-release-brings-support-for-easy-anti-cheat-linux-v2/

CachyOS. (s. f.). *Easy Anti-Cheat*. Wiki de CachyOS. Recuperado el 14 de diciembre de 2026.

braindetox. (2026, 16 de octubre). *EAC Linux v2 requirements: 8 checks, eBPF, no kernel module*. https://braindetox.kr/en/posts/epic\_eac\_linux\_v2\_ebpf\_anticheat\_2026.html

Antes de pasarlas al informe conviene confirmar el autor de los artículos de GamingOnLinux (en APA va la persona si está firmada) y la dirección exacta de la página de la wiki de CachyOS. La entrada Epic Games (2026a) no se pudo leer directamente; su contenido se toma de Phoronix y GamingOnLinux, así que en el texto conviene citar a Larabel (2026a) para los detalles técnicos.

## Lo que no se pudo verificar

- **El anuncio de Epic del 14 de octubre:** la página no se pudo abrir desde acá. Lo que se dice de ella viene de Phoronix y GamingOnLinux, que la citan ese mismo día. La página de la beta del 2 de diciembre sí se leyó completa.
- **La lista de ocho requisitos:** viene de un resumen de terceros y coincide con la wiki de CachyOS, pero no se leyó en un documento de Epic.
- **La fecha de inicio del chat de investigación:** solo se conoce su última actualización, el 31 de agosto de 2026. La sugerencia de BPF LSM y TPM está en su primera respuesta, que puede ser bastante anterior.
- **Cuándo empezó Epic a diseñar EAC v2:** no hay dato público. Lo único anterior al anuncio es la búsqueda laboral de junio, que no describe la arquitectura. Por eso el texto dice "antes de que Epic lo anunciara", no "antes de que Epic empezara".
- **La idea del kernel recompilado:** su fecha y sus fuentes quedan para el trabajo que la documenta.
- **Distribución de referencia:** el informe dice Nobara 43 y el README de la máquina virtual del 10 de diciembre dice CachyOS. Si el informe va a mencionar la instalación de EAC v2 en CachyOS, conviene alinear eso.
- **Afirmaciones del paper del parcial:** menciona un "gancho LSM ptrace\_access\_check" que el código de ese momento no tenía (usaba kretprobe). Sirve para fechar la intención, no la implementación.
