#!/usr/bin/env bash
set -euo pipefail

TITLE_ID="DEADSTATE00"
USB_ROOT="usb_out"
GAME_DIR="${USB_ROOT}/${TITLE_ID}"
USRDIR="${GAME_DIR}/USRDIR"

rm -rf "${USB_ROOT}"
mkdir -p "${USB_ROOT}/packages" "${USRDIR}/weapons"

if [ -f "${TITLE_ID}.pkg" ]; then
  cp -f "${TITLE_ID}.pkg" "${USB_ROOT}/packages/"
fi

if [ -f "dead_state_ga.self" ]; then
  cp -f dead_state_ga.self "${USRDIR}/EBOOT.BIN"
elif [ -f "pkg_build/USRDIR/EBOOT.BIN" ]; then
  cp -f pkg_build/USRDIR/EBOOT.BIN "${USRDIR}/EBOOT.BIN"
fi

[ -f "pkg_assets/PARAM.SFO" ] && cp -f pkg_assets/PARAM.SFO "${GAME_DIR}/PARAM.SFO"
[ -f "pkg_assets/ICON0.PNG" ] && cp -f pkg_assets/ICON0.PNG "${GAME_DIR}/ICON0.PNG"
[ -f "pkg_assets/PIC1.PNG" ]  && cp -f pkg_assets/PIC1.PNG "${GAME_DIR}/PIC1.PNG"

if [ -d "weapons_png" ] && compgen -G "weapons_png/*.png" > /dev/null; then
  cp -f weapons_png/*.png "${USRDIR}/weapons/"
fi

echo "USB payload ready at: ${USB_ROOT}/"
echo "Copy contents of ${USB_ROOT}/ to the root of a FAT32 MBR USB drive."
