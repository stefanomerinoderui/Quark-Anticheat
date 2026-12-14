---
title: Challenge de atestación servidor-cliente (paso 1, sin TPM)
tags: [tecnico, seguridad, servidor, atestacion]
status: draft
updated: 2026-12-14
---

# Challenge de atestación servidor-cliente (paso 1, sin TPM)

Rama `feature/attest-challenge`. Implementa la variante A del diseño (Claude Doc "Quark: diseño de challenge-response servidor-cliente", 2026-12-14): el servidor del juego manda un nonce, la máquina del cliente firma un reporte con su clave y el servidor lo verifica. Reemplaza, cuando se integre en el motor, la confianza en el byte `quarkActive` de `NETMSG_ATTEMPTCONNECT`, que el cliente puede poner en 1 sin tener Quark.

Estado: código y pruebas unitarias en la rama. Integrado en RecoilEngine en la rama `quark-attest-challenge` del fork (ver "Integración en RecoilEngine"). El módulo de kernel no se compiló ni se probó con este cambio, y el motor no se compiló completo (ver "Qué falta").

## Cadena

```
servidor del juego          juego (SDK)        quark_daemon         quark_cli (root)          kernel
quark_server_new_challenge ─► quark_sdk_attest ─► CMD_ATTEST (4) ───► quark_cli 4 <pid> ... ──► netlink cmd 4
                                                                     (firma con la clave        "¿pid protegido?"
                                                                      de la máquina)       ◄── ok/testing/version
quark_server_verify ◄──────── respuesta 307 B ◄── [status][len][307] ◄ QUARK_ATTEST:<hex>
```

- **Kernel** (`kernel/quark_kernel.c`): comando netlink 4, consulta de solo lectura `is_pid_protected(pid)`. Pasa por la misma puerta que 1/2/3 (uid root, hash de `quark_cli`, nonce fresco, firma ECDSA), así solo el `quark_cli` real obtiene la respuesta y un "sí" viejo no se puede reenviar.
- **quark_cli** (`quark_daemon/quark_cli.c`): `quark_cli 4 <pid> <bpf_lsm 0|1> <challenge hex>`. Consulta al kernel, arma el reporte y lo firma con `sdk/quark_attest_sign.c`. Firma también un "no protegido": el servidor decide, el cliente no puede esconder la respuesta.
- **Daemon** (`quark_daemon/src/main.rs`, `src/attest.rs`): `CMD_ATTEST`. Solo para una conexión registrada y solo para su propio pid (el de `peer_cred` en `REGISTER_GAME`, nunca el del payload). No tiene la clave ni firma.
- **SDK del juego** (`sdk/quark_sdk.h`): `quark_sdk_attest()`. El juego reenvía la respuesta sin tocarla.
- **SDK del servidor** (`sdk/quark_server.h`): `quark_server_new_challenge()` y `quark_server_verify()`.

## Formato (`sdk/quark_attest.h`)

Challenge, 73 bytes: `version=1 | server_id (32, SHA-256 del nombre del servidor) | session_id (8, LE) | nonce (32, aleatorio)`.

Reporte firmado, 168 bytes:

| Offset | Campo | Para qué |
|---|---|---|
| 0 | `"QUARK-ATTEST-v1\0"` | separación de dominio: una firma de reporte no sirve como firma de comando netlink ni al revés |
| 16 | server_id | una respuesta pedida por otro servidor no sirve acá (relay) |
| 48 | session_id | ata la respuesta a esta conexión |
| 56 | nonce | ata la respuesta a este challenge (anti-replay) |
| 88 | key_id | SHA-256 de la clave pública |
| 120 | game_pid | pid del juego atestado |
| 124 | flags | `0x01` pid protegido (lo dijo el kernel), `0x02` build de testing, `0x04` BPF-LSM activo (lo dice el daemon) |
| 128 | module_version | versión del módulo según el kernel |
| 144 | boot_id | `/proc/sys/kernel/random/boot_id` |
| 160 | counter | `CLOCK_BOOTTIME` en ns: crece dentro de un mismo arranque |

