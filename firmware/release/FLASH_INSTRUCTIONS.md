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
