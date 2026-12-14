---
title: Firma con curvas elípticas (ECDSA P-256) en el canal netlink y el challenge de atestación
tags: [tecnico, seguridad, criptografia, firma, atestacion, decision]
status: draft
updated: 2026-12-14
---

# Firma con curvas elípticas (ECDSA P-256) en el canal netlink y el challenge de atestación

Nota de decisión e investigación. Documenta por qué Quark firma con criptografía de curvas elípticas (ECC) y, dentro de ECC, por qué con ECDSA sobre la curva P-256 y SHA-256, frente a Ed25519 y RSA. Punto de partida elegido por el equipo: el primer de Cloudflare sobre ECC (Sullivan, 2013). El resto se apoya en fuentes primarias (NIST, SECG, IETF, TCG, código del kernel) y en el código del repositorio.

## 1. Decisión

- **Algoritmo:** ECDSA sobre P-256 (también llamada `secp256r1` o `prime256v1`; Nir et al., 2018, Apéndice A), con SHA-256 como función de hash.
- **Dónde se usa:**
  1. Canal de control netlink `quark_cli` → módulo de kernel (comandos 1, 2, 3 y, en la rama del challenge, 4). Firma `quark_cli` en espacio de usuario; verifica el kernel. Vigente en `main` desde el commit `48cc3f6` (2026-08-31).
  2. Challenge de atestación cliente → servidor del juego (rama `feature/attest-challenge@b13543b`, sin mergear). Firma `quark_cli` con la **misma** clave de la máquina; verifica el servidor con OpenSSL. Ver [[Attestation-Challenge]] (nota que vive en esa rama hasta que se mergee).
- **Motivo principal:** el kernel de Linux trae en su API criptográfica un verificador ECDSA para curvas NIST (P-256 incluida) y no trae uno para Ed25519. Como el canal netlink lo verifica el kernel, la curva tiene que ser una que el kernel sepa verificar. P-256 además es obligatoria en los TPM 2.0 de PC (TCG, 2024), lo que deja abierta la fase con TPM sin cambiar de algoritmo.
- **Ed25519** sería técnicamente mejor en el tramo cliente → servidor (firma determinista, claves y firmas más chicas, menos trampas de implementación), pero usarlo obligaría a manejar dos claves por máquina y no tiene soporte obligatorio en TPM de PC. Se descarta por ahora (§7).
- **RSA** no se usa: para el mismo nivel de seguridad (128 bits) necesita claves y firmas de 3072 bits, es decir, 384 bytes por firma contra 64-72 de ECDSA (§5).

## 2. Qué firma Quark hoy (verificado en el código)

| Paso | Quién firma | Quién verifica | Dónde |
|---|---|---|---|
| Comandos netlink 1/2/3 (y 4 en la rama) | `quark_cli` (root), OpenSSL EVP, `EVP_DigestSignInit(..., EVP_sha256(), ...)` | Kernel, `crypto_alloc_sig("x962(ecdsa-nist-p256)")` | `quark_daemon/quark_cli.c:94-95` (main); `kernel/quark_kernel.c:127-152`, `:139` |
| Reporte de atestación | `quark_cli` vía `sdk/quark_attest_sign.c:81-82` | Servidor del juego, `EVP_DigestVerify` | `sdk/quark_server.c:42`, `:74-75` (rama) |
| Generación de la clave | DKMS al instalar: `openssl ecparam -name prime256v1 -genkey` | — | `packaging/dkms/quark-dkms-prebuild.sh:42`; pruebas: `tooling/keys/generate-testing-key.sh:30` |

- El demonio en Rust **no firma ni verifica**: recibe el challenge del juego, se lo pasa a `quark_cli` y devuelve la respuesta firmada (`quark_daemon/src/attest.rs:1-4` en la rama). No hay biblioteca criptográfica en `quark_daemon/Cargo.toml`.
- El kernel **solo verifica**. La clave pública va embebida en el módulo (`kernel/quark_pubkey.h`, 65 bytes `0x04 || X || Y`); la privada queda en disco para `quark_cli` (`/etc/quark-anticheat`, generada por DKMS).
- Formato de firma: DER (ASN.1), el que produce OpenSSL y el que espera la plantilla `x962` del kernel; tamaño máximo 72 bytes (`kernel/quark_kernel.c:48`, `sdk/quark_attest.h`, campo de firma "rellenada a 72").

