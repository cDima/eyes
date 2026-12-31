#!/usr/bin/env bash
set -euo pipefail

# Upload pre-sliced single-color Black P1S .gcode.3mf plates straight to your
# Bambu Lab P1S microSD card over LAN FTPS (port 990).
#
# Once uploaded, launch directly from:
#   - Bambu Handy app -> Devices -> MicroSD Card -> Models -> tap Print!
#   - OR P1S Screen -> Folder icon (SD Card) -> tap Print!
#
# Usage:
#   ./scripts/upload_to_p1s.sh <PRINTER_IP> <8_DIGIT_ACCESS_CODE> [optional_file.gcode.3mf]

if [[ $# -lt 2 ]]; then
  echo "Usage: $0 <PRINTER_IP> <8_DIGIT_ACCESS_CODE> [optional_file.gcode.3mf]"
  echo "Find IP & 8-digit Access Code on your P1S screen: Settings -> WLAN / LAN"
  exit 1
fi

PRINTER_IP="$1"
ACCESS_CODE="$2"
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SLICED_DIR="$REPO_ROOT/cad/exports/sliced"

if [[ $# -ge 3 ]]; then
  FILES=("$3")
else
  FILES=(
    "$SLICED_DIR/EYES_1_Core_And_Dock_ZeroSupport_P1S.gcode.3mf"
    "$SLICED_DIR/EYES_2_Avocado_v2_3D_ZeroSupport_P1S.gcode.3mf"
    "$SLICED_DIR/EYES_3_Neko_Cat_3D_ZeroSupport_P1S.gcode.3mf"
    "$SLICED_DIR/EYES_4_Grinchy_Pup_Cyber_ZeroSupport_P1S.gcode.3mf"
    "$SLICED_DIR/EYES_5_Rocker_And_Outfits_ZeroSupport_P1S.gcode.3mf"
  )
fi

for FILE_PATH in "${FILES[@]}"; do
  if [[ ! -f "$FILE_PATH" ]]; then
    echo "ERROR: File not found: $FILE_PATH"
    exit 1
  fi
  BASENAME="$(basename "$FILE_PATH")"
  echo "Uploading ${BASENAME} -> ftps://${PRINTER_IP}:990/${BASENAME} ..."
  curl --ftp-ssl-reqd --insecure --silent --show-error --progress-bar \
    --user "bblp:${ACCESS_CODE}" \
    -T "$FILE_PATH" \
    "ftps://${PRINTER_IP}:990/${BASENAME}"
  echo "  [OK] Uploaded ${BASENAME}"
done

echo ""
echo "DONE! You can now start printing from your phone:"
echo "  Bambu Handy -> Devices -> MicroSD Card -> Models"
