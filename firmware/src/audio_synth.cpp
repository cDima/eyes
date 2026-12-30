#include "audio_synth.h"
#include "pin_config.h"

#include <Wire.h>
#include <ESP_I2S.h>
#include <SD_MMC.h>
#include <math.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

static constexpr uint32_t kSampleRate  = 16000;
static constexpr size_t   kChunkFrames = 256;

static I2SClass      s_i2s;
static QueueHandle_t s_sfxQueue     = nullptr;
static bool          s_audioReady   = false;
static bool          s_micOnline    = false;
static bool          s_sdAvailable  = false;
static volatile bool    s_sfxEnabled = true;
static volatile uint8_t s_volume     = 75;
static volatile bool    s_micEnabled = true;
static volatile uint8_t s_micSens    = MIC_MED;
static bool          s_paAwake      = false;

// Live offline ES7210 mic reactivity metrics (written by Core 0 audioTask, read by Core 1 UI)
static volatile float s_micRms       = 0.0f;
static volatile float s_grooveLevel  = 0.0f;
static volatile bool  s_clapPending  = false;
static float          s_slowEnv      = 0.02f;
static uint32_t       s_lastClapMs   = 0;
static uint32_t       s_muteMicUntil = 0; // Suppresses self-triggering right after speaker plays

static bool i2cWriteReg(uint8_t addr, uint8_t reg, uint8_t val) {
    Wire.beginTransmission(addr);
    Wire.write(reg);
    Wire.write(val);
    return (Wire.endTransmission() == 0);
}

/**
 * Configure ES8311 DAC (0x18) for 16 kHz / 16-bit I2S Slave playback.
 */
static bool es8311InitCodec() {
    if (!i2cWriteReg(I2C_ADDR_ES8311, 0x00, 0x1F)) return false;
    vTaskDelay(pdMS_TO_TICKS(15));
    i2cWriteReg(I2C_ADDR_ES8311, 0x00, 0x80);
    i2cWriteReg(I2C_ADDR_ES8311, 0x44, 0x08);
    i2cWriteReg(I2C_ADDR_ES8311, 0x44, 0x08);
    i2cWriteReg(I2C_ADDR_ES8311, 0x01, 0x3F);
    i2cWriteReg(I2C_ADDR_ES8311, 0x02, 0x00);
    i2cWriteReg(I2C_ADDR_ES8311, 0x03, 0x10);
    i2cWriteReg(I2C_ADDR_ES8311, 0x04, 0x10);
    i2cWriteReg(I2C_ADDR_ES8311, 0x05, 0x00);
    i2cWriteReg(I2C_ADDR_ES8311, 0x06, 0x03);
    i2cWriteReg(I2C_ADDR_ES8311, 0x07, 0x00);
    i2cWriteReg(I2C_ADDR_ES8311, 0x08, 0xFF);
    i2cWriteReg(I2C_ADDR_ES8311, 0x09, 0x0C);
    i2cWriteReg(I2C_ADDR_ES8311, 0x0A, 0x0C);
    i2cWriteReg(I2C_ADDR_ES8311, 0x0D, 0x01);
    i2cWriteReg(I2C_ADDR_ES8311, 0x0E, 0x02);
    i2cWriteReg(I2C_ADDR_ES8311, 0x12, 0x00);
    i2cWriteReg(I2C_ADDR_ES8311, 0x13, 0x10);
    i2cWriteReg(I2C_ADDR_ES8311, 0x1C, 0x6A);
    i2cWriteReg(I2C_ADDR_ES8311, 0x31, 0x00);
    i2cWriteReg(I2C_ADDR_ES8311, 0x32, 0xBF);
    i2cWriteReg(I2C_ADDR_ES8311, 0x37, 0x08);
    return true;
}

/**
 * Configure ES7210 Dual-Mic ADC (0x40) for 16 kHz / 16-bit I2S capture (offline RMS reactivity).
 */