## 3. Por qué curvas elípticas (resumen del primer de Cloudflare)

Sullivan (2013) explica la criptografía de clave pública a partir de la idea de **función trampa** (*trapdoor function*): una operación fácil en un sentido y difícil de deshacer.

- **RSA:** multiplicar dos primos es fácil; factorizar el producto es difícil. El artículo señala que, a medida que crecen las claves, la distancia entre "lo fácil" y "lo difícil" se achica más rápido de lo deseable, porque existen algoritmos de factorización bastante mejores que probar todo. Por eso las claves RSA tienen que crecer mucho para seguir siendo seguras, lo que pesa en equipos chicos o con poca energía. Cita textual: "In an ideal Trapdoor Function, the easy way and the hard way get harder at the same rate."
- **Curva elíptica:** el conjunto de puntos que cumple `y² = x³ + a·x + b`, tomado módulo un primo `p` para trabajar con números enteros. Sobre esos puntos hay una "suma" (el artículo la llama *dot*, con la analogía del billar): la recta que pasa por dos puntos corta a la curva en un tercero, que se refleja sobre el eje x.
- **La trampa de ECC:** sumar un punto base `G` consigo mismo `d` veces (multiplicación escalar, `Q = d·G`) es rápido; dado `Q`, encontrar `d` es el **problema del logaritmo discreto en curvas elípticas** (ECDLP). `d` es la clave privada y `Q` la pública.
- **Por qué rinde más por bit:** según el artículo, tras casi tres décadas de investigación no se conoce para el ECDLP nada sustancialmente mejor que los ataques genéricos, mientras que para factorizar sí. Ilustración de seguridad "global" de Lenstra que cita el artículo: romper una clave RSA de 228 bits gasta menos energía que hervir una cucharadita de agua; romper una clave ECC de 228 bits, la necesaria para hervir toda el agua de la Tierra. Para igualar eso, RSA necesitaría unos 2380 bits.
- **Firmas:** el artículo presenta ECDSA como el algoritmo de firma sobre curvas elípticas y mide, con OpenSSL en una laptop de 2013, unas 23 veces más firmas por segundo con ECDSA de 256 bits que con RSA de 2048 bits. Es una medición de 2013 y de otro equipo; **Quark no midió rendimiento de firma** (UNVERIFIED para Quark).
- **Advertencias del propio artículo**, que esta nota retoma: desconfianza de una parte de la comunidad hacia las curvas estandarizadas por NIST (y la alternativa Curve25519 de Bernstein), y la dependencia de ECDSA de una buena fuente de aleatoriedad, con los casos de la PlayStation 3 de Sony y de un generador defectuoso en Android (§6).

## 4. Las cuentas, para poder defenderlo

### 4.1 Nivel de seguridad de P-256

- El orden del grupo de P-256 es un primo `n` de 256 bits (Chen et al., 2023, §3.2.1.3).
- El mejor ataque genérico al ECDLP (rho de Pollard) necesita del orden de `√n` operaciones: `√(2²⁵⁶) = 2¹²⁸`. De ahí que P-256 dé **128 bits de seguridad**. FIPS 186-5, Tabla 1: un `n` de 256 a 383 bits da "al menos 128 bits" (NIST, 2023).
- Equivalencias de NIST (SP 800-57 Parte 1, Tabla 2; Barker, 2020): 128 bits de seguridad = AES-128 = RSA de 3072 bits = ECC de 256 bits. 112 bits = RSA de 2048 = ECC de 224. Es decir: **P-256 empata con RSA-3072, no con RSA-2048**.

### 4.2 Tamaños

