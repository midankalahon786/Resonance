#pragma once
#include <array>
#include <span>

enum class VisualMode
{
    SpectrumBars,
    Oscilloscope,
    CircularRadial,
    NCSCircle
};

enum class NCSTheme
{
    YellowGreen,  // House / Electro
    ElectricCyan, // Melodic / Future Bass
    CrimsonRed,   // Drumstep / DnB
    RoyalPurple   // Dubstep / Trap
};

struct AudioFrameData
{
    std::span<const float, 32> spectrum;
    std::span<const float, 512> waveform;
};