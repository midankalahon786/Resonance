# Simple Audio Visualizer

A lightweight, native Windows desktop audio visualizer built from scratch in C++20 using **Win32**, **WASAPI Loopback**, **Direct2D**, and **DWM**.

## Features

- **Live System Audio Capture:** Captures 32-bit float and 16-bit PCM (Bluetooth) playback streams via WASAPI Loopback with runtime device switching.
- **3 Visual Modes (`Space`):**
  - **Circular Radial Ring:** Bass-reactive pulsing core with rounded frequency rays and peak dots.
  - **Spectrum Bars:** 32-band logarithmic FFT spectrum with linear color gradients and gravity-driven peak-hold caps.
  - **Oscilloscope Waveform:** Rising-edge zero-crossing stabilized time-domain waveform.
- **Desktop Overlay & System Tray (`T` / `C`):** Borderless per-pixel DWM alpha transparency, drag-to-move, click-through pass-through mode, and system tray controls.