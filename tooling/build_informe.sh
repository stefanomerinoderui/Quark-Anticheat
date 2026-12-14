#!/bin/sh
# Genera build/Informe-PIF-AAAA-MM-DD.{pdf,tex} desde el vault. Requiere pandoc y tectonic (o xelatex).
# Fuente (Reglamento RR-97/23, Art. 20: Times New Roman 12):
#  - Si el sistema tiene Times New Roman (fc-list) y xelatex, se compila con xelatex y esa fuente.
#    En Arch/CachyOS la fuente viene del paquete ttf-ms-fonts (AUR, licencia de Microsoft).
#  - Si no, se usa TeX Gyre Termes con tectonic: clon metrico de Times, con el mismo ancho de
#    caracteres, porque tectonic no carga Times New Roman del sistema.
#  FUENTE=termes fuerza TeX Gyre Termes; PDF_ENGINE=... fuerza el motor.
set -e
cd "$(dirname "$0")/.."
SRC=docs/obsidian-vault/quark-vault/01-Project/Informe-PIF-Avance.md
D=${1:-$(date +%F)}
REV="$(git rev-parse --short HEAD)$(git diff --quiet HEAD -- "$SRC" tooling/informe || echo ' +cambios sin commitear')"
case "$(echo "$D" | cut -d- -f2)" in
  01) M=Enero;; 02) M=Febrero;; 03) M=Marzo;; 04) M=Abril;; 05) M=Mayo;; 06) M=Junio;;
  07) M=Julio;; 08) M=Agosto;; 09) M=Septiembre;; 10) M=Octubre;; 11) M=Noviembre;; 12) M=Diciembre;;
esac
mkdir -p build
DEFAULTS=tooling/informe/defaults.yaml
ENGINE=${PDF_ENGINE:-tectonic}
if [ "${FUENTE:-}" != termes ] && command -v fc-list >/dev/null && fc-list | grep -q "Times New Roman" \
   && { [ -n "${PDF_ENGINE:-}" ] || command -v xelatex >/dev/null; }; then
  DEFAULTS=build/defaults-tnr.yaml
  ENGINE=${PDF_ENGINE:-xelatex}
  sed -e 's/^  mainfont: texgyretermes$/  mainfont: "Times New Roman"/' -e '/^  mainfontoptions:/d' \
    tooling/informe/defaults.yaml > "$DEFAULTS"
  echo "Fuente: Times New Roman ($ENGINE)"
else
  echo "Fuente: TeX Gyre Termes ($ENGINE); Times New Roman no disponible o FUENTE=termes"
fi
# Logo de la UCP en la caratula (ruta absoluta: tectonic no usa TEXINPUTS).
LOGO=docs/figuras/ucp/imagotipo-ucp.png
: > build/logo.tex
[ -f "$LOGO" ] && printf '\\def\\ucplogopath{%s}\n' "$PWD/$LOGO" > build/logo.tex
for ext in pdf tex; do
  pandoc -d "$DEFAULTS" --pdf-engine="$ENGINE" -H build/logo.tex -M "date=$M de $(echo "$D" | cut -d- -f1)" -M "subject=Versión del documento: $D, commit $REV" "$SRC" -o "build/Informe-PIF-$D.$ext"
done
echo "OK build/Informe-PIF-$D.pdf (commit $REV)"