| | Clave privada | Clave pública | Firma |
|---|---|---|---|
| ECDSA P-256 | 32 B | 65 B sin comprimir (`0x04 ‖ X ‖ Y`, 1 + 32 + 32); 33 B comprimida | 64 B en crudo (`r ‖ s`); **hasta 72 B en DER** |
| Ed25519 | 32 B | 32 B | 64 B fijos |
| RSA-3072 | ~384 B de módulo (más exponentes y primos) | 384 B de módulo + exponente | 384 B |
| RSA-2048 (112 bits) | ~256 B de módulo | 256 B + exponente | 256 B |

Por qué 72 bytes en DER: la firma ECDSA es un par `(r, s)`, cada uno de hasta 32 bytes. DER los guarda como `SEQUENCE { INTEGER r, INTEGER s }`. Cada `INTEGER` lleva 2 bytes de cabecera (tipo y largo) y puede necesitar un `0x00` delante si su primer bit vale 1 (para que no se lea como negativo): `2 + 33 = 35` bytes como máximo. La `SEQUENCE` suma 2 bytes de cabecera: `2 + 35 + 35 = 72`. Por eso `QUARK_MAX_SIG_LEN` vale 72 y la respuesta de atestación reserva 72 bytes con el largo real aparte.

Con RSA-3072 la respuesta de atestación pasaría de 307 a unos 940 bytes (168 de reporte + ~390 de clave pública + 2 de largo + 384 de firma, aproximado) y la estructura `quark_netlink_request` pasaría de 72 a 384 bytes de firma.

### 4.3 Cómo firma ECDSA (y por qué el número `k` es crítico)

Con clave privada `d`, punto base `G` de orden `n` y `z` = SHA-256 del mensaje (FIPS 186-5, §6.4.1):

1. Elegir un número secreto `k` entre 1 y `n − 1`, **nuevo para cada firma**.
2. `R = k·G`; `r = x(R) mod n`.
3. `s = k⁻¹ · (z + r·d) mod n`.
4. La firma es `(r, s)`.

Para verificar, con la clave pública `Q = d·G`: `u₁ = z·s⁻¹`, `u₂ = r·s⁻¹`, y se comprueba que la coordenada x de `u₁·G + u₂·Q` sea `r` (mod `n`). Funciona porque `u₁·G + u₂·Q = s⁻¹(z + r·d)·G = k·G = R`.

## 5. Comparación para el caso de Quark