Respuesta, 307 bytes: `reporte | clave pública (65, SEC1 sin comprimir) | largo de firma (2, LE) | firma DER ECDSA P-256 sobre SHA-256(reporte), rellenada a 72`.

## Qué verifica el servidor, en orden

1. Largo y formato (dominio, bytes reservados, largo de firma).
2. Que server_id, session_id y nonce sean los del challenge que mandó.
3. Que key_id sea el SHA-256 de la clave pública que vino.
4. Que la clave sea la enrolada para esa cuenta (si ya hay una; si no, TOFU: la guarda al aceptar).
5. La firma. Nada del reporte se usa antes de este paso.
6. Contador: con el mismo boot_id tiene que crecer.
7. Política: pid protegido; build de testing solo con `QUARK_POLICY_ALLOW_TESTING_BUILD`; BPF-LSM si se pide `QUARK_POLICY_REQUIRE_BPF_LSM`.

Lo que queda del lado del que integra: usar cada nonce una sola vez, vencerlo con el reloj del servidor (no el del cliente) y guardar clave, boot_id y contador por cuenta.

## Qué cubre y qué no

Cubre: editar el byte o la memoria del juego para decir "activo", reenviar una respuesta vieja, pasar la respuesta de otra sesión u otro servidor, firmar con otra clave para una cuenta ya enrolada, alterar el reporte después de firmado, y una VM con build de testing frente a un servidor en política `prod`.

No cubre, y hay que decirlo así en la defensa:
- **Root en la máquina del cliente tiene la clave** (`/etc/quark-anticheat/quark_signing_key.pem` o la de `/opt`). Con ella firma cualquier reporte; el modo `--offline-key` del cliente de demo hace exactamente eso. Esto sube el costo frente al byte sin firmar, pero no es una raíz de confianza. La salida es el paso 2: la clave dentro del TPM y una cita (quote) de PCRs, o firmar dentro del kernel (variante B, que necesita implementar la firma porque el kernel solo trae verificación ECDSA).
- **Primer uso (TOFU)**: la primera clave que ve el servidor para una cuenta queda enrolada, sea legítima o no. Con TPM el servidor puede validar la EK contra el fabricante.
- El flag BPF-LSM lo afirma el daemon, no el kernel.
- Un módulo de kernel modificado por root puede mentir en la consulta. Lo mismo vale para cualquier anticheat sin arranque medido.

## Pruebas

En cualquier Linux con `libssl-dev`, sin kernel ni root:

```
make test-attest
```

28 verificaciones: respuesta válida, enrolada y de primer uso; replay contra un nonce nuevo; respuesta para otro servidor y otra sesión; flags y pid alterados después de firmar; firma de otra clave; clave pública cambiada con y sin key_id; firma corrupta; largo y formato malos; contador que no crece, que crece y reinicio; política (no protegido, testing en prod y lab, BPF-LSM). Corrida el 2026-12-14 en el contenedor del agente: 28/28.

Lógica del daemon: `rustc --edition 2024 --test quark_daemon/src/attest.rs -o /tmp/attest_tests && /tmp/attest_tests` (5 pruebas). El demonio completo compiló con `cargo test` en el contenedor reemplazando `bpf.rs` por un stub, porque ahí no había `libelf`: 8/8 pruebas.

Demo de red (`make attest-demo`): `tooling/attest-demo/quark_attest_server` y `quark_attest_client`. Probado en el contenedor solo con `--offline-key` (sin daemon ni kernel): aceptó la respuesta honesta y la enroló, y rechazó replay, flag alterado, otra clave y respuesta pasada del TTL.

## Pasos en la VM