static bool es7210InitAdc() {
    if (!i2cWriteReg(I2C_ADDR_ES7210, 0x00, 0xFF)) return false; // Software reset
    vTaskDelay(pdMS_TO_TICKS(15));
    i2cWriteReg(I2C_ADDR_ES7210, 0x00, 0x32); // Release reset, clock on
    i2cWriteReg(I2C_ADDR_ES7210, 0x09, 0x30); // Time control 0
    i2cWriteReg(I2C_ADDR_ES7210, 0x0A, 0x30); // Time control 1
    i2cWriteReg(I2C_ADDR_ES7210, 0x23, 0x2A); // HPF enable
    i2cWriteReg(I2C_ADDR_ES7210, 0x22, 0x0A);
    i2cWriteReg(I2C_ADDR_ES7210, 0x21, 0x2A);
    i2cWriteReg(I2C_ADDR_ES7210, 0x20, 0x0A);
    i2cWriteReg(I2C_ADDR_ES7210, 0x08, 0x10); // Slave mode
    i2cWriteReg(I2C_ADDR_ES7210, 0x11, 0x60); // 16-bit Standard I2S
    i2cWriteReg(I2C_ADDR_ES7210, 0x12, 0x00); // Non-TDM stereo (Mic1 + Mic2)
    i2cWriteReg(I2C_ADDR_ES7210, 0x40, 0x42); // Analog power up
    i2cWriteReg(I2C_ADDR_ES7210, 0x07, 0x20); // ADC OSR = 64
    i2cWriteReg(I2C_ADDR_ES7210, 0x02, 0xC1); // MCLK div = 1, 256*Fs
    i2cWriteReg(I2C_ADDR_ES7210, 0x06, 0x00); // Power on digital
    i2cWriteReg(I2C_ADDR_ES7210, 0x4B, 0x0F); // Power up Mic1/Mic2 bias
    i2cWriteReg(I2C_ADDR_ES7210, 0x4C, 0x0F);
    i2cWriteReg(I2C_ADDR_ES7210, 0x43, 0x18); // Mic1 gain ~24dB
    i2cWriteReg(I2C_ADDR_ES7210, 0x44, 0x18); // Mic2 gain ~24dB
    i2cWriteReg(I2C_ADDR_ES7210, 0x47, 0x08); // Enable Mic1/Mic2 PGA
    i2cWriteReg(I2C_ADDR_ES7210, 0x48, 0x08);
    i2cWriteReg(I2C_ADDR_ES7210, 0x01, 0x00); // Enable all clocks
    i2cWriteReg(I2C_ADDR_ES7210, 0x00, 0x71); // Start state machine
    return true;
}

static void paSetEnabled(bool on) {
    if (on && !s_paAwake) {
        digitalWrite(AUDIO_PA_PIN, HIGH);
        vTaskDelay(pdMS_TO_TICKS(185)); // NS4150B charge-pump ramp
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

static bool tryPlaySdWav(SfxId sfx) {
    if (!s_sdAvailable) return false;
    const char *path = nullptr;
    switch (sfx) {
        case SFX_BOOT:       path = "/sounds/boot.wav";  break;
        case SFX_PET:        path = "/sounds/pet.wav";   break;
        case SFX_DIZZY:      path = "/sounds/dizzy.wav"; break;
        case SFX_SMUG:       path = "/sounds/smug.wav";  break;
        case SFX_BARK:       path = "/sounds/bark.wav";  break;
        case SFX_CLICK:      path = "/sounds/click.wav"; break;
        case SFX_POMO_DONE:  path = "/sounds/pomo.wav";  break;
        default: return false;
    }
    if (!SD_MMC.exists(path)) return false;

    File f = SD_MMC.open(path, FILE_READ);
    if (!f || f.size() <= 44) {
        if (f) f.close();
        return false;
    }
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
                playToneSweep(640.0f, 240.0f, 360, 16.0f, 55.0f, false);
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
            case SFX_KNOCK_PEEK:
                playToneSweep(240.0f, 195.0f, 130, 5.0f, 8.0f, true);
                break;
            case SFX_CLAP_GASP:
                playToneSweep(720.0f, 1240.0f, 70, 0, 0, false);
                break;
            case SFX_ROLL:
                playToneSweep(440.0f, 880.0f, 65, 18.0f, 30.0f, true);
                playToneSweep(660.0f, 1100.0f, 95, 12.0f, 20.0f, true);
                break;
            case SFX_POMO_DONE:
                playToneSweep(880.0f, 880.0f, 120, 0, 0, true);
                writeSilenceFrames(800);
                playToneSweep(1174.6f, 1174.6f, 220, 0, 0, true);
                break;
            case SFX_BUDDY_HI:
                playToneSweep(740.0f, 1046.5f, 80, 0, 0, true);
                playToneSweep(1046.5f, 1318.5f, 110, 0, 0, true);
                break;
            default:
                break;
        }
    }
    writeSilenceFrames(512);
    // Avoid self-hearing our own speaker chime for 350ms
    s_muteMicUntil = millis() + 350;
}

