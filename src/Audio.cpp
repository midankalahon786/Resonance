#include "Audio.hpp"

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <initguid.h>
#include <mmdeviceapi.h>
#include <Audioclient.h>
#include <ksmedia.h>
#include <functiondiscoverykeys_devpkey.h>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <vector>

namespace
{
    constexpr float PI = 3.14159265358979323846f;

    // Standard iterative Radix-2 FFT (turns time samples into frequency magnitudes)
    void ComputeFFT(std::vector<std::complex<float>> &data)
    {
        const size_t n = data.size();

        // Bit-reversal permutation
        for (size_t i = 1, j = 0; i < n; ++i)
        {
            size_t bit = n >> 1;
            for (; j & bit; bit >>= 1)
                j ^= bit;
            if (i < j)
                std::swap(data[j], data[j]);
        }

        // Butterfly updates
        for (size_t len = 2; len <= n; len <<= 1)
        {
            float angle = -2.0f * PI / static_cast<float>(len);
            std::complex<float> wlen(std::cos(angle), std::sin(angle));
            for (size_t i = 0; i < n; i += len)
            {
                std::complex<float> w(1.0f, 0.0f);
                for (size_t j = 0; j < len / 2; ++j)
                {
                    std::complex<float> u = data[i + j];
                    std::complex<float> v = data[i + j + len / 2] * w;
                    data[i + j] = u + v;
                    data[i + j + len / 2] = u - v;
                    w *= wlen;
                }
            }
        }
    }
}

AudioCapture::~AudioCapture()
{
    Stop();
}
std::vector<AudioDeviceInfo> AudioCapture::GetPlaybackDevices() {
    std::vector<AudioDeviceInfo> devices;

    HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    bool shouldUninit = SUCCEEDED(hr);

    IMMDeviceEnumerator* enumerator = nullptr;
    IMMDeviceCollection* collection = nullptr;

    if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                                   __uuidof(IMMDeviceEnumerator), (void**)&enumerator))) {
        if (SUCCEEDED(enumerator->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &collection))) {
            UINT count = 0;
            collection->GetCount(&count);

            for (UINT i = 0; i < count; ++i) {
                IMMDevice* device = nullptr;
                if (SUCCEEDED(collection->Item(i, &device))) {
                    LPWSTR rawId = nullptr;
                    IPropertyStore* props = nullptr;

                    if (SUCCEEDED(device->GetId(&rawId)) &&
                        SUCCEEDED(device->OpenPropertyStore(STGM_READ, &props))) {
                        PROPVARIANT varName;
                        PropVariantInit(&varName);

                        if (SUCCEEDED(props->GetValue(PKEY_Device_FriendlyName, &varName)) &&
                            varName.vt == VT_LPWSTR && varName.pwszVal) {
                            devices.push_back({rawId, varName.pwszVal});
                        }
                        PropVariantClear(&varName);
                    }

                    if (props) props->Release();
                    if (rawId) CoTaskMemFree(rawId);
                    device->Release();
                }
            }
            collection->Release();
        }
        enumerator->Release();
    }

    if (shouldUninit) CoUninitialize();
    return devices;
}


void AudioCapture::Start(const std::wstring& deviceId) {
    // Stop any existing capture thread before switching devices
    Stop();

    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_samples.fill(0.0f);
        m_writePos = 0;
    }
    m_smoothedBars.fill(0.0f);
    m_deviceId = deviceId;

    m_running = true;
    m_thread = std::thread(&AudioCapture::CaptureLoop, this);
}

void AudioCapture::Stop()
{
    m_running = false;
    if (m_thread.joinable())
    {
        m_thread.join();
    }
}

void AudioCapture::CaptureLoop()
{
    // Every thread that uses Windows COM/WASAPI must initialize COM first
    if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED)))
    {
        return;
    }

    IMMDeviceEnumerator *enumerator = nullptr;
    IMMDevice *device = nullptr;
    IAudioClient *audioClient = nullptr;
    IAudioCaptureClient *captureClient = nullptr;
    WAVEFORMATEX *format = nullptr;

    // Use a single do-while(false) block so 'break' cleanly jumps to cleanup on any error
    do
    {
        // 1. Create device enumerator
        if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void **)&enumerator)))
            break;

        // Open the explicitly selected device ID, or fall back to Windows default
        HRESULT hrDevice = m_deviceId.empty()
            ? enumerator->GetDefaultAudioEndpoint(eRender, eMultimedia, &device)
            : enumerator->GetDevice(m_deviceId.c_str(), &device);

        if (FAILED(hrDevice) || !device) break;

        // 3. Activate audio client and inspect Windows' audio format (sample rate & channels)
        if (FAILED(device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void **)&audioClient)))
            break;
        if (FAILED(audioClient->GetMixFormat(&format)))
            break;

        // 4. Initialize in LOOPBACK mode with a 20ms buffer (200,000* 100ns)
        if (FAILED(audioClient->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK, 200000, 0, format, nullptr)))
            break;

        // 5. Get the capture service and start recording
        if (FAILED(audioClient->GetService(__uuidof(IAudioCaptureClient), (void **)&captureClient)))
            break;
        if (FAILED(audioClient->Start()))
            break;

        const WORD channels = format->nChannels;
        const WORD bitsPerSample = format->wBitsPerSample;

        // Detect whether Windows is sending 32-bit floats or 16-bit integers (common on Bluetooth)
        bool isFloat = (format->wFormatTag == WAVE_FORMAT_IEEE_FLOAT);
        if (format->wFormatTag == WAVE_FORMAT_EXTENSIBLE && format->cbSize >= 22)
        {
            auto *ext = reinterpret_cast<const WAVEFORMATEXTENSIBLE *>(format);
            isFloat = IsEqualGUID(ext->SubFormat, KSDATAFORMAT_SUBTYPE_IEEE_FLOAT);
        }

        while (m_running)
        {
            UINT32 packetLength = 0;
            if (FAILED(captureClient->GetNextPacketSize(&packetLength)))
                break;

            while (packetLength != 0 && m_running)
            {
                BYTE *data = nullptr;
                UINT32 numFrames = 0;
                DWORD flags = 0;

                if (FAILED(captureClient->GetBuffer(&data, &numFrames, &flags, nullptr, nullptr)))
                    break;
                {

                    std::lock_guard<std::mutex> lock(m_mutex);
                    if (flags & AUDCLNT_BUFFERFLAGS_SILENT)
                    {
                        // Windows sets SILENT when nothing is playing; push zeros
                        for (UINT32 i = 0; i < numFrames; i++)
                        {
                            m_samples[m_writePos] = 0.0f;
                            m_writePos = (m_writePos + 1) % FFT_SIZE;
                        }
                    }
                    else if (isFloat && bitsPerSample == 32)
                    {
                        const float *floats = reinterpret_cast<const float *>(data);
                        for (UINT32 i = 0; i < numFrames; ++i)
                        {
                            float mono = 0.0f;
                            for (WORD c = 0; c < channels; ++c)
                            {
                                mono += floats[i * channels + c];
                            }
                            m_samples[m_writePos] = mono / static_cast<float>(channels);
                            m_writePos = (m_writePos + 1) % FFT_SIZE;
                        }
                    }
                    else if (bitsPerSample == 16)
                    {
                        // Convert 16-bit integer samples (-32768..32767) to -1.0..1.0 float
                        const int16_t *ints = reinterpret_cast<const int16_t *>(data);
                        for (UINT32 i = 0; i < numFrames; ++i)
                        {
                            float mono = 0.0f;
                            for (WORD c = 0; c < channels; ++c)
                            {
                                mono += static_cast<float>(ints[i * channels + c]) / 32768.0f;
                            }
                            m_samples[m_writePos] = mono / static_cast<float>(channels);
                            m_writePos = (m_writePos + 1) % FFT_SIZE;
                        }
                    }
                }
                captureClient->ReleaseBuffer(numFrames);
                captureClient->GetNextPacketSize(&packetLength);
            }
            Sleep(5); // Wait 5ms so this thread doesn't burn 100% CPU
        }
        audioClient->Stop();
    } while (false);

    // Release all COM resources in reverse order
    if (format)
        CoTaskMemFree(format);

    if (captureClient)
        captureClient->Release();

    if (audioClient)
        audioClient->Release();

    if (device)
        device->Release();

    if (enumerator)
        enumerator->Release();

    CoUninitialize();
}

