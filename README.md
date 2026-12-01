# Resonance

A lightweight, zero-dependency Windows desktop audio visualizer built from scratch in C++20 using **Win32**, **WASAPI Loopback**, **Direct2D**, and **DWM**.

## Features

- **Live System Audio Capture:** Captures both 32-bit float and 16-bit PCM (Bluetooth) playback streams via WASAPI Loopback with runtime playback device switching.
- **3 Hardware-Accelerated Visual Modes:**
  - **Circular Radial Ring:** Bass-reactive pulsing inner ring with rounded frequency rays and floating peak dots.
  - **Spectrum Bars:** 32-band logarithmic Radix-2 FFT spectrum with vertical color gradients and gravity-driven peak-hold caps.
  - **Oscilloscope Waveform:** Rising-edge zero-crossing stabilized time-domain waveform.
- **Transparent Desktop Overlay & System Tray:** True per-pixel DWM alpha transparency, drag-to-reposition, click-through pass-through mode, and full system tray controls.

### Visual Modes & Controls

| Key / Action | Behavior |
| :--- | :--- |
| **`Space`** | Cycle visual modes (**Circular Radial Ring** → **NCS 3D Sphere** → **32-Band Spectrum Bars** → **Oscilloscope Waveform**) |
| **`G`** | Cycle **NCS 3D Sphere** genre color presets (**Yellow-Green**, **Electric Cyan**, **Crimson Red**, **Royal Purple**) |
| **`T`** | Toggle borderless **Transparent Desktop Overlay** mode (drag anywhere to move) |
| **`C`** | Toggle **Click-Through** mode (passes mouse clicks to windows underneath) |
| **`Esc`** | Exit overlay mode back to the standard framed window |
| **Tray Icon** | Left- or right-click the **Resonance** icon in the system tray to switch audio devices, modes, or exit |
