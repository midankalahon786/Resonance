#pragma once

#include <filesystem>
#include <string>
#include "core/Types.hpp"

struct AppConfig {
    VisualMode mode = VisualMode::CircularRadial;
    NCSTheme ncsTheme = NCSTheme::YellowGreen;
    bool isOverlay = false;
    bool isClickThrough = false;
    int left = 160;
    int top = 120;
    int width = 800;
    int height = 450;
    std::wstring deviceId;

    static std::filesystem::path GetConfigPath();
    static AppConfig Load();
    void Save() const;
};