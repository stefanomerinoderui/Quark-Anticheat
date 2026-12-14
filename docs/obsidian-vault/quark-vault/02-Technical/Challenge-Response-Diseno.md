---
title: Diseño de challenge-response servidor-cliente
tags: [diseno, seguridad, atestacion, challenge-response, tpm]
status: canonical
created: 2026-12-14
source: Claude Doc (https://claude.ai/artifact/R6iSSKNDRx5J1buqZoBRK8)
---

# Diseño de challenge-response servidor-cliente

**Origen.** Documento redactado el 2026-12-14 con Claude (Anthropic) a través de Claude Duet, a pedido de Gabriel, y pasado al repo el mismo día por `agent:claude` sin cambios de contenido, salvo este encabezado. Desde ahora la versión vigente es esta nota; el Claude Doc queda como copia de trabajo.

Relacionadas: [[EACv2-vs-Quark]] · [[Architecture-Overview]] · [[Registro-Decisiones-2026-12-14]].

**Estado al 2026-12-14.** Esta nota es el diseño tal como se propuso. Ese mismo día Gabriel decidió implementar primero la variante sin TPM, antes de la revisión de Stefano, y dejar el TPM como investigación posterior (ver [[Registro-Decisiones-2026-12-14]]). La implementación está en la rama `feature/attest-challenge` (dos commits sobre `main`, todavía sin subir al día de hoy) y cambia un punto del diseño: el kernel responde si el juego está protegido y quien firma la respuesta con el nonce es `quark_cli`, no el módulo de kernel. El protocolo implementado se documenta en la nota `02-Technical/Attestation-Challenge.md` de esa rama; donde difiera de este diseño, vale esa nota.

## Resumen

Hoy el servidor de una partida protegida de RecoilEngine acepta a un jugador si el cliente manda un byte `quarkActive` en 1; nada lo firma ni lo liga a la conexión. Este documento propone reemplazar ese byte por un *challenge-response*: el servidor manda un nonce, la instalación de Quark devuelve un informe firmado que incluye ese nonce, y el servidor verifica la firma con una clave pública que ya conoce.

- **Verificado en el código** (Quark `main@804ac70`, RecoilEngine `2cc326668` a `e5017dbf0`): todo lo de la sección «Cómo funciona hoy». Cada afirmación lleva archivo y función.
- **Verificado en Trello** (tablero Quark-anticheat, lista Backlog): la tarjeta #43 «Challenge con servidores mediante alguna variable/hash» describe este mismo problema y pide que firme el demonio; la #59 «Documentar cómo funciona el challenge servidor (RequireQuarkAnticheat)» pide documentar el flujo actual y cómo se probaría. Ambas están abiertas.
- **Propuesta**: todo lo de «Diseño propuesto», «Qué cubre y qué no» y «Pruebas en la VM». No hay mediciones: ninguna parte está implementada.

La conclusión principal es que la firma resuelve el booleano falsificable y el *replay*, pero no la raíz de confianza: con la clave por máquina que existe hoy, el dueño de la máquina (root) puede firmar lo que quiera. El documento lo separa en dos fases.

## Cómo funciona hoy

La cadena de confianza actual tiene un solo eslabón autenticado (de `quark_cli` hacia el kernel); el resto, hasta el servidor del juego, viaja sin firma.

1. **Motor → SDK.** RecoilEngine llama a `quark_sdk_init()` al arrancar y, desde `e5017dbf0`, se cierra si falla o si `quark_sdk_is_bpf_lsm_active()` da 0 (`rts/System/Main.cpp`).
2. **SDK → demonio.** `quark_sdk_init()` se conecta a `/run/quark/quark.sock`, manda `CMD_REGISTER_GAME` y espera un ack de 19 bytes `[ok][is_testing_build][version:16][bpf_lsm_active]` (`sdk/quark_sdk.c`, `quark_sdk_init`). No comprueba quién está del otro lado del socket.
3. **Demonio → kernel.** El demonio toma el pid real del cliente con `SO_PEERCRED` (`quark_daemon/src/main.rs`, `get_peer_pid`, `handle_client`) y ejecuta `quark_cli 1 <pid>` (`quark_cli_command`). Lee el resultado de la salida estándar de `quark_cli` (líneas `QUARK_OK:`, `QUARK_VERSION:`, `QUARK_TESTING_BUILD:`).
4. **`quark_cli` → kernel.** Manda por Netlink 31 `{pid, nonce, firma}`. El nonce es la hora en nanosegundos y la firma es ECDSA P-256 sobre SHA-256 de `{comando, pid, nonce}` con la clave privada de la máquina (`quark_daemon/quark_cli.c`, `quark_sign_request`, `main`).
5. **Kernel.** `quark_nl_recv_msg` exige uid root y que `/proc/<pid>/exe` del emisor sea `quark_cli` por SHA-256 (`quark_check_sender`), un nonce mayor al último aceptado (`quark_nonce_is_fresh`) y una firma válida contra `quark_pubkey` (`quark_verify_signature`). Responde con `quark_protect_response {ok, is_testing_build, version}` sin firmar (`quark_send_protect_response`).
6. **Cliente → servidor.** `CNetProtocol::InitClient` y `AttemptReconnect` calculan `quarkActive = quark_sdk_is_active()` y lo agregan como `uint8_t` a `NETMSG_ATTEMPTCONNECT` (`rts/Net/Protocol/NetProtocol.cpp`, `BaseNetProtocol.cpp`, `SendAttemptConnect`).
7. **Servidor.** `CGameServer::HandleConnectionAttempts` lee el byte y `BindConnection` rechaza con «Quark Anticheat required for this match but not active on client» solo si la partida tiene `GAME\ModOptions\RequireQuarkAnticheat`, no es `onlyLocal` y el byte es 0 (`rts/Net/GameServer.cpp`).

`quark_sdk_is_active()` solo devuelve si el descriptor del socket sigue abierto (`sdk/quark_sdk.c`). El servidor no recibe `is_testing_build` ni `bpf_lsm_active`, y el informe ya lo registra como brecha: Features §5 («Server-side SDK», «Server-visible `bpf_lsm_active`») e Informe, Cap. XI, oportunidad 1 («Atestación verificada por servidor», falsificable con `LD_PRELOAD`).

| Hecho que condiciona el diseño | Dónde |
| --- | --- |
| La firma ECDSA existente va del demonio al kernel (autoriza órdenes); no es una atestación hacia afuera | `quark_kernel.c`, `quark_verify_signature` |
| La clave privada es por máquina, la genera DKMS en `/etc/quark-anticheat/quark_signing_key.pem` y la lee root | `packaging/dkms/quark-dkms-prebuild.sh`; `packaging/arch/PKGBUILD` |
| El kernel solo usa `crypto_sig_verify`; no hay firma dentro del kernel | `quark_kernel.c` |
| `last_nonce` y los pid protegidos se pierden al recargar el módulo | `quark_kernel.c`, `quark_nonce_is_fresh`; Informe, Anexo III |
| El hash de ejecutables tiene un tope de 1 MB (`QUARK_MAX_EXE_SIZE`) | `quark_kernel.c`, `quark_hash_file` |
| El socket del demonio es 0666 | `quark_daemon/systemd/quark.socket`; `main.rs`, `bind_socket_directly` |
| En una partida que hospeda un jugador, el servidor corre dentro de su propio motor (`AddLocalClient`) | `rts/Game/PreGame.cpp`, `StartServer` |
| `main@804ac70` fija el submódulo RecoilEngine en `29e5b0b`; el cierre ante BPF-LSM inactivo está en `e5017dbf0` de la rama `quark-anticheat-integration` | `git ls-tree HEAD RecoilEngine`; Features §5 |

## Diseño propuesto

Todo este apartado es propuesta. El protocolo es el mismo sea quien sea el que firme; lo que cambia entre variantes es dónde vive la clave privada y, por lo tanto, cuánto vale la firma.

### Flujo

1. El cliente abre la conexión como hoy, pero con un campo de versión de atestación en lugar del byte `quarkActive`.
2. Si la partida exige Quark, el servidor deja la conexión pendiente y manda un challenge (mensaje nuevo, por ejemplo `NETMSG_QUARK_CHALLENGE`).
3. El motor pasa el challenge sin interpretarlo a una función nueva del SDK, `quark_sdk_attest(challenge, len, out, &out_len)`.
4. El SDK lo manda al demonio con un comando nuevo (`CMD_ATTEST`). El demonio agrega el pid real del cliente, tomado de `SO_PEERCRED`, nunca el que diga el juego.
5. El firmante (kernel o demonio, ver variantes) arma el informe, lo firma y lo devuelve por el mismo camino.
6. El motor lo reenvía al servidor (`NETMSG_QUARK_RESPONSE`).
7. El servidor verifica y recién entonces completa `BindConnection` o rechaza con un motivo concreto.
8. Durante la partida, el servidor repite el challenge cada cierto tiempo y expulsa si la respuesta falla o no llega.

El punto exacto de Recoil donde se retiene la conexión está por verificar: hoy `BindConnection` decide en la misma llamada en que llega `NETMSG_ATTEMPTCONNECT`, así que hace falta una ronda extra antes de mandar `GameData`.

### Formato del challenge

| Campo | Tamaño | Contenido |
| --- | --- | --- |
| `version` | 1 B | 1 |
| `server_id` | 32 B | SHA-256 de un identificador estable del servidor (nombre de host del autohost o su clave pública) |
| `session_id` | 8 B | Identificador de la conexión pendiente, elegido por el servidor |
| `nonce` | 32 B | Aleatorio de un generador criptográfico (`getrandom`), uno por challenge |
| `policy` | 1 B | Bits que exige el servidor: release, BPF-LSM activo |

El servidor guarda `{nonce, session_id, hora de emisión}` en memoria y no le pide al cliente ninguna hora: la caducidad se mide solo con el reloj del servidor.

### Qué se firma

El informe empieza con una cadena de separación de dominio para que una firma de atestación nunca sirva como orden Netlink ni al revés.

| Campo | Tamaño | Origen |
| --- | --- | --- |
| `"QUARK-ATTEST-v1"` | 15 B | Constante |
| `server_id`, `session_id`, `nonce` | 72 B | Copiados del challenge |
| `key_id` | 32 B | SHA-256 de la clave pública que firma |
| `game_pid` | 4 B | `SO_PEERCRED` en el demonio |
| `pid_protected` | 1 B | `is_pid_protected(game_pid)` en el kernel en el momento de firmar |
| `is_testing_build` | 1 B | Constante de compilación del módulo |
| `bpf_lsm_active` | 1 B | Estado que hoy calcula el demonio (ver pregunta abierta 5) |
| `module_version` | 16 B | `QUARK_KERNEL_VERSION` |
| `boot_id` | 16 B | `/proc/sys/kernel/random/boot_id`, para ver reinicios |
| `counter` | 8 B | Contador monótono por clave, en el firmante |
| `exe_sha256` | 32 B | Hash del ejecutable del juego (opcional; el tope actual de 1 MB de `quark_hash_file` no se pensó para el motor) |

La respuesta es `{informe, longitud de firma, firma DER}`. ECDSA P-256 con SHA-256, igual que hoy, para reutilizar `quark_sign_request` y la verificación con OpenSSL del lado servidor.

### De dónde sale la clave

- **Variante A, firma el demonio** (lo que pide la tarjeta #43). Reutiliza la clave de máquina de `/etc/quark-anticheat/`. Es la más rápida de implementar, pero root la lee con `cat`; solo frena trampas que corren sin privilegios, como un `LD_PRELOAD` en el juego.
- **Variante B, firma el kernel (recomendada).** El módulo genera su par de claves al cargarse, la privada no sale nunca de la memoria del kernel y la pública se exporta por Netlink. La ventaja central es que firma `pid_protected` en el momento: si alguien desprotege el pid con la orden 2, el siguiente challenge lo muestra. Está por verificar si la API criptográfica del kernel 7.0.9 ofrece firma ECDSA; el código actual solo usa verificación. Si no la ofrece, hay que traer una implementación chica o usar HMAC-SHA256 con un secreto por servidor.

La clave no puede ser una sola del proveedor embebida en el módulo, porque el `.ko` se compila en la máquina del usuario y cualquiera la extraería.

### Cómo conoce el servidor la clave

- **Fase 1 (alcance del PFG): confianza en el primer uso.** La primera conexión protegida de una cuenta registra `{cuenta, key_id, clave pública, fecha}`. Las siguientes deben firmar con esa clave. Un cambio de clave (reinstalación, regeneración por DKMS) pasa por un registro nuevo con fricción, por ejemplo un período de espera o la aprobación del operador. Esto prueba continuidad, no que la instalación sea auténtica.
- **Fase 2 (trabajo futuro): TPM 2.0.** Una clave de atestación del TPM certificada por la clave de respaldo del fabricante, y una *quote* sobre los PCR del arranque medido con el nonce del servidor como dato calificador. Es la respuesta al problema de raíz de confianza que el Informe deja abierto (Cap. XI, oportunidad 1) y se alinea con los requisitos que se le atribuyen a EAC Linux v2 (Secure Boot, *lockdown*, TPM 2.0).

### Protección contra *replay*

- **Nonce de un solo uso.** El servidor borra el nonce al recibir la primera respuesta, válida o no.
- **Caducidad corta.** La respuesta debe llegar antes de un plazo medido con el reloj del servidor; el valor queda por fijar en las pruebas.
- **Atado a servidor y sesión.** Una respuesta para otro servidor u otra conexión no verifica.
- **Contador.** Si el servidor ve un `counter` menor o igual al último para esa clave sin cambio de `boot_id`, hay dos máquinas con la misma clave o un *replay*; se marca la cuenta.
- **Re-challenge en partida.** Limita la ventana en que una respuesta vieja sigue valiendo.

### Verificación en el servidor

Un SDK de servidor chico en C (`quark_server_verify`) haría, en orden: versión, `key_id` registrado para la cuenta, nonce pendiente y no vencido para esa sesión, `server_id`, firma, y política (`is_testing_build` = 0 en producción, `bpf_lsm_active` = 1 si la partida lo exige). Devuelve un código de motivo para que `BindConnection` lo muestre.

## Qué cubre y qué no

La firma cierra los ataques que hoy cuestan un byte, pero en la fase 1 no defiende contra el dueño de la máquina con root, que es justamente el perfil del tramposo en Linux. Todo es análisis propio, sin pruebas todavía.

| Ataque | Variante A (demonio) | Variante B (kernel) | Por qué |
| --- | --- | --- | --- |
| Motor parcheado o `LD_PRELOAD` que manda «protegido» sin Quark | Cubre | Cubre | Sin la clave no hay firma válida |
| Reenviar una respuesta capturada | Cubre | Cubre | Nonce de un solo uso y caducidad |
| Usar en el servidor X una respuesta pedida por Y | Cubre | Cubre | `server_id` y `session_id` firmados |
| Hacer pasar un build de *testing* por release | Cubre si no hay root | Cubre | El flag va dentro de la firma; en B lo fija la compilación |
| Desproteger el pid a mitad de partida (orden 2) | No | Cubre con re-challenge | Solo el kernel sabe si el pid sigue protegido |
| Root lee la clave y firma lo que quiera (demonio falso) | No | No si hay *lockdown*; sí sin él | En A la clave es un archivo; en B está en memoria del kernel, legible por root sin `lockdown=confidentiality` |
| Kernel o módulo modificado | No | No | El `.ko` se compila en la máquina del usuario y la firma de módulos no se fuerza (`vm/README.md`); hace falta arranque medido (fase 2) |
| Granja de atestación: el juego corre sin protección y reenvía los challenges a otra máquina limpia | No | Parcial | `game_pid` y el contador ayudan, pero nada ata la máquina que firma a la que juega |
| Hipervisor que oculta el bit CPUID | No | No | La detección de VM no cambia con la firma |
| Trampas que no tocan la memoria (DMA por PCIe, visión artificial, paquetes de red) | No | No | Fuera del alcance de Quark |
| Servidor hospedado por un jugador | No | No | El anfitrión controla el código que verifica; solo sirve con servidores dedicados o autohosts de un tercero |

Para la defensa conviene decirlo así: la fase 1 convierte una autoatestación de un byte en una atestación atada a la conexión y a una clave registrada, y la fase 2 es la que da garantías frente a root, con la misma dependencia de TPM y Secure Boot que se describe para EAC Linux v2.

## Pruebas en la VM

El plan usa la VM QEMU/KVM con Nobara 43 (kernel `7.0.9-200.nobara.fc43.x86_64`) que el Informe toma como entorno vigente (`03-Testing/VM-test-environment.md` §1). Ningún resultado existe todavía; las expectativas son las del diseño.

**Preparación**

- Dos invitados en la red por defecto de libvirt (192.168.122.0/24): **cliente** con Quark en build de *testing* (el de release se niega a proteger en una VM) y **servidor** con un verificador mínimo. Al principio el servidor puede ser un programa de prueba en C con `quark_server_verify`, antes de integrar Recoil.
- BPF-LSM activo en el cliente (`bpf` en `/sys/kernel/security/lsm`, como indica la guía de la VM).
- Política de laboratorio en el servidor que acepta `is_testing_build` = 1; la política de producción se prueba aparte para ver que lo rechaza.
- Instantánea de ambas VM antes de cada serie (`virsh snapshot-create-as`) y registro de commit, versión del módulo y kernel en cada corrida.

**Casos**

| # | Prueba | Cómo | Esperado |
| --- | --- | --- | --- |
| T1 | Camino feliz | Cliente con Quark activo pide unirse | Acepta; el servidor registra la clave en el primer uso |
| T2 | Booleano falso | Detener `quark.service` y mandar una respuesta inventada o la de un motor parcheado | Rechaza: firma inválida o ausente |
| T3 | *Replay* | Guardar una respuesta válida (`tcpdump` o volcado del verificador) y reenviarla en otra conexión | Rechaza: nonce desconocido |
| T4 | Otro servidor | Presentar en el servidor B una respuesta pedida por A | Rechaza: `server_id` |
| T5 | Caducidad | Demorar la respuesta más que el plazo | Rechaza: vencido |
| T6 | Alteración | Cambiar un bit de `is_testing_build` o `bpf_lsm_active` en la respuesta | Rechaza: firma |
| T7 | Política | Mismo cliente contra política de producción | Rechaza: build de *testing* |
| T8 | Desprotección en partida | Como root, `quark_cli 2 <pid>` y esperar el re-challenge | Variante B: expulsa. Variante A: acepta (documenta el límite) |
| T9 | Cambio de clave | Regenerar la clave de la máquina o recargar el módulo | Rechaza hasta un nuevo registro; `boot_id` y contador se reinician |
| T10 | Clave robada | Copiar la clave a otra VM y firmar a mano con `openssl` (A), o cargar un módulo modificado que firme cualquier cosa (B) | Acepta: demuestra el límite de la fase 1 |
| T11 | Granja de atestación | Juego sin protección en una VM que reenvía los challenges a la VM con Quark | Acepta o lo detecta solo el contador: documenta el límite |
| T12 | Latencia | Medir el tiempo de ida y vuelta del challenge en T1 | Dato para fijar el plazo de T5 |

T10 y T11 se planean para que acepten: sirven como evidencia honesta de lo que la fase 1 no cubre, en línea con el estilo de limitaciones del Informe.

## Preguntas abiertas para Stefano

1. **¿Firma el kernel o el demonio?** La tarjeta #43 dice demonio; este documento recomienda kernel porque es el único que sabe si el pid sigue protegido.
2. **¿El kernel 7.0.9 puede firmar?** Hay que confirmar si la API criptográfica ofrece firma ECDSA o si conviene HMAC-SHA256 o una implementación propia.
3. **¿Alcanza la confianza en el primer uso para febrero?** La propuesta deja TPM 2.0 como trabajo futuro explícito.
4. **¿Dónde se retiene la conexión en Recoil?** Hay que ver en `CGameServer` cómo agregar una ronda antes de mandar `GameData`, y qué pasa con las partidas hospedadas por un jugador.
5. **¿Quién firma `bpf_lsm_active`?** Hoy lo calcula el demonio (`bpf.protect`); en la variante B el kernel tendría que leerlo de la lista de LSM activos o dejarlo firmado por el demonio.
6. **¿Qué VM se usa?** El Informe y el handoff dicen Nobara 43, pero `vm/README.md` (actualizado el 2026-12-10, commit `1499c48`) describe una VM CachyOS con kernel `7.3.7-2-cachyos` y los paquetes DKMS.
7. **¿Este documento es la base de la tarjeta #59?** Cubre lo que pide (flujo actual, límites, validación en VM); falta el diagrama.
8. **¿Se actualiza el submódulo?** `main` fija RecoilEngine en `29e5b0b`, anterior a `e5017dbf0`, que es donde el motor se cierra sin BPF-LSM.
