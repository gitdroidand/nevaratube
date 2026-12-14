cmake_minimum_required(VERSION 3.25)
project(NevaraTube VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

option(NT_BUILD_TESTS "Build the test executables" ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Concurrent)
find_package(Threads REQUIRED)

# ---------------------------------------------------------------- core (no Qt, no OS code)
add_library(nt_core STATIC
    src/core/download_queue.cpp
    src/core/ytdlp_extractor.cpp
    src/core/ytdlp_parse.cpp)
target_include_directories(nt_core PUBLIC src)
target_compile_features(nt_core PUBLIC cxx_std_23)
target_link_libraries(nt_core PUBLIC Threads::Threads)

# ---------------------------------------------------------------- platform layer (chosen here, never with #ifdef)
if(ANDROID)
    set(NT_PLATFORM_SOURCES
        src/platform/impl/android/jni_bridge.cpp
        src/platform/impl/android/process_android.cpp
        src/platform/impl/android/paths_android.cpp
        src/platform/impl/android/services_android.cpp)
elseif(WIN32)
    set(NT_PLATFORM_SOURCES
        src/platform/impl/windows/process_windows.cpp
        src/platform/impl/windows/paths_windows.cpp
        src/platform/impl/windows/services_windows.cpp)
elseif(UNIX AND NOT APPLE)
    set(NT_PLATFORM_SOURCES
        src/platform/impl/linux/process_linux.cpp
        src/platform/impl/linux/paths_linux.cpp
        src/platform/impl/linux/services_linux.cpp)
else()
    message(FATAL_ERROR "Unsupported platform for NevaraTube")
endif()

add_library(nt_platform STATIC ${NT_PLATFORM_SOURCES})
target_include_directories(nt_platform PUBLIC src)
target_compile_features(nt_platform PUBLIC cxx_std_23)
target_link_libraries(nt_platform PUBLIC Threads::Threads)

# ---------------------------------------------------------------- Qt bridge (controller + model)
add_library(nt_app STATIC src/app/controller.cpp src/app/controller.h src/app/download_model.cpp src/app/download_model.h)
target_include_directories(nt_app PUBLIC src)
target_link_libraries(nt_app PUBLIC nt_core nt_platform Qt6::Core Qt6::Gui Qt6::Qml Qt6::Concurrent)

# ---------------------------------------------------------------- QML (design system + screens)
set(NT_QML_FILES
    qml/Main.qml qml/Theme.qml qml/Icons.qml qml/Fmt.qml
    qml/NvText.qml qml/NvIcon.qml qml/NvCard.qml qml/NvButton.qml qml/NvIconButton.qml
    qml/NvField.qml qml/NvSegmented.qml qml/NvChip.qml qml/NvProgressBar.qml qml/ProgressRing.qml
    qml/ThemeToggle.qml qml/NvLogo.qml qml/Toast.qml qml/Reveal.qml qml/EmptyState.qml
    qml/PreviewCard.qml qml/DownloadItem.qml qml/HomePanel.qml qml/QueuePanel.qml
    qml/SettingRow.qml qml/SettingsPage.qml qml/NavButton.qml qml/DisclaimerPopup.qml)
foreach(f ${NT_QML_FILES})
    get_filename_component(n ${f} NAME)
    set_source_files_properties(${f} PROPERTIES QT_RESOURCE_ALIAS ${n})
endforeach()
set_source_files_properties(qml/Theme.qml qml/Icons.qml qml/Fmt.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

function(nt_add_qml target)
    qt_add_qml_module(${target} URI Nevara VERSION 1.0 QML_FILES ${NT_QML_FILES}
        OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qmlmod_${target}/Nevara)
    target_link_libraries(${target} PRIVATE nt_app Qt6::Quick Qt6::QuickControls2)
endfunction()

if(WIN32)
    set(NT_WIN_RC packaging/nevatube.rc)
endif()
qt_add_executable(nevatube src/app/main.cpp ${NT_WIN_RC})
nt_add_qml(nevatube)
qt_add_resources(nevatube icons PREFIX "/icons" BASE packaging FILES packaging/nevatube-256.png)
set_target_properties(nevatube PROPERTIES WIN32_EXECUTABLE ON OUTPUT_NAME nevatube)

if(ANDROID)
    set_property(TARGET nevatube PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR ${CMAKE_SOURCE_DIR}/android)
    set_property(TARGET nevatube PROPERTY QT_ANDROID_MIN_SDK_VERSION 24)
    set_property(TARGET nevatube PROPERTY QT_ANDROID_TARGET_SDK_VERSION 34)
    target_link_libraries(nevatube PRIVATE Qt6::Core)
    target_link_libraries(nt_platform PUBLIC Qt6::Core)
endif()

# ---------------------------------------------------------------- tests
if(NT_BUILD_TESTS AND NOT ANDROID)
    enable_testing()

    add_executable(core_tests tests/core_tests.cpp)
    target_link_libraries(core_tests PRIVATE nt_core nt_platform)
    add_test(NAME core COMMAND core_tests)

    qt_add_executable(real_e2e tests/real_e2e.cpp)
    target_link_libraries(real_e2e PRIVATE nt_app)
    add_test(NAME e2e_real_tools COMMAND real_e2e)

    qt_add_executable(ui_test tests/ui_test.cpp)
    nt_add_qml(ui_test)
    add_test(NAME ui COMMAND ui_test)
    set_tests_properties(ui PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
        TIMEOUT 120)
endif()

install(TARGETS nevatube
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)