std::array<float, AudioCapture::NUM_BARS> AudioCapture::GetSpectrumBars()
{
    std::vector<std::complex<float>> fftData(FFT_SIZE);

    // 1. Copy latest samples in chronological order and apply Hann window
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        for (size_t i = 0; i < FFT_SIZE; ++i)
        {
            size_t index = (m_writePos + i) % FFT_SIZE;
            float window = 0.5f * (1.0f - std::cos(2.0f * PI * static_cast<float>(i) / (FFT_SIZE - 1)));
            fftData[i] = std::complex<float>(m_samples[index] * window, 0.0f);
        }
    }

    // 2. Run FFT
    ComputeFFT(fftData);

    // 3. Group the lower half of the spectrum into 32 bars (using logarthimic spacing for natural bass/treble balance)
    const size_t usableBins = FFT_SIZE / 2;
    for (size_t b = 0; b < NUM_BARS; ++b)
    {
        float t0 = static_cast<float>(b) / NUM_BARS;
        float t1 = static_cast<float>(b + 1) / NUM_BARS;

        // Exponential curve maps low bars to narrow bass bins and high bars to wide treble bins
        size_t startBin = static_cast<size_t>(std::pow(usableBins, t0));
        size_t endBin = std::max(startBin + 1, static_cast<size_t>(std::pow(usableBins, t1)));
        endBin = std::min(endBin, usableBins);

        float peakMag = 0.0f;
        for (size_t k = startBin; k < endBin; ++k)
        {
            float mag = std::abs(fftData[k] / static_cast<float>(FFT_SIZE));
            peakMag = std::max(peakMag, mag);
        }

        // Convert amplitude to decibels (-85 dB = 0.0, 0 dB = 1.0)
        float db = 20.0f * std::log10(peakMag * (0.65f + t0 * 0.55f) + 1e-7f);
        float target = std::isfinite(db) ? std::clamp((db + 85.0f) / 85.0f, 0.0f, 1.0f) : 0.0f;

        m_smoothedBars[b] = m_smoothedBars[b] * 0.75f + target * 0.25f;
    }
    return m_smoothedBars;
}
std::array<float, AudioCapture::WAVEFORM_SIZE> AudioCapture::GetWaveform() {
    std::array<float, FFT_SIZE> ordered{};

    // 1. Copy samples in chronological order (oldest -> newest)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        for (size_t i = 0; i < FFT_SIZE; ++i) {
            ordered[i] = m_samples[(m_writePos + i) % FFT_SIZE];
        }
    }

    // 2. Find a rising-edge zero-crossing in the first half to stabilize the wave
    size_t triggerIndex = 0;
    const size_t searchLimit = FFT_SIZE - WAVEFORM_SIZE;
    for (size_t i = 1; i < searchLimit; ++i) {
        if (ordered[i - 1] <= 0.0f && ordered[i] > 0.0f) {
            triggerIndex = i;
            break;
        }
    }

    // 3. Copy 512 samples starting from the trigger point
    std::array<float, WAVEFORM_SIZE> wave{};
    for (size_t i = 0; i < WAVEFORM_SIZE; ++i) {
        wave[i] = ordered[triggerIndex + i];
    }

    return wave;
}
