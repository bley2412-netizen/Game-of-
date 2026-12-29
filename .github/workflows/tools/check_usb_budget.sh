#!/usr/bin/env bash
set -euo pipefail

TARGET_DIR="${1:-usb_out}"
WARN_MB="${2:-180}"

if [ ! -d "$TARGET_DIR" ]; then
  echo "Missing directory: $TARGET_DIR"
  exit 1
fi

du -sh "$TARGET_DIR" "$TARGET_DIR/DEADSTATE00/USRDIR/weapons" "$TARGET_DIR/packages" 2>/dev/null || true

BYTES=$(du -sb "$TARGET_DIR" | awk '{print $1}')
MB=$((BYTES / 1024 / 1024))
echo "Total staged size: ${MB} MB (warn threshold: ${WARN_MB} MB)"

if [ "$MB" -gt "$WARN_MB" ]; then
  echo "Note: above ${WARN_MB} MB — trim unused PNG variants or re-encode audio before flashing."
fi
