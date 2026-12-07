# NevaraTube

A cross-platform media download manager built with **C++23**, **Qt 6**, and **Qt Quick/QML**. NevaraTube combines a shared download core with platform-specific process and system integrations, wrapped in a custom responsive interface.

> NevaraTube is a client application for media tools such as yt-dlp and FFmpeg. Website compatibility depends on those upstream tools and the policies and technical restrictions of each service.

## Features

- **Link preview** — paste a URL and fetch its title, duration, and thumbnail when available.
- **Video and audio formats** — choose best available video, capped video resolutions, MP3, or M4A.
- **Download queue** — live progress, speed, ETA, adjustable parallel downloads, cancellation, retry, and finished-task management.
- **Safe per-task work directories** — concurrent tasks use separate temporary directories; completed outputs are moved to the selected download folder.
- **Responsive interface** — custom Qt Quick components, animated day/night/automatic themes, touch-sized controls, and layouts adapted for phones, tablets, and desktops.
- **Android integration** — Kotlin bridge for the embedded download engine, storage access, and foreground download service.
- **Automated tests** — Qt-free core tests, a real-QML UI test, and an optional integration test with real yt-dlp/FFmpeg binaries.

## Technology

| Area | Implementation |
|---|---|
| Application core | C++23 |
| UI | Qt 6 Quick / QML |
| QML ↔ C++ bridge | Qt QObject, properties, signals, and invokable methods |
| Desktop process execution | Platform-specific C++ process implementations |
| Android integration | JNI + Kotlin |
| Media extraction | yt-dlp |
| Media processing | FFmpeg |
| Build system | CMake |
| Tests | CTest |

## Architecture

The project separates application logic from operating-system details:

```text
qml/                         Qt Quick interface
  └── AppController          QML-facing application API
        ├── DownloadModel    UI representation of download tasks
        └── DownloadQueue   scheduling, concurrency, cancellation
              └── IExtractor
                    └── YtDlpExtractor
                          └── IProcess
                                └── platform implementation

src/
├── core/                    Qt-free C++23 download logic and abstractions
├── platform/
│   ├── api/                 IProcess, IPaths, IPlatformServices
│   └── impl/                Android, Windows, and Linux implementations
└── app/                     Qt bridge: AppController and DownloadModel

android/                     Kotlin/JNI integration and Android manifest
qml/                         Shared UI, components, theme, and screens
tests/                       Core, UI, and optional real-tools integration tests
packaging/                   Desktop bundle scripts and application assets
```

### Core design

- `IExtractor` defines the contract for metadata lookup and downloads. The queue does not depend directly on yt-dlp.
- `YtDlpExtractor` implements that contract using the process abstraction and parses yt-dlp output.
- `DownloadQueue` owns task scheduling, worker concurrency, progress publication, and cancellation.
- `IProcess`, `IPaths`, and `IPlatformServices` isolate process execution, filesystem paths, and operating-system services.
- Platform implementations are selected by CMake. The shared core does not contain operating-system-specific code.
- `AppController` exposes application operations and state to QML; `DownloadModel` presents task state to the interface.

This structure allows the UI, queue, and platform integrations to evolve independently. New extraction backends can be introduced behind `IExtractor` without rewriting the queue.

## Platform support

| Platform | UI | Media tools | Notes |
|---|---|---|---|
| Windows | Qt Quick / QML | yt-dlp and FFmpeg bundled by the Windows packaging script | MinGW build |
| Linux | Qt Quick / QML | Install yt-dlp and FFmpeg separately | Relocatable Qt bundle |
| Android | Shared Qt Quick / QML + Kotlin integration | Android `youtubedl-android` integration | See [Android build notes](android/README.md) |

Android packaging and runtime requirements are documented separately because the Android build uses Qt's Android toolchain, Gradle dependencies, JNI, and Kotlin sources.

## Requirements

### Desktop development

- CMake 3.25+
- Ninja (recommended)
- Qt 6.4+ with Core, Gui, Qml, Quick, QuickControls2, and Concurrent
- C++23 compiler (GCC 13+, Clang 17+, or MinGW 13+)
- yt-dlp and FFmpeg available on `PATH` for real downloads

### Runtime tools

- **Windows:** the release bundle script places `yt-dlp.exe` and `ffmpeg.exe` next to `nevatube.exe`.
- **Linux:** install `yt-dlp` and `ffmpeg` using your distribution's package manager or another trusted installation method.
- **Android:** the Android integration uses the dependencies and initialization described in [android/README.md](android/README.md).

## Build (desktop)

Configure and build:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Run the test suite:

```bash
ctest --test-dir build --output-on-failure
```

If no display server is available, run the Qt Quick UI test using the offscreen platform:

```bash
QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software ctest --test-dir build --output-on-failure
```

On Windows PowerShell, set the equivalent environment variables before running CTest:

```powershell
$env:QT_QPA_PLATFORM = "offscreen"
$env:QT_QUICK_BACKEND = "software"
ctest --test-dir build --output-on-failure
```

## Tests

NevaraTube includes three CTest targets:

| Test target | What it checks |
|---|---|
| `core` | Qt-free unit tests for parsing, argument construction, extractor behavior, and download queue behavior using fakes |
| `ui` | Loads the actual `Main.qml` with the real `AppController` and fake media/process dependencies; drives UI flows and fails on QML warnings |
| `e2e_real_tools` | Optional integration test using the real platform process layer, yt-dlp, and FFmpeg |

### UI test screenshots

The UI test can save screenshots after the interface has settled:

Linux/macOS shell:

```bash
NT_SHOTS=artifacts/ui QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software ./build/ui_test
```

PowerShell:

```powershell
$env:NT_SHOTS = "artifacts/ui"
$env:QT_QPA_PLATFORM = "offscreen"
$env:QT_QUICK_BACKEND = "software"
.uild\ui_test.exe
```

To exercise the mobile layout in the desktop UI test, set `NT_FAKE_MOBILE=1`:

```bash
NT_FAKE_MOBILE=1 QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software ./build/ui_test
```

The UI test runs with fake extraction and process implementations. It validates QML loading, controller/UI behavior, and selected interaction flows; it does **not** emulate Android's real keyboard, clipboard, permissions, or foreground-service behavior.

### Real-tools integration test

Set `NT_REAL_URL` to a direct media URL accessible to yt-dlp, then run:

```bash
NT_REAL_URL="https://example.com/media" ctest --test-dir build -R e2e_real_tools --output-on-failure
```

Without `NT_REAL_URL`, this test is skipped successfully. A real network test depends on external service availability and may be affected by upstream changes.

## Packaging

- Windows: `packaging/bundle-windows.ps1`
- Linux: `packaging/bundle-linux.sh`
- Android: follow [android/README.md](android/README.md)

CI configuration: [`.github/workflows/build.yml`](.github/workflows/build.yml).

## Legal

NevaraTube is a tool. You are responsible for ensuring that you have the rights and permissions required to download or process media, and for complying with the terms and applicable laws governing the services you use.

## License

NevaraTube is distributed under the [MIT License](LICENSE).
