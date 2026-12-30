#!/usr/bin/env bash
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
FW_DIR="$REPO_ROOT/firmware"
REL_DIR="$FW_DIR/release"
ENV_NAME="waveshare_amoled_1_75"
BUILD_DIR="$FW_DIR/.pio/build/$ENV_NAME"

PIO_BIN="$REPO_ROOT/.venv-pio/bin/pio"
ESPTOOL_BIN="$REPO_ROOT/.venv-pio/bin/esptool"
if [[ ! -x "$PIO_BIN" ]]; then
  PIO_BIN="$(command -v pio)"
fi
if [[ ! -x "$ESPTOOL_BIN" ]]; then
  ESPTOOL_BIN="$(command -v esptool || command -v esptool.py)"
fi

echo "=== Building EYES ESP32-S3 Firmware ($ENV_NAME) ==="
cd "$FW_DIR"
"$PIO_BIN" run -e "$ENV_NAME"

mkdir -p "$REL_DIR"

# Locate boot_app0.bin from installed framework package
BOOT_APP0="$(find "$HOME/.platformio/packages" -name "boot_app0.bin" 2>/dev/null | head -n 1 || true)"
if [[ -z "$BOOT_APP0" ]]; then
  echo "ERROR: Could not locate boot_app0.bin in ~/.platformio/packages"
  exit 1
fi

echo "=== Packaging Release Binaries ==="
cp "$BUILD_DIR/firmware.bin" "$REL_DIR/firmware.bin"
cp "$BUILD_DIR/bootloader.bin" "$REL_DIR/bootloader.bin"
cp "$BUILD_DIR/partitions.bin" "$REL_DIR/partitions.bin"

"$ESPTOOL_BIN" --chip esp32s3 merge-bin \
  -o "$REL_DIR/eyes_merged_0x0.bin" \
  --flash-mode qio \
  --flash-freq 80m \
  --flash-size 16MB \
  0x0000  "$BUILD_DIR/bootloader.bin" \
  0x8000  "$BUILD_DIR/partitions.bin" \
  0xe000  "$BOOT_APP0" \
  0x10000 "$BUILD_DIR/firmware.bin"

cd "$REL_DIR"
shasum -a 256 firmware.bin eyes_merged_0x0.bin > SHA256SUMS.txt

cat > "$REL_DIR/FLASH_INSTRUCTIONS.md" <<'EOF'
# Flashing EYES Firmware to Waveshare ESP32-S3-Touch-AMOLED-1.75 (SKU 31261)

## Option 1: Single-Command Full Factory Flash (Recommended)

Plug the Waveshare board in via a **data-capable USB-C cable**. If the port does not appear, hold **BOOT (GPIO0)** while plugging in USB-C (or tapping reset).

### macOS / Linux
```bash
esptool --chip esp32s3 --port /dev/cu.usbmodem* --baud 921600 \
  write-flash --flash-mode qio --flash-freq 80m --flash-size 16MB \
  0x0 firmware/release/eyes_merged_0x0.bin
```

### Windows (PowerShell)
```powershell
esptool --chip esp32s3 --port COM3 --baud 921600 `
  write-flash --flash-mode qio --flash-freq 80m --flash-size 16MB `
  0x0 firmware/release/eyes_merged_0x0.bin
```

## Option 2: App-Only Fast Update (After Initial Factory Flash)
```bash
esptool --chip esp32s3 --port /dev/cu.usbmodem* --baud 921600 \
  write-flash 0x10000 firmware/release/firmware.bin
```

## Option 3: Browser Web Serial Flasher
Open the EYES web hub in Chrome or Edge, scroll to **Web Serial Flasher**, select `firmware/release/eyes_merged_0x0.bin`, and click **Flash over USB-C**.
EOF

echo "=== Release Artifacts Ready ==="
ls -lh "$REL_DIR/firmware.bin" "$REL_DIR/eyes_merged_0x0.bin"
cat "$REL_DIR/SHA256SUMS.txt"
