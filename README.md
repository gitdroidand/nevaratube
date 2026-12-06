# NevaraTube 1.0.0

A modern media download manager for YouTube (and anything else yt-dlp supports).
C++23 core, Qt 6 / QML interface with its own day/night design system, native platform layer.

## Features
- Paste a link: live preview (title, duration, thumbnail), then pick Video (Best / 1080p / 720p / 480p) or Audio (MP3 / M4A)
- Download queue with adjustable parallelism (1-6), live progress, speed, ETA, cancel, retry (resumes), clear finished
- Per-task scratch folders: parallel jobs never collide, existing files are never overwritten or deleted
- Day / Night / Auto theme with animated transitions, animated icons, responsive layout
  (phone: bottom navigation; tablet: rail; desktop: side-by-side workspace), touch-sized controls on mobile
- First-run legal notice (Persian + English)

## Requirements (runtime)
- `yt-dlp` and `ffmpeg` on PATH (Windows build: place `yt-dlp.exe` and `ffmpeg.exe` next to `nevatube.exe`; the CI bundle includes them). Android bundles its own.

## Build
```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release   # Qt 6.4+, C++23 compiler (GCC 13 / Clang 17 / MinGW 13)
cmake --build build
ctest --test-dir build --output-on-failure
```
Tests: `core` (Qt-free unit tests), `ui` (loads the real QML, drives it, fails on any QML warning, writes screenshots when `NT_SHOTS=dir`),
`e2e_real_tools` (real yt-dlp/ffmpeg; set `NT_REAL_URL` to a direct media URL).
Use `QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software` on machines without a display.

## Layout
```
src/core                 pure C++23: queue, yt-dlp argument/parse logic, extractor interface (no Qt, no OS code)
src/platform/api         IProcess, IPaths, IPlatformServices
src/platform/impl/<os>   linux (posix_spawn), windows (CreateProcessW), android (JNI -> Kotlin)
src/app                  Qt bridge: AppController + DownloadModel
qml/                     design system (Theme, Icons, Nv* components) and screens
android/                 Kotlin layer, manifest (see android/README.md)
packaging/               icons, desktop entry, bundle scripts;  .github/workflows/build.yml = CI for Linux, Windows (MinGW), Android
```
The platform is selected in CMake, never with `#ifdef` in core or app code.

## Legal
NevaraTube is only a tool. You are responsible for having the right to download what you download and for following the terms of the sites you use.