static void sampleMicRms(uint32_t nowMs) {
    if (!s_micOnline || !s_micEnabled || nowMs < s_muteMicUntil) {
        s_micRms *= 0.85f;
        s_grooveLevel *= 0.88f;
        return;
    }

    int16_t rxBuf[kChunkFrames * 2];
    size_t got = s_i2s.readBytes(reinterpret_cast<char *>(rxBuf), sizeof(rxBuf));
    size_t samples = got / sizeof(int16_t);
    if (samples < 32) return;

    // Remove DC offset and compute normalized RMS across dual mics
    int64_t sum = 0;
    for (size_t i = 0; i < samples; ++i) sum += rxBuf[i];
    float mean = static_cast<float>(sum) / static_cast<float>(samples);

    double sqSum = 0.0;
    for (size_t i = 0; i < samples; ++i) {
        float d = static_cast<float>(rxBuf[i]) - mean;
        sqSum += d * d;
    }
    float rms = sqrtf(static_cast<float>(sqSum / static_cast<double>(samples))) / 12000.0f;
    rms = constrain(rms, 0.0f, 1.0f);

    // Sensitivity multiplier: Low=0.65x, Med=1.0x, High=1.65x
    float sensScale = (s_micSens == MIC_LOW) ? 0.65f : ((s_micSens == MIC_HIGH) ? 1.65f : 1.0f);
    float scaledRms = constrain(rms * sensScale, 0.0f, 1.0f);

    s_micRms = s_micRms * 0.55f + scaledRms * 0.45f;
    s_slowEnv = s_slowEnv * 0.94f + scaledRms * 0.06f;

    // Sustained music / voice groove envelope
    float grooveTarget = (scaledRms > 0.07f) ? constrain((scaledRms - 0.05f) * 2.2f, 0.0f, 1.0f) : 0.0f;
    s_grooveLevel = s_grooveLevel * 0.72f + grooveTarget * 0.28f;

    // Sharp clap impulse detection (sudden spike over ambient floor)
    float clapThresh = (s_micSens == MIC_LOW) ? 0.36f : ((s_micSens == MIC_HIGH) ? 0.16f : 0.25f);
    if (scaledRms > clapThresh && scaledRms > (s_slowEnv * 2.4f + 0.06f) && (nowMs - s_lastClapMs) > 750) {
        s_clapPending = true;
        s_lastClapMs = nowMs;
    }
}

static void audioTask(void *arg) {
    SfxId sfx = SFX_NONE;
    uint32_t lastPlayedMs = 0;

    for (;;) {
        if (xQueueReceive(s_sfxQueue, &sfx, pdMS_TO_TICKS(28)) == pdTRUE) {
            renderSfx(sfx);
            lastPlayedMs = millis();
        } else {
            uint32_t now = millis();
            if (s_paAwake && (now - lastPlayedMs) > 2200) {
                paSetEnabled(false);
            }
            sampleMicRms(now);
        }
    }
}

bool audioInit(bool enabled, uint8_t volumePercent, bool micEnabled, MicSensitivity micSens, bool sdAvailable) {
    s_sfxEnabled  = enabled;
    s_volume      = constrain(volumePercent, 0, 100);
    s_micEnabled  = micEnabled;
    s_micSens     = static_cast<uint8_t>(micSens);
    s_sdAvailable = sdAvailable;

    pinMode(AUDIO_PA_PIN, OUTPUT);
    digitalWrite(AUDIO_PA_PIN, LOW);
    s_paAwake = false;

    // Start I2S full-duplex Master FIRST so both ES8311 & ES7210 receive 4.096 MHz MCLK
    s_i2s.setPins(I2S_BCLK_PIN, I2S_WS_PIN, I2S_DOUT_PIN, I2S_DIN_PIN, I2S_MCLK_PIN);
    if (!s_i2s.begin(I2S_MODE_STD, kSampleRate, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO, I2S_STD_SLOT_BOTH)) {
        Serial.println("[AUDIO] I2S master init failed");
        return false;
    }
    s_i2s.setTimeout(18);
    delay(55);

    bool dacOk = es8311InitCodec();
    s_micOnline = es7210InitAdc();
    Serial.printf("[AUDIO] ES8311 DAC: %s | ES7210 Dual-Mic ADC: %s\n",
                  dacOk ? "OK" : "OFFLINE", s_micOnline ? "OK" : "OFFLINE");

    s_sfxQueue = xQueueCreate(8, sizeof(SfxId));
    xTaskCreatePinnedToCore(audioTask, "eyes_audio", 4096, nullptr, 1, nullptr, 0);
    s_audioReady = dacOk;
    return dacOk;
}

void audioSetConfig(bool enabled, uint8_t volumePercent) {
    s_sfxEnabled = enabled;
    s_volume     = constrain(volumePercent, 0, 100);
    if (!enabled) paSetEnabled(false);
}

void audioSetMicConfig(bool micEnabled, MicSensitivity micSens) {
    s_micEnabled = micEnabled;
    s_micSens    = static_cast<uint8_t>(micSens);
}

void audioPlay(SfxId sfx) {
    if (!s_audioReady || !s_sfxQueue || !s_sfxEnabled || sfx == SFX_NONE) return;
    xQueueSend(s_sfxQueue, &sfx, 0);
}

bool  audioIsReady()        { return s_audioReady; }
bool  audioMicOnline()      { return s_micOnline; }
float audioGetMicRms()      { return s_micRms; }
float audioGetGrooveLevel() { return s_grooveLevel; }

bool audioConsumeClap() {
    if (s_clapPending) {
        s_clapPending = false;
        return true;
    }
    return false;
}
