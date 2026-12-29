#!/usr/bin/env bash
set -euo pipefail

REQUIRED_HEADERS=(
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

echo "=== Verifying 14 Dead State: Georgia headers ==="
for h in "${REQUIRED_HEADERS[@]}"; do
  if [ ! -f "$h" ]; then
    echo "MISSING: $h"
    exit 1
  fi
done

echo "=== Building EBOOT.BIN + DEADSTATE00.pkg ==="
make clean && make pkg

echo "=== Staging FAT32 USB payload ==="
make usb

echo "=== Checking USB footprint budget (180 MB cap) ==="
make check

echo "Done! Upload DEADSTATE00.pkg or copy usb_out/ to your FAT32 MBR USB drive."
