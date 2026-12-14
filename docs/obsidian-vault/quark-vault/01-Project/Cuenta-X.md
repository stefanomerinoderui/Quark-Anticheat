---
title: Cuenta de X de Quark Anticheat
tags: [comunicacion, x, twitter, encuesta, comunidad]
status: canonical
created: 2026-12-14
source: Claude Doc (https://claude.ai/artifact/XdqP5eG1TkNPayRsqUYm5T)
---

# Cuenta de X de Quark Anticheat

**Origen.** Documento redactado el 2026-12-14 con Claude (Anthropic) a través de Claude Duet, a pedido de Gabriel, y pasado al repo el mismo día por `agent:claude` sin cambios de contenido, salvo este encabezado. Desde ahora la versión vigente es esta nota; el Claude Doc queda como copia de trabajo.

Relacionadas: [[Encuesta-Reddit]].

**Estado al 2026-12-14.** Recomendación de la cátedra del PFG, según Gabriel. Nada publicado ni creado: abrir la cuenta, aceptar los términos de X y publicar quedan para el equipo.

La cuenta propuesta es @quark\_anticheat, con el nombre visible Quark Anticheat; acá están el perfil, el hilo de presentación, el hilo de la encuesta y los pasos para abrirla. Nada está publicado: abrir la cuenta, aceptar los términos de X y publicar quedan para vos. Los textos entre corchetes son datos que faltan confirmar.

## Perfil de la cuenta

X no admite guiones en el nombre de usuario: solo letras, números y guion bajo, hasta 15 caracteres ([reglas de X](https://help.x.com/en/managing-your-account/x-username-rules)). Por eso quark-anticheat, como en Reddit, pasa a quark\_anticheat, que tiene 15 caracteres justos. Ninguna de las tres opciones aparece en búsquedas web públicas, pero X no deja ver perfiles sin iniciar sesión: la disponibilidad real la confirma X en el paso de elegir usuario.

| Orden | Usuario | Caracteres | Por qué |
| --- | --- | --- | --- |
| 1 | @quark\_anticheat | 15 | El más parecido a quark-anticheat de Reddit |
| 2 | @QuarkAnticheat | 14 | El mismo nombre sin guion bajo |
| 3 | @QuarkAC\_Linux | 13 | Por si los dos anteriores están ocupados |

**Nombre visible:** Quark Anticheat (X permite hasta 50 caracteres).

**Sitio web:** github.com/stefanomerinoderui/Quark-Anticheat

**Ubicación:** Argentina

### Bio

X permite 160 caracteres en la bio ([perfil en X](https://help.x.com/en/managing-your-account/how-to-customize-your-profile)). Hay una sola bio, así que conviene elegir una de estas tres. La bilingüe sirve si van a publicar en los dos idiomas.

| Versión | Texto | Caracteres |
| --- | --- | --- |
| Español | Anticheat de kernel para GNU/Linux, nativo y de código abierto (GPLv3). Proyecto final de Ingeniería en Sistemas, UCP (Argentina). Por Gabriel y Stefano. | 153 |
| Inglés | Native, open-source (GPLv3) kernel-level anticheat for GNU/Linux. Final-year Systems Engineering project, UCP (Argentina). By Gabriel & Stefano. | 144 |
| Bilingüe | Open-source kernel anticheat for GNU/Linux (GPLv3). Anticheat de kernel abierto para GNU/Linux. Final project · Proyecto final, UCP (Argentina). | 144 |

### Imagen de perfil y portada

No hay logo confirmado, así que son ideas para que las armen ustedes o un diseñador. X recomienda 400 × 400 px para el perfil y 1500 × 500 px para la portada, en JPG o PNG.

- **Perfil (400 × 400 px):** tres puntos, rojo, verde y azul, dentro de un círculo o un escudo sobre fondo oscuro. Los tres colores remiten a los tres quarks que forman un protón, que es el juego de palabras con Proton. Tiene que leerse bien en un círculo chico, sin texto.
- **Portada (1500 × 500 px):** fondo oscuro con "Quark Anticheat" y la línea "Anticheat nativo y de código abierto para GNU/Linux", más un esquema simple de las tres piezas: módulo de kernel (C), servicio (Rust) y SDK. Conviene dejar el texto en el centro y a la derecha, porque la foto de perfil tapa la esquina inferior izquierda.
- **Logos de terceros:** mejor no usar el logo de Steam ni el de Proton, que son de Valve; un diseño propio evita dudas.

## Hilo de presentación

El hilo tiene cinco posts y cada uno entra en los 280 caracteres de una cuenta gratuita. X cuenta cada enlace como 23 caracteres y cada emoji como 2 ([conteo de X](https://docs.x.com/resources/fundamentals/counting-characters)). La versión en inglés va como hilo aparte, no mezclada con la española, y conviene fijar en el perfil la del idioma que elijan para la bio.

El post 3 describe el prototipo según el README de main a hoy (validado solo en máquina virtual, con un build de pruebas). Confirmalo con Stefano antes de publicar, por si cambió algo.

### Español

| N.º | Texto | Caracteres |
| --- | --- | --- |
| 1 | Hola, somos Gabriel y Stefano, estudiantes de Ingeniería en Sistemas en la Universidad de la Cuenca del Plata (Argentina). Nuestro proyecto final es Quark Anticheat: un anticheat de kernel para GNU/Linux, nativo y de código abierto (GPLv3). 🧵 | 243 |
| 2 | ¿Por qué? Los dos usamos Linux y hay juegos competitivos que no podemos jugar por su anticheat. Queremos ver si un anticheat nativo y auditable es viable, y si la comunidad estaría dispuesta a instalarlo. | 204 |
| 3 | Hoy es un prototipo académico: un módulo de kernel en C, un servicio en Rust que usa BPF-LSM y una biblioteca para que el juego lo integre. Lo validamos en una máquina virtual, con un juego de prueba y con Beyond All Reason. https://github.com/stefanomerinoderui/Quark-Anticheat | 248 |
| 4 | ¿Y el nombre? Un protón está hecho de quarks, y Proton es lo que hoy deja jugar en Linux muchos títulos de Windows. Quark apunta a una de las piezas que le faltan: el anticheat. | 177 |
| 5 | Vamos a contar los avances por acá. Las preguntas y las críticas nos sirven tanto como el apoyo, así que si algo no te convence, contanos. | 138 |

### Inglés

| N.º | Text | Caracteres |
| --- | --- | --- |
| 1 | Hi! We're Gabriel and Stefano, Systems Engineering students at Universidad de la Cuenca del Plata (Argentina). Our final-year project is Quark Anticheat: a native, open-source (GPLv3) kernel-level anticheat for GNU/Linux. 🧵 | 224 |
| 2 | Why? We both run Linux, and some competitive games won't let us play because of their anticheat. We want to find out whether a native, auditable anticheat is viable, and whether the community would install one. | 210 |
| 3 | Today it's an academic prototype: a kernel module in C, a Rust service that uses BPF-LSM, and a library games link to integrate it. We've validated it in a virtual machine, with a test game and with Beyond All Reason. https://github.com/stefanomerinoderui/Quark-Anticheat | 241 |
| 4 | Why "Quark"? A proton is made of quarks, and Proton is what lets many Windows games run on Linux today. Quark aims at one of the pieces still missing: anticheat. | 161 |
| 5 | We'll share progress here. Questions and criticism are as useful to us as support, so if something doesn't convince you, tell us. | 129 |

## Hilo de la encuesta

La encuesta de 25 ítems no entra en X: una encuesta nativa de X tiene una sola pregunta, de 2 a 4 opciones de hasta 25 caracteres, dura entre 5 minutos y 7 días y no admite imágenes ([encuestas de X](https://help.x.com/en/using-x/x-polls)). Por eso el hilo lleva al formulario completo, y la encuesta nativa queda como gancho opcional.

El texto parte del post de Reddit del doc [Quark Anticheat: encuesta de Reddit lista para publicar](https://claude.ai/artifact/J1kA6hPteBJRgUWGjqxFF2). Conviene usar un enlace precompletado con el origen "X", como los de cada subreddit, para poder separar estas respuestas en el análisis.

### Hilo con el enlace (fijarlo mientras la encuesta esté abierta)

| N.º | Español | Inglés |
| --- | --- | --- |
| 1 | Encuesta académica, anónima, de unos \[7\] minutos: ¿instalarías un anticheat de kernel para Linux si fuera de código abierto? Las críticas nos sirven tanto como el apoyo. No pedimos datos personales ni vendemos nada. \[enlace\] #Linux #LinuxGaming (259 caracteres) | Academic survey, anonymous, about \[7\] minutes: would you install a kernel-level anticheat on Linux if it were open source? Criticism helps us as much as support. No personal data, nothing for sale. \[link\] #Linux #LinuxGaming (241 caracteres) |
| 2 | ¿Desarrollás videojuegos? Tenemos una encuesta de 8 preguntas, unos \[2\] minutos, sobre anticheat en Linux y un SDK de código abierto. \[enlace\] (157 caracteres) | Do you make games? We have an 8-question survey, about \[2\] minutes, on anticheat for Linux and an open-source SDK. \[link\] (138 caracteres) |
| 3 | Cuando cierre, publicamos acá los resultados agregados. Gracias a quienes respondan y compartan. (96 caracteres) | When it closes, we'll post the aggregated results here. Thanks to everyone who answers and shares. (98 caracteres) |

### Encuesta nativa de X (opcional)

Va en un post aparte, un día después del hilo, con la respuesta "en el hilo fijado está la encuesta completa". Duración sugerida: 7 días.

|  | Español | Inglés |
| --- | --- | --- |
| Pregunta | Antes de la encuesta, una pregunta rápida: ¿instalarías un anticheat de kernel en Linux si fuera de código abierto? | Quick question before the survey: would you install a kernel-level anticheat on Linux if it were open source? |
| Opción 1 | Sí | Yes |
| Opción 2 | Depende de cómo funcione | Depends on how it works |
| Opción 3 | No, nunca | No, never |
| Opción 4 | No juego en línea | I don't play online |

Los votos de la encuesta nativa no sirven como datos del PIF: no pasan por la pantalla de consentimiento, no hay perfil para cruzar y responde quien ya sigue la cuenta. Si se mencionan en el Cap. II, conviene presentarlos aparte, como dato de difusión y no como resultado.

### Antes de publicar el hilo

- El formulario tiene que estar abierto y probado con el piloto; el tiempo entre corchetes se reemplaza por el que se mida.
- El enlace al código del post de Reddit dice github.com/billones142/quark-anticheat; acá se usa github.com/stefanomerinoderui/Quark-Anticheat, que es a donde hoy lleva el repositorio. Conviene usar el mismo en los dos lugares.
- Los pasos previos del doc de Reddit (aval del profesor Lapertosa, revisión con Stefano) también valen para X.

## Pasos para abrir la cuenta y publicar

Todos estos pasos son tuyos o de Stefano: abrir la cuenta implica aceptar los términos de X. Siguen la [guía de registro de X](https://help.x.com/en/using-x/create-x-account).

1. Decidan con Stefano quién administra la cuenta y con qué correo. Un correo del proyecto, en lugar de uno personal, deja que los dos puedan recuperarla.
2. Confirmen con los líderes de cátedra si pueden nombrar a la Universidad de la Cuenca del Plata en la bio y en los posts.
3. En x.com, registrense con ese correo y verifiquen el código que llega por mail.
4. Elijan el usuario: @quark\_anticheat; si X lo marca ocupado, @QuarkAnticheat y después @QuarkAC\_Linux.
5. Carguen el nombre visible, la bio, el sitio web, la imagen de perfil y la portada.
6. Activen la verificación en dos pasos con una app de autenticación, desde la configuración de seguridad de la cuenta.
7. Publiquen el hilo de presentación y fíjenlo en el perfil.
8. Cuando el formulario esté listo y probado, publiquen el hilo de la encuesta y fíjenlo en lugar del de presentación. Al día siguiente, si quieren, la encuesta nativa.
9. Respondan los comentarios durante la semana; al cerrar la encuesta, publiquen los resultados agregados como respuesta al hilo.
10. Anoten la cuenta como canal de difusión en el Cap. VII (7.4) del informe, junto a Reddit.

### Uso de IA

X no pide etiquetar textos escritos con ayuda de una IA. Su política de medios sintéticos alcanza a los contenidos engañosos que pueden causar daño, y a fotos de perfil generadas por IA usadas para engañar ([política de X](https://help.x.com/en/rules-and-policies/manipulated-media)). Unas imágenes de logo hechas con IA no entran en eso.

Donde sí corresponde decirlo es en el PIF. La declaración de uso de IA del informe y el AI-Prompt-Log pueden sumar una entrada así: "Claude (Anthropic), a través de Claude Duet: borrador de la bio, los hilos de presentación y de la encuesta para X, y la adaptación de la encuesta; los autores revisaron y editaron los textos antes de publicarlos." Si alguien pregunta en X, alcanza con responder lo mismo en una línea.

## Datos para completar

- [ ] Enlace de la encuesta principal y de la de desarrolladores, con el origen "X" precompletado
- [ ] Tiempo real de respuesta medido en el piloto (hoy figura \[7\] y \[2\] minutos)
- [ ] Estado del prototipo del post 3 de presentación, confirmado con Stefano
- [ ] Correo de la cuenta y quién la administra
- [ ] Permiso de la cátedra para nombrar a la UCP
- [ ] Imagen de perfil y portada
- [ ] Enlace del repositorio unificado entre Reddit y X

## Fuentes

- [Reglas de nombre de usuario de X](https://help.x.com/en/managing-your-account/x-username-rules)
- [Cómo personalizar el perfil en X](https://help.x.com/en/managing-your-account/how-to-customize-your-profile)
- [Conteo de caracteres de X](https://docs.x.com/resources/fundamentals/counting-characters)
- [Encuestas de X](https://help.x.com/en/using-x/x-polls)
- [Registro en X](https://help.x.com/en/using-x/create-x-account)
- [Política de medios sintéticos y manipulados de X](https://help.x.com/en/rules-and-policies/manipulated-media)
- README de Quark Anticheat, rama main, leído el 14 de diciembre de 2026
- [Quark Anticheat: encuesta de Reddit lista para publicar](https://claude.ai/artifact/J1kA6hPteBJRgUWGjqxFF2)
