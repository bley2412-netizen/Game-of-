#!/usr/bin/env bash
set -euo pipefail

HEADERS=(
  "weapons.h"
  "weapons_generated_meta.h"
  "ds_weapons.h"
  "ds_sprites.h"
  "ds_gta_roam.h"
  "ds_font8x8.h"
  "ds_visual_polish.h"
  "ds_combat_roam.h"
  "ds_save.h"
  "ds_audio_synth.h"
  "ds_world_events.h"
  "ds_endgame_3x.h"
  "ds_world_3x.h"
  "ds_release_3x.h"
)

missing=0
for h in "${HEADERS[@]}"; do
  if [ ! -f "$h" ]; then
    echo "[MISSING] $h"
    missing=$((missing + 1))
  fi
done

png_count=0
if [ -d "weapons_png" ]; then
  png_count=$(find weapons_png -maxdepth 1 -name '*.png' | wc -l)
fi

eboot_ok="no"
if [ -f "usb_out/DEADSTATE00/USRDIR/EBOOT.BIN" ]; then
  eboot_ok="yes"
fi

pkg_ok="no"
if [ -f "DEADSTATE00.pkg" ] || [ -f "usb_out/packages/DEADSTATE00.pkg" ]; then
  pkg_ok="yes"
fi

echo "Headers missing : ${missing}"
echo "Weapon PNGs     : ${png_count} (target: 216)"
echo "Staged EBOOT.BIN: ${eboot_ok}"
echo "PKG present     : ${pkg_ok}"
