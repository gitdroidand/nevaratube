# NevaraTube for Android (Qt 6 UI + Kotlin platform layer)

Android CI builds a **32-bit ARM APK (armeabi-v7a)** using Qt 6.7.3, JDK 17, Android SDK 34 and NDK 26.1.10909125.

## Architecture

```
Qt Quick UI (shared QML) -> AppController (C++) -> Core (C++23)
                                                   -> IProcess / IPlatformServices (JNI)
                                                        -> Kotlin Engine (yt-dlp + FFmpeg)
                                                        -> Kotlin Bridge / DownloadService
```

- `Engine.kt` runs yt-dlp through `youtubedl-android`, which bundles Python and yt-dlp; the FFmpeg AAR provides FFmpeg for post-processing.
- `Bridge.kt` handles All files access and foreground-service control.
- `DownloadService.kt` keeps downloads active in the foreground and holds a bounded wake lock.
- `NevaraActivity.kt` initializes the JNI bridge and the embedded download engine.
- Kotlin sources live in `android/kotlin`; the custom Gradle template explicitly adds that directory to the Kotlin/Java source set.

## Build locally

Requirements:
- Qt 6.7.3 for Android (**android_armv7**) and matching host Qt tools
- Android SDK platform 34 and build-tools 34.0.0
- Android NDK 26.1.10909125
- JDK 17

Configure with the Android Qt toolchain (not the host Qt toolchain):

```bash
cmake -S . -B build-android-arm32 -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$QT_ANDROID/lib/cmake/Qt6/qt.toolchain.cmake" \
  -DQT_HOST_PATH="$QT_HOST" \
  -DANDROID_SDK_ROOT="$ANDROID_SDK_ROOT" \
  -DANDROID_NDK_ROOT="$ANDROID_NDK_ROOT" \
  -DANDROID_ABI=armeabi-v7a \
  -DANDROID_PLATFORM=android-24 \
  -DNT_BUILD_TESTS=OFF \
  -DCMAKE_BUILD_TYPE=Release

cmake --build build-android-arm32 --target apk
```

The APK is generated under `build-android-arm32` (normally in the Qt Android packaging output directory). CI uploads it as the `nevatube-android-armeabi-v7a` artifact.

## Runtime permissions

The app requests All files access on Android 11+ to save files under `Download/Nevara`, and requests notification permission on Android 13+. Android scoped-storage rules and Google Play's policy for `MANAGE_EXTERNAL_STORAGE` still apply.

## Dependencies

- [youtubedl-android](https://github.com/yausername/youtubedl-android) 0.17.2 (library + FFmpeg)
- AndroidX Core KTX 1.13.1
