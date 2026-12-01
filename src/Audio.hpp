#pragma once
#include <array>
#include <atomic>
#include <string>
#include <mutex>
#include <thread>
#include <vector>

struct AudioDeviceInfo
{
    std::wstring id;   // Internal Windows endpoint ID
    std::wstring name; // Human-readable name (e.g., "Speakers (Bluetooth)")
};

class AudioCapture
{
public:
    static constexpr size_t NUM_BARS = 32;
    static constexpr size_t FFT_SIZE = 1024;
    static constexpr size_t WAVEFORM_SIZE = 512;

    AudioCapture() = default;
    ~AudioCapture();

    // Queries Windows for all active playback (render) devices
    static std::vector<AudioDeviceInfo> GetPlaybackDevices();

    // Launches the background WASAPI capture thread
    // Starts capture on a specific device ID (empty string = Windows default)
    void Start(const std::wstring& deviceId = L"");

    // Stops the thread cleanly on exit
    void Stop();

    // Computes and returns 32 normalized bar heights (0.0f to 1.0f)
    std::array<float, NUM_BARS> GetSpectrumBars();
    std::array<float, WAVEFORM_SIZE> GetWaveform();

private:
    void CaptureLoop();

    std::wstring m_deviceId;
    std::thread m_thread;
    std::atomic<bool> m_running{false};

    std::mutex m_mutex;
    std::array<float, FFT_SIZE> m_samples{};
    size_t m_writePos = 0;

    std::array<float, NUM_BARS> m_smoothedBars{};
};