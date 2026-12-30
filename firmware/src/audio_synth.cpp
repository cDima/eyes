#include "audio_synth.h"
#include "pin_config.h"

#include <Wire.h>
#include <ESP_I2S.h>
#include <SD_MMC.h>
#include <math.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

static constexpr uint32_t kSampleRate = 16000;
static constexpr size_t   kChunkFrames = 256;

static I2SClass      s_i2s;
static QueueHandle_t s_sfxQueue     = nullptr;
static bool          s_audioReady   = false;
static bool          s_sdAvailable  = false;
static volatile bool    s_sfxEnabled = true;
static volatile uint8_t s_volume     = 75;
static bool          s_paAwake      = false;

static bool es8311WriteReg(uint8_t reg, uint8_t val) {
    Wire.beginTransmission(I2C_ADDR_ES8311);
    Wire.write(reg);
    Wire.write(val);
    return (Wire.endTransmission() == 0);
}

/**
 * Configure ES8311 Audio Codec over I2C (0x18) for 16 kHz / 16-bit I2S Slave playback.
 * MCLK (4.096 MHz = 256 * 16 kHz) MUST already be active from ESP32-S3 I2S Master.
 */
static bool es8311InitCodec() {
    // Soft reset & clock manager bring-up
    if (!es8311WriteReg(0x00, 0x1F)) return false;
    vTaskDelay(pdMS_TO_TICKS(15));
    es8311WriteReg(0x00, 0x80); // Power-on, CSM on

    // Noise immunity & analog bias (recommended for ES8311 on ESP32-S3 boards)
    es8311WriteReg(0x44, 0x08);
    es8311WriteReg(0x44, 0x08);

    // Clock config: MCLK from MCLK pin (256 * Fs = 4.096 MHz -> 16 kHz)
    es8311WriteReg(0x01, 0x3F); // Enable all internal clocks
    es8311WriteReg(0x02, 0x00); // Pre-div = 1, mult = 1
    es8311WriteReg(0x03, 0x10); // Fs mode = single speed, OSR = 64
    es8311WriteReg(0x04, 0x10); // DAC OSR = 64
    es8311WriteReg(0x05, 0x00); // ADC/DAC clk div = 1
    es8311WriteReg(0x06, 0x03); // BCLK div
    es8311WriteReg(0x07, 0x00); // LRCK div H
    es8311WriteReg(0x08, 0xFF); // LRCK div L (256 - 1)

    // Serial data format: Standard I2S, 16-bit
    es8311WriteReg(0x09, 0x0C); // SDP In: 16-bit I2S
    es8311WriteReg(0x0A, 0x0C); // SDP Out: 16-bit I2S

    // Power up analog references, VMID & DAC output driver
    es8311WriteReg(0x0D, 0x01); // Power up analog & VMID
    es8311WriteReg(0x0E, 0x02); // Enable analog PGA/DAC bias
    es8311WriteReg(0x12, 0x00); // Power up DAC
    es8311WriteReg(0x13, 0x10); // Enable output driver to speaker amp
    es8311WriteReg(0x1C, 0x6A); // ADC EQ bypass / DC offset

    // Unmute DAC & set initial digital volume
    es8311WriteReg(0x31, 0x00); // Unmute DAC
    es8311WriteReg(0x32, 0xBF); // ~0 dB clean output (scaled further in synth)
    es8311WriteReg(0x37, 0x08); // DAC ramp rate
    return true;
}

static void paSetEnabled(bool on) {
    if (on && !s_paAwake) {
        digitalWrite(AUDIO_PA_PIN, HIGH);
        // NS4150B Class-D amp requires ~175 ms charge-pump ramp before audio starts
        vTaskDelay(pdMS_TO_TICKS(185));
        s_paAwake = true;
    } else if (!on && s_paAwake) {
        digitalWrite(AUDIO_PA_PIN, LOW);
        s_paAwake = false;
    }
}

static void writeSilenceFrames(uint32_t frames) {
    int16_t zeros[kChunkFrames * 2] = {};
    while (frames > 0) {
        size_t n = (frames > kChunkFrames) ? kChunkFrames : frames;
        s_i2s.write(reinterpret_cast<uint8_t *>(zeros), n * 2 * sizeof(int16_t));
        frames -= n;
    }
}