| Criterio | ECDSA P-256 | Ed25519 | RSA (3072 para 128 bits) |
|---|---|---|---|
| Seguridad | ~128 bits | ~128 bits (Josefsson & Liusvaara, 2017; NIST, 2023, §7.1) | 128 bits con 3072; 112 con 2048 (SP 800-57) |
| Aprobado por NIST | Sí, FIPS 186-5 | Sí, FIPS 186-5 (desde 2023) | Sí, FIPS 186-5 |
| **Verificar en el kernel** (crypto API) | **Sí**: `ecdsa-nist-p256` con la plantilla `x962` (firma DER); se usa hoy | **No** en el crypto API (ver nota) | Sí: plantilla `pkcs1(rsa, ...)` (`rsassa-pkcs1.c`) |
| Firmar en el kernel | **No**: la plantilla `x962` solo implementa `verify` | No | Sí: `rsassa-pkcs1.c` implementa `sign` y `set_priv_key` (Kernel development community, s. f.-c) |
| OpenSSL (cliente y servidor) | Sí (`EVP_DigestSign` con SHA-256) | Sí (`EVP_DigestSign` con digest `NULL`, sin hash externo) | Sí |
| TPM 2.0 de PC | **Obligatoria**: `TPM_ALG_ECDSA` y `TPM_ECC_NIST_P256` marcadas "M" | Definida en el registro de algoritmos (`TPM_ALG_EDDSA` 0x0060, curva 25519 0x0040; TCG, 2023), **no** exigida en el perfil de PC (TCG, 2024) | Obligatoria (2048 y 3072) |
| Firma / clave pública | 72 B DER / 65 B | 64 B / 32 B | 384 B / 384 B |
| Número aleatorio por firma | **Sí**, y si falla se pierde la clave (§6). Mitigable con RFC 6979 | No: determinista por diseño | No (PKCS#1 v1.5 es determinista) |
| Desconfianza hacia la curva | Semilla de NIST sin origen explicado (SP 800-186 la publica sin justificarla); no hay ataque conocido | Curva de diseño abierto (Bernstein) | No aplica |
| Post-cuántico (NIST IR 8547) | Obsoleto después de 2030, prohibido después de 2035 | Igual | Igual |

Nota sobre Ed25519 en el kernel: la documentación de firma de módulos del kernel lista como algoritmos soportados RSA, ECDSA NIST P-384 y ML-DSA, sin EdDSA (Kernel development community, s. f.-a). En 2021 se propuso una serie de parches para verificar Ed25519 en certificados X.509 del kernel (Li, 2021); no se encontró evidencia de que se haya integrado. **UNVERIFIED** que ningún kernel 7.x lo incluya: no se revisó el árbol completo de `crypto/`.

Nota sobre "el kernel no firma ECDSA": la plantilla `x962` del kernel asigna solo `verify` y no tiene `sign` (Kernel development community, s. f.-b). Por eso la firma de la atestación no puede hacerla el kernel con ECDSA: la hace `quark_cli` en espacio de usuario. Si alguna vez se quisiera que firme el kernel (variante B del diseño del challenge), con la API actual solo RSA tendría `sign`, o habría que implementar la firma a mano en el módulo. Es una limitación conocida del diseño actual (ver [[Attestation-Challenge]], hallazgo de `--offline-key`: root puede firmar sin pasar por el kernel).

## 6. El riesgo del nonce `k` en ECDSA

La palabra "nonce" se usa en Quark para dos cosas distintas; esta sección habla del `k` interno de ECDSA, no del nonce anti-replay del protocolo.

- FIPS 186-5 (§6.3 y §6.4.1) exige que `k` se genere de nuevo en cada firma, se mantenga secreto y se destruya después.
- **Si se repite `k`** en dos firmas `(r, s₁)` y `(r, s₂)` de mensajes con hash `z₁` y `z₂` (mismo `k` ⇒ mismo `r`):
  - `s₁ − s₂ = k⁻¹ (z₁ − z₂)` ⇒ `k = (z₁ − z₂) / (s₁ − s₂) mod n`.
  - Con `k` conocido: `d = (s₁·k − z₁) / r mod n`. **Sale la clave privada.**
- No hace falta repetir `k` exacto: RFC 6979 advierte que incluso sesgos leves en cómo se elige `k` se convierten en ataques (Pornin, 2013).
- Casos reales citados por Sullivan (2013): la PlayStation 3 de Sony y un generador de números aleatorios defectuoso en Android.

**Cómo está Quark:** `quark_cli` firma con `EVP_DigestSign` de OpenSSL sin parámetros extra, así que usa el modo por defecto, `nonce-type = 0`: `k` aleatorio tomado del generador de OpenSSL (OpenSSL, s. f.). El riesgo queda en la calidad del generador del sistema; no hay evidencia de un problema, pero tampoco se midió (UNVERIFIED).

**Mitigación disponible sin cambiar de curva:** ECDSA determinista (RFC 6979), en que `k` se deriva de la clave privada y del mensaje con HMAC. Está aprobado en FIPS 186-5 y OpenSSL lo ofrece con `nonce-type = 1` (no en su proveedor FIPS). Las firmas siguen siendo ECDSA P-256 normales: el kernel y el servidor las verifican igual. Es un cambio de código chico que **no se hizo**; queda como propuesta para decidir en equipo.

## 7. ¿Por qué P-256 y no Ed25519?

1. **El kernel verifica el canal netlink.** El verificador que trae el kernel es ECDSA sobre curvas NIST. Ed25519 obligaría a escribir y mantener un verificador propio dentro del módulo, código criptográfico en Ring 0 sin revisión externa.
2. **Una sola clave por máquina.** El challenge reutiliza la clave que ya usa el canal netlink: la genera DKMS, su parte pública está embebida en el módulo y `key_id` (SHA-256 de la clave pública) identifica la máquina ante el servidor. Pasar solo la atestación a Ed25519 implicaría una segunda clave, otro enrolamiento y otro archivo que proteger.
3. **Camino a TPM.** El perfil de TPM 2.0 para PC exige ECDSA con P-256 (y P-384) y no exige EdDSA. Si en la fase 2 la clave se mueve a un TPM, el servidor puede seguir verificando ECDSA P-256 sin cambiar de algoritmo.
4. **Mismo nivel de seguridad.** Ambas dan ~128 bits; ninguna mejora la otra en eso.

**Dónde Ed25519 sería mejor:** en el tramo cliente → servidor, que no pasa por el kernel. Ahí ganaría en firma determinista (sin el riesgo de §6), en tamaños (64 B de firma fija y 32 B de clave, la respuesta bajaría de 307 a 264 bytes: 168 de reporte, 32 de clave y 64 de firma, sin campo de largo) y en una curva de diseño más transparente. El servidor y `quark_cli` usan OpenSSL, que soporta Ed25519. Se descarta por los puntos 2 y 3, no por falta de soporte. Si el riesgo del `k` preocupa, el RFC 6979 (§6) da la propiedad principal de Ed25519 sin perder el kernel ni el TPM.

**Por qué no RSA:** el kernel sí sabe verificar (y hasta firmar) RSA, y los TPM lo traen, pero a 128 bits la firma pesa 384 bytes contra 72 y la clave pública 384 contra 65. Con RSA-2048 (256 bytes) la seguridad baja a 112 bits, que NIST da por válidos solo hasta 2030 (Barker, 2020). Para un mensaje netlink y un paquete de red que se mandan en cada partida, no hay motivo para pagar ese tamaño.

**Lo que ninguna de las tres resuelve:** NIST IR 8547 (Moody et al., 2026) marca ECDSA, EdDSA y RSA como vulnerables a una computadora cuántica: obsoletos después de 2030 y prohibidos después de 2035. Elegir entre ellas no cambia ese horizonte; la migración sería a ML-DSA, que el kernel ya acepta para firmar módulos (Kernel development community, s. f.-a). Queda fuera del alcance del PFG.

## 8. Preguntas probables en la defensa

- **¿Por qué no RSA, si es el más conocido?** Porque a igual seguridad (128 bits) ECDSA P-256 usa firmas de 72 bytes y RSA de 384, y porque el problema matemático de ECC no tiene atajos conocidos como la factorización (§3, §4.1).
- **¿P-256 equivale a RSA-2048?** No: a RSA-3072. RSA-2048 da 112 bits (SP 800-57).
- **¿Por qué no Ed25519 si es más moderno?** Porque el kernel no trae verificador Ed25519 y el perfil de TPM de PC exige P-256 (§7).
- **¿Quién firma la atestación, el kernel?** No. El kernel solo verifica ECDSA; firma `quark_cli` con la clave de la máquina. El kernel aporta el dato "este pid está protegido" a través del comando 4, que también exige firma (§2, §5).
- **¿Qué pasa si se repite el número aleatorio de ECDSA?** Se puede despejar la clave privada con dos firmas (§6). Se mitiga con un buen generador o con RFC 6979.
- **¿No es sospechosa una curva de NIST?** No hay ataque conocido contra P-256; la crítica es a la falta de explicación de su semilla (SP 800-186). Se eligió por compatibilidad con el kernel y el TPM, y se deja constancia de la objeción (§3, §5).

## Referencias

Barker, E. (2020). *Recommendation for key management: Part 1 – General* (NIST Special Publication 800-57 Part 1, Rev. 5). National Institute of Standards and Technology. https://doi.org/10.6028/NIST.SP.800-57pt1r5 (Tabla 2 leída en la reproducción de keylength.com, https://keylength.com/en/4, que cita la revisión 6 en borrador con los mismos valores.)

Certicom Research. (2010). *SEC 2: Recommended elliptic curve domain parameters* (Versión 2.0). Standards for Efficient Cryptography Group. https://www.secg.org/sec2-v2.pdf

Chen, L., Moody, D., Randall, K., Regenscheid, A., & Robinson, A. (2023). *Recommendations for discrete logarithm-based cryptography: Elliptic curve domain parameters* (NIST Special Publication 800-186). National Institute of Standards and Technology. https://nvlpubs.nist.gov/nistpubs/SpecialPublications/NIST.SP.800-186.pdf

Josefsson, S., & Liusvaara, I. (2017). *Edwards-curve digital signature algorithm (EdDSA)* (RFC 8032). Internet Research Task Force. https://datatracker.ietf.org/doc/html/rfc8032

Kernel development community. (s. f.-a). *Kernel module signing facility*. The Linux Kernel documentation (v7.3). https://docs.kernel.org/7.3/admin-guide/module-signing.html

Kernel development community. (s. f.-b). *crypto/ecdsa-x962.c: ECDSA X9.62 signature encoding* [Código fuente]. https://cos.googlesource.com/third_party/kernel/+/refs/heads/cos-6.18/crypto/ecdsa-x962.c

Kernel development community. (s. f.-c). *crypto/rsassa-pkcs1.c: RSA signature scheme with appendix, PKCS #1 v1.5* [Código fuente]. https://gbmc.googlesource.com/linux/+/refs/heads/dev-6.17/crypto/rsassa-pkcs1.c

Li, H. (2021, 12 de octubre). *[PATCH v3 0/5] crypto: add eddsa support for x509* [Mensaje en lista de correo]. linux-crypto. https://lore.kernel.org/all/1634005076-17534-1-git-send-email-herbert.tencent@gmail.com/T/

Moody, D., Perlner, R., Regenscheid, A., Robinson, A., & Cooper, D. (2026). *Transition to post-quantum cryptography standards* (NIST IR 8547). National Institute of Standards and Technology. https://nvlpubs.nist.gov/nistpubs/ir/2026/NIST.IR.8547.pdf

National Institute of Standards and Technology. (2023). *Digital signature standard (DSS)* (FIPS PUB 186-5). https://doi.org/10.6028/NIST.FIPS.186-5

Nir, Y., Josefsson, S., & Pegourie-Gonnard, M. (2018). *Elliptic curve cryptography (ECC) cipher suites for Transport Layer Security (TLS) versions 1.2 and earlier* (RFC 8422; Apéndice A, equivalencia secp256r1 = prime256v1 = NIST P-256). Internet Engineering Task Force. https://www.rfc-editor.org/rfc/rfc8422.html

OpenSSL Project. (s. f.). *provider-signature(7)* (OpenSSL 3.2). https://docs.openssl.org/3.2/man7/provider-signature/

Pornin, T. (2013). *Deterministic usage of the digital signature algorithm (DSA) and elliptic curve digital signature algorithm (ECDSA)* (RFC 6979). Internet Engineering Task Force. https://datatracker.ietf.org/doc/html/rfc6979

Sullivan, N. (2013, 24 de octubre). *A (relatively easy to understand) primer on elliptic curve cryptography*. The Cloudflare Blog. https://blog.cloudflare.com/a-relatively-easy-to-understand-primer-on-elliptic-curve-cryptography/

Trusted Computing Group. (2023). *TCG algorithm registry* (Family "2.0", Level 00, Revision 01.34). https://trustedcomputinggroup.org/wp-content/uploads/TCG-Algorithm-Registry-Revision-1.34_pub-1.pdf

Trusted Computing Group. (2024). *TCG PC Client Platform TPM Profile specification for TPM 2.0* (Versión 1.06, Revisión 32). https://trustedcomputinggroup.org/wp-content/uploads/TCG-PC-Client-Platform-TPM-Profile-for-TPM-2.0-Version-1.06-Revision-32_5April24.pdf

---
Fuentes leídas el 2026-12-14. Código leído en `origin/main@804ac70` y `origin/feature/attest-challenge@b13543b`. Redactó agent:claude-opus-5-5 a pedido del equipo; las fuentes y su lectura deben revisarse antes de citarlas en el informe.
