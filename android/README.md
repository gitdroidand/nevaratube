# NevaraTube for Android (Qt 6 UI + thin Kotlin layer)

Status: **written but not built in the project's test environment** (no Android SDK/NDK/Qt-for-Android there).
The C++ JNI code is syntax-checked; the Kotlin sources are not compiled. Expect small fixes on first build.

## Architecture
```
Qt Quick UI (shared QML)  ->  AppController (C++)  ->  Core (C++23)
                                                     \->  IProcess / IPlatformServices (platform/impl/android, JNI)
                                                              \->  Kotlin: Engine (yt-dlp + ffmpeg), Bridge (permissions, service)
```
- `Engine.kt`: runs yt-dlp through [youtubedl-android](https://github.com/yausername/youtubedl-android) (embedded Python, yt-dlp, ffmpeg) and streams each output line to C++.
- `Bridge.kt`: *All files access* (MANAGE_EXTERNAL_STORAGE) check/request, foreground-service control.
- `DownloadService.kt`: foreground service (type `dataSync`) + notification + wake lock while downloading.
- `NevaraActivity.kt`: extends `QtActivity`, initialises the engine and asks for notification permission.
- Files are saved to `/storage/emulated/0/Download/Nevara` (needs *All files access*; the app opens the system settings page for it).

## Build
Requirements: Qt 6.5+ for Android (arm64-v8a), Android SDK 34, NDK r26+, JDK 17.

1. Qt Creator: open `CMakeLists.txt`, pick the *Android Qt 6.x Clang arm64-v8a* kit, build.
   CLI: `cmake -S . -B build-android -DCMAKE_TOOLCHAIN_FILE=$QT_ANDROID/lib/cmake/Qt6/qt.toolchain.cmake -DQT_HOST_PATH=$QT_HOST -DANDROID_SDK_ROOT=$ANDROID_SDK -DANDROID_NDK_ROOT=$ANDROID_NDK -DNT_BUILD_TESTS=OFF && cmake --build build-android --target apk`
2. Gradle dependencies: Qt generates `build.gradle` from its template. Add these lines to it
   (Qt Creator: *Projects -> Build -> Android -> Create Templates*, then edit `android/build.gradle`):
   ```gradle
   repositories { mavenCentral(); maven { url 'https://jitpack.io' } }
   dependencies {
       implementation 'io.github.junkfood02.youtubedl-android:library:0.17.2'
       implementation 'io.github.junkfood02.youtubedl-android:ffmpeg:0.17.2'
       implementation 'androidx.core:core-ktx:1.13.1'
   }
   android {
       packagingOptions { jniLibs { useLegacyPackaging = true } }
       kotlinOptions { jvmTarget = '17' }
   }
   ```
   and apply the Kotlin plugin (`apply plugin: 'kotlin-android'`) plus `sourceSets { main.java.srcDirs += 'kotlin' }`.
3. `minSdk` must be 24 or higher.