/**
 * Play an optional 16-bit mono/stereo PCM WAV from SD card (/sounds/<name>.wav).
 * Returns true if file existed and played; false falls back to built-in retro synth.
 */
static bool tryPlaySdWav(SfxId sfx) {
    if (!s_sdAvailable) return false;
    const char *path = nullptr;
    switch (sfx) {
        case SFX_BOOT:  path = "/sounds/boot.wav";  break;
        case SFX_PET:   path = "/sounds/pet.wav";   break;
        case SFX_DIZZY: path = "/sounds/dizzy.wav"; break;
        case SFX_SMUG:  path = "/sounds/smug.wav";  break;
        case SFX_BARK:  path = "/sounds/bark.wav";  break;
        case SFX_CLICK: path = "/sounds/click.wav"; break;
        default: return false;
    }
    if (!SD_MMC.exists(path)) return false;

    File f = SD_MMC.open(path, FILE_READ);
    if (!f || f.size() <= 44) {
        if (f) f.close();
        return false;
    }

    // Skip standard 44-byte WAV header
    f.seek(44);
    int16_t inBuf[kChunkFrames];
    int16_t outStereo[kChunkFrames * 2];
    float gain = static_cast<float>(s_volume) / 100.0f;

    while (f.available()) {
        size_t bytesRead = f.read(reinterpret_cast<uint8_t *>(inBuf), sizeof(inBuf));
        size_t samples = bytesRead / sizeof(int16_t);
        if (samples == 0) break;
        for (size_t i = 0; i < samples; ++i) {
            int16_t s = static_cast<int16_t>(inBuf[i] * gain);
            outStereo[i * 2]     = s;
            outStereo[i * 2 + 1] = s;
        }
        s_i2s.write(reinterpret_cast<uint8_t *>(outStereo), samples * 2 * sizeof(int16_t));
    }
    f.close();
    return true;
}

/**
 * Synthesize clean, musical retro desk-buddy chirps with smooth ADSR envelopes.
 */
static void playToneSweep(float fStart, float fEnd, uint32_t durMs, float vibratoHz, float vibratoDepth, bool addHarmonic) {
    uint32_t totalFrames = (kSampleRate * durMs) / 1000;
    int16_t buf[kChunkFrames * 2];
    float phase = 0.0f;
    float gain = (static_cast<float>(s_volume) / 100.0f) * 14500.0f;

    uint32_t frameIdx = 0;
    while (frameIdx < totalFrames) {
        size_t n = totalFrames - frameIdx;
        if (n > kChunkFrames) n = kChunkFrames;

        for (size_t i = 0; i < n; ++i) {
            float t = static_cast<float>(frameIdx + i) / static_cast<float>(totalFrames);
            float timeSec = static_cast<float>(frameIdx + i) / static_cast<float>(kSampleRate);
            float freq = fStart + (fEnd - fStart) * t;
            if (vibratoHz > 0.0f) {
                freq += sinf(2.0f * M_PI * vibratoHz * timeSec) * vibratoDepth;
            }
            phase += (2.0f * M_PI * freq) / static_cast<float>(kSampleRate);
            if (phase > 2.0f * M_PI) phase -= 2.0f * M_PI;

            // Smooth attack (8%) and release (25%) envelope — zero pops/clicks
            float env = 1.0f;
            if (t < 0.08f) env = t / 0.08f;
            else if (t > 0.75f) env = (1.0f - t) / 0.25f;

            float wave = sinf(phase);
            if (addHarmonic) {
                wave = wave * 0.78f + sinf(phase * 2.0f) * 0.16f + sinf(phase * 3.0f) * 0.06f;
            }

            int16_t sample = static_cast<int16_t>(wave * env * gain);
            buf[i * 2]     = sample;
            buf[i * 2 + 1] = sample;
        }
        s_i2s.write(reinterpret_cast<uint8_t *>(buf), n * 2 * sizeof(int16_t));
        frameIdx += n;
    }
}

static void renderSfx(SfxId sfx) {
    if (!s_sfxEnabled || s_volume == 0) return;

    paSetEnabled(true);
    if (!tryPlaySdWav(sfx)) {
        switch (sfx) {
            case SFX_BOOT:
                playToneSweep(523.25f, 523.25f, 75, 0, 0, true);
                playToneSweep(659.25f, 659.25f, 75, 0, 0, true);
                playToneSweep(783.99f, 1046.5f, 160, 0, 0, true);
                break;
            case SFX_PET:
                playToneSweep(580.0f, 920.0f, 95, 14.0f, 22.0f, true);
                playToneSweep(880.0f, 1180.0f, 110, 12.0f, 18.0f, true);
                break;
            case SFX_DIZZY:
                playToneSweep(640.0f, 240.0f, 380, 16.0f, 55.0f, false);
                break;
            case SFX_SMUG:
                playToneSweep(310.0f, 380.0f, 90, 0, 0, true);
                playToneSweep(360.0f, 290.0f, 140, 8.0f, 15.0f, true);
                break;
            case SFX_BARK:
                playToneSweep(420.0f, 760.0f, 75, 0, 0, true);
                writeSilenceFrames(700);
                playToneSweep(460.0f, 840.0f, 85, 0, 0, true);
                break;
            case SFX_CLICK:
                playToneSweep(980.0f, 1260.0f, 32, 0, 0, false);
                break;
            default:
                break;
        }
    }
    writeSilenceFrames(512);
}

static void audioTask(void *arg) {
    SfxId sfx = SFX_NONE;
    uint32_t lastPlayedMs = 0;

    for (;;) {
        if (xQueueReceive(s_sfxQueue, &sfx, pdMS_TO_TICKS(400)) == pdTRUE) {
            renderSfx(sfx);
            lastPlayedMs = millis();
        } else if (s_paAwake && (millis() - lastPlayedMs) > 2500) {
            // Put NS4150B amp back to low-power sleep when idle to extend battery life
            paSetEnabled(false);
        }
    }
}

bool audioInit(bool enabled, uint8_t volumePercent, bool sdAvailable) {
    s_sfxEnabled  = enabled;
    s_volume      = constrain(volumePercent, 0, 100);
    s_sdAvailable = sdAvailable;

    // Configure GPIO46 (NS4150B amp shutdown) safely LOW after boot strapping completes
    pinMode(AUDIO_PA_PIN, OUTPUT);
    digitalWrite(AUDIO_PA_PIN, LOW);
    s_paAwake = false;

    // 1. Start I2S Master FIRST so ES8311 receives stable 4.096 MHz MCLK
    s_i2s.setPins(I2S_BCLK_PIN, I2S_WS_PIN, I2S_DOUT_PIN, I2S_DIN_PIN, I2S_MCLK_PIN);
    if (!s_i2s.begin(I2S_MODE_STD, kSampleRate, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO, I2S_STD_SLOT_BOTH)) {
        Serial.println("[AUDIO] I2S master init failed");
        return false;
    }
    delay(55); // Allow ES8311 POR + MCLK lock

    // 2. Configure ES8311 codec registers over I2C
    if (!es8311InitCodec()) {
        Serial.println("[AUDIO] ES8311 codec not detected at 0x18");
        return false;
    }

    s_sfxQueue = xQueueCreate(6, sizeof(SfxId));
    xTaskCreatePinnedToCore(audioTask, "eyes_audio", 4096, nullptr, 1, nullptr, 0);
    s_audioReady = true;
    return true;
}

void audioSetConfig(bool enabled, uint8_t volumePercent) {
    s_sfxEnabled = enabled;
    s_volume     = constrain(volumePercent, 0, 100);
    if (!enabled) {
        paSetEnabled(false);
    }
}

void audioPlay(SfxId sfx) {
    if (!s_audioReady || !s_sfxQueue || !s_sfxEnabled || sfx == SFX_NONE) return;
    xQueueSend(s_sfxQueue, &sfx, 0);
}

bool audioIsReady() {
    return s_audioReady;
}
