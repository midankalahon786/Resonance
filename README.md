# Resonance

A lightweight, zero-dependency Windows desktop audio visualizer built from scratch in C++20 using **Win32**, **WASAPI Loopback**, **Direct2D**, and **DWM**.

## Features

- **Live System Audio Capture:** Captures both 32-bit float and 16-bit PCM (Bluetooth) playback streams via WASAPI Loopback with runtime playback device switching.
- **3 Hardware-Accelerated Visual Modes:**
  - **Circular Radial Ring:** Bass-reactive pulsing inner ring with rounded frequency rays and floating peak dots.
  - **Spectrum Bars:** 32-band logarithmic Radix-2 FFT spectrum with vertical color gradients and gravity-driven peak-hold caps.
  - **Oscilloscope Waveform:** Rising-edge zero-crossing stabilized time-domain waveform.
- **Transparent Desktop Overlay & System Tray:** True per-pixel DWM alpha transparency, drag-to-reposition, click-through pass-through mode, and full system tray controls.

## Controls

| Shortcut / Action | Behavior |
| :--- | :--- |
| `Space` | Cycle visual modes (Radial Ring → Spectrum Bars → Oscilloscope) |
| `T` | Toggle borderless Transparent Desktop Overlay mode (`Esc` exits) |
| `C` | Toggle Click-Through mode (mouse clicks pass through to windows below) |
| **Click & Drag** | Reposition the visualizer anywhere on screen while in Overlay mode |
| **System Tray Icon** | Switch audio playback devices, visual modes, or exit while borderless |
