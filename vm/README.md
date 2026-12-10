# VM de pruebas de Quark Anticheat

Configuración de la VM CachyOS usada para probar el módulo de kernel, el demonio y el juego.

Acceso: `ssh quark` (usuario `quark`) y `ssh quark-root` (root).

## Sistema

- CachyOS, kernel `7.3.7-2-cachyos` (el módulo debe compilarse contra estos headers: `linux-cachyos-headers 7.3.7-2`). Al 2026-12-10.
- 4 CPU, 7.7 GiB RAM, disco `/` de 56 GiB (35 GiB libres).
- Kernel compilado con clang: `CONFIG_CC_IS_CLANG=y`. `kprobes` habilitado. Firma de módulos opcional (no forzada).

## Herramientas instaladas

| Paquete | Uso |
|---|---|
| `gcc` 16, `clang` 23, `lld` 23, `llvm` 23, `base-devel` | Compilación de C/C++ y del módulo |
| `rust` 1.99 | Demonio Rust (`quark_daemon`) |
| `cmake` 4.4, `ninja` | Build de RecoilEngine |
| `boost`, `devil`, `7zip`, `sdl2-compat`, `openal`, `glew`, `glm` | Dependencias de RecoilEngine |
| `libvorbis`, `libogg`, `freetype2`, `libjpeg-turbo`, `libpng`, `libunwind`, `minizip`, `jsoncpp`, `curl`, `libx11`, `libxcursor`, `python` | Dependencias de RecoilEngine |

`zlib` no se instaló a propósito: entra en conflicto con `zlib-ng-compat`, que ya provee la misma API.

## Quark Anticheat

Instalado con los paquetes `quark-anticheat-daemon` y `quark-anticheat-dkms`, compilados en la VM (2026-12-10). DKMS recompila el módulo en cada actualización del kernel y genera la clave de firma de la máquina en `/etc/quark-anticheat/`. BPF-LSM está activo (`bpf` figura en `/sys/kernel/security/lsm`).

El módulo de los paquetes es de release y se niega a proteger procesos dentro de una VM, así que **no sirven los paquetes publicados**. Para la VM se compilan cambiando `dkms.conf` al target `testing`:

```bash
# en el host
ssh quark 'bash -c "rm -rf ~/quark-pkg && mkdir ~/quark-pkg"'
git archive HEAD -- . ':!docs' | ssh quark 'tar -x -C quark-pkg'
# en la VM
cd ~/quark-pkg
sed -i 's/^MAKE\[0\]="make KDIR=/MAKE[0]="make testing KDIR=/' packaging/dkms/dkms.conf
git init -q && git add -A && git commit -qm "VM build"   # build-packages.sh empaqueta HEAD
packaging/arch/build-packages.sh
sudo pacman -U packaging/arch/out/quark-anticheat-{daemon,dkms}-*.pkg.tar.zst
sudo modprobe quark_kernel
sudo systemctl enable --now quark.socket
```

La instalación manual anterior (`tooling/install.sh`) quedó respaldada en `/root/quark-manual-install.bak`. No usar ambas a la vez: las unidades de `/etc/systemd/system` tapan las del paquete.

- Ruta: `~/Projects/Quark-Anticheat` (copia sin `.git`, enviada desde el host con `git archive HEAD | ssh quark tar -x -C Projects/Quark-Anticheat`). La clave se genera en la VM con `tooling/keys/generate-testing-key.sh` antes de compilar.
- Userspace: `make` compila el demonio, el cliente, el juego de prueba y el cheat.
- Módulo de kernel: `make -C kernel` (el Makefile añade `LLVM=1` si el kernel fue compilado con clang). Se compila en la VM, nunca se copia un `.ko` del host, porque el kernel del host es distinto.
- Pruebas:
  - `./run_test_kernel.sh` como root (`ssh quark-root`): **pasa**. El módulo bloquea la escritura y la vida se mantiene en 100.
  - `./run_test.sh` (solo userspace): **se cuelga**, sin causa encontrada todavía.

## RecoilEngine (contenido antiguo, de la VM anterior)

- Ruta: `~/RecoilEngine`. Contiene la compilación anterior con el SDK de Quark enlazado (`build/spring`, `build/spring-headless`).
- Versión: `spring` reporta `2026.07.01-41-g29e5b0b HEAD`, con los cambios del commit `e5017dbf0` del fork copiados encima (sin commit en la VM).
- SDK: la copia en `rts/System/QuarkAnticheat/` hay que actualizarla cuando cambia `sdk/` (copiar `quark_sdk.c` y `quark_sdk.h`) y recompilar con `make -C build -j4 engine-legacy`. La copia anterior quedó en `~/quark-sdk.old/`.
- Si CMake falla con `no such file or directory` al reconfigurar, es porque no existe `/usr/bin/gmake`: ejecutar `cmake -DCMAKE_MAKE_PROGRAM=/usr/bin/make build`.
- El motor se niega a arrancar si el demonio no está disponible (probado) o si BPF-LSM no está activo (no probado: requiere reiniciar sin `bpf`). El mensaje sale por stderr, así que desde un launcher `.desktop` no se ve.
- Contenido: `build/maps` (Techno Lands), `build/packages`, `build/rapid`. La partida carga y entra en juego, pero las dos IA fallan al iniciar (`AI script: 'script/dev/init.as' is missing!`) y la partida termina enseguida.
- Archivo de partida: `build/skirmish_2ai.txt` (2 IA BARb, mapa Techno Lands).

Compilación nueva que hicimos en la VM (independiente de la anterior):

- Ruta: `~/Projects/RecoilEngine` (build en `build/`), instalación en `~/recoil-install`.
- Binarios: `~/recoil-install/spring` y `~/recoil-install/spring-headless`, versión `105.0.1`.
- Sin contenido de juego.
- Workarounds necesarios:
  1. Repo sin tags de git: se creó la etiqueta `105.0.1` en la copia de la VM para que el script de versión funcione.
  2. GNU ld rechaza `-Wl,--icf=all`: se configuró `-DCMAKE_EXE_LINKER_FLAGS=-fuse-ld=lld` (y shared/module).
  3. Config: `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RELEASE -DBUILD_spring-headless=ON -DBUILD_spring-dedicated=OFF -DAI_TYPES=NONE`.

## Launchers de escritorio

Archivos fuente en `vm/`. Copias en `/home/quark/Desktop/`:

- `BeyondAllReason-Quark.desktop`: abre el motor con `~/RecoilEngine/build`.
- `BAR-2xAI-Skirmish-Quark.desktop`: partida 2xIA con `skirmish_2ai.txt`.
- `recoil.desktop`: abre `~/recoil-install/spring` (sin contenido de juego). Creado en la VM, no está en el repo.

Los `Exec` usan `SPRING_DATADIR=/home/quark/RecoilEngine/build:/home/quark/RecoilEngine/cont`.

Nota: los launchers `*-Quark` usan el binario de `~/RecoilEngine`, que enlaza el SDK de Quark.

## Pendiente

- Corregir el script faltante de las IA BARb.
- Investigar el cuelgue de `run_test.sh`.
- Actualizar el puntero del submódulo `RecoilEngine` al commit `e5017dbf0`.
