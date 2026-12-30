#pragma once
#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include "settings.h"
#include "hardware_hal.h"
#include "eye_engine.h"

enum MenuPage : uint8_t {
    MENU_CLOSED     = 0,
    MENU_MAIN       = 1,
    MENU_EMOTIONS   = 2,
    MENU_COLORS     = 3,
    MENU_AUDIO_DISP = 4,
    MENU_DEBUG      = 5,
};

struct MenuState {
    MenuPage page = MENU_CLOSED;
    uint32_t lastActivityMs = 0;
};

bool menuIsOpen(const MenuState &m);
void menuOpen(MenuState &m, uint32_t nowMs);
void menuClose(MenuState &m);

// Returns true if settings changed (caller should persist NVS & update brightness/audio)
bool menuHandleInput(MenuState &m, AppSettings &cfg, EyeEngineState &eye, const HardwareState &hw, uint32_t nowMs);

void menuRender(Arduino_GFX *canvas, const MenuState &m, const AppSettings &cfg, const HardwareState &hw, float fps);