1. Rama `feature/attest-challenge`, `make` como siempre más `make attest-demo`.
2. **Reconstruir el módulo después de `quark_cli`**: el kernel guarda el hash del binario (`kernel/quark_cli_hash.h`), y `quark_cli` cambió. Con los paquetes de `packaging/` hay que reconstruir e instalar ambos.
3. Recargar el módulo y reiniciar el daemon como en `03-Testing/VM-test-environment.md`.
4. Servidor: `./tooling/attest-demo/quark_attest_server --policy lab` (en la VM el módulo es de testing; `--policy prod` debería rechazarlo con "testing build not allowed by policy").
5. Cliente: `./tooling/attest-demo/quark_attest_client --account vm --dump`. Esperado: tres rondas aceptadas con `flags` `0x01` más `0x02` y `0x04` según el build y BPF-LSM.
6. Ataques: `--replay`, `--flip-flag`, `--delay-ms 4000` y `--forge-key <otra clave>` deben ser rechazados.
7. Sin módulo cargado: el cliente no arranca (`quark_sdk_init` falla), como hoy.

## Integración en RecoilEngine

Fork `Billones142/RecoilEngine`, rama `quark-attest-challenge` desde `quark-anticheat-integration@e5017db`. Commits `469a9ee` (copia de la SDK) y `3f22ce0` (integración).

- **Mensajes:** `NETMSG_QUARK_CHALLENGE = 79` (73 bytes, servidor a cliente) y `NETMSG_QUARK_RESPONSE = 80` (307 bytes, cliente a servidor), de largo fijo.
- **Servidor (`CGameServer`):** si la partida exige Quark (`RequireQuarkAnticheat`) y no es local, cada conexión nueva recibe un challenge y queda en espera. Se acepta solo si la respuesta llega en 10 s, responde a ese challenge, la firma es válida, el pid está protegido, BPF-LSM está activo y no es build de pruebas. El byte `quarkActive` del cliente deja de contar. Las reconexiones no se pueden responder antes de aceptarlas, así que cuentan solo si ese nombre ya pasó un challenge en este servidor.
- **Estado por servidor (`rts/Net/QuarkAttestation.{h,cpp}`):** server id = SHA-256 de `RecoilEngine <ip>:<puerto>`, y para cada nombre la clave y el contador aceptados (TOFU dentro de la partida). Un nombre no puede responder después desde otra máquina ni repetir un reporte viejo.
- **Cliente (`CPreGame`):** responde con `quark_sdk_attest()`. Bloquea unos segundos mientras el kernel responde. Si no puede, el servidor lo rechaza por tiempo. El challenge no se graba en la demo del cliente.
- **Opción nueva:** `GAME\ModOptions\QuarkAllowTestingBuild` acepta builds de pruebas (laboratorio).
- **CMake:** opción `QUARK_ATTEST_SERVER` (por defecto ON). En Linux con OpenSSL 3 compila el verificador en `engine-legacy`, `headless` y `dedicated`. Sin OpenSSL 3 el servidor avisa y vuelve a confiar en el byte del cliente. La imagen de build Ubuntu 18.04 de `docker-build-v2` no trae OpenSSL 3, así que esos builds hoy caen en ese modo.

Verificado en el contenedor del agente: chequeo de sintaxis de los archivos tocados con y sin el verificador, el bloque de CMake encuentra OpenSSL 3.0.13 y compila `quark_server.c`, y una prueba local de `CServerAttestation` con respuestas firmadas con claves en memoria (14/14: acepta la honesta y rechaza replay, contador viejo, otra máquina con el mismo nombre, sin BPF-LSM, build de pruebas sin la opción, pid no protegido, flags alterados y largo incorrecto).

## Qué falta

- Compilar y cargar el módulo con el comando 4 (en el contenedor no había headers de kernel) y correr los pasos de la VM.
- Compilar el motor completo y probar una partida en red con `RequireQuarkAnticheat=1` en la VM (cliente con Quark, cliente sin Quark, cliente con build de pruebas).
- Decidir cómo tener OpenSSL 3 en la imagen de build del motor (o compilar el servidor fuera de esa imagen).
- La copia de `quark_sdk.c` se lista para todas las plataformas en `rts/System/CMakeLists.txt` desde `f541eae`, sin guarda de Linux; el build de Windows probablemente no compila. Es previo a este cambio.
- Persistencia de claves por cuenta: en el motor dura lo que dura el servidor. Le corresponde al lobby o al autohost, que pueden leer el key id que el servidor escribe en el log.
- Paso 2: TPM (EK, AK, quote de PCRs), I+D.
