cmake_minimum_required(VERSION 3.25)
project(Overlay LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ── Dependencies ──────────────────────────────────────────────────────────────
include(FetchContent)

FetchContent_Declare(
    nlohmann_json
    URL      https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
    URL_HASH SHA256=d6c65aca6b1ed68e7a182f4757257b107ae403032760ed6ef121c9d55e81757d
)
FetchContent_MakeAvailable(nlohmann_json)

# ── Sources ───────────────────────────────────────────────────────────────────
set(SOURCES
    src/main.cpp
    src/App.cpp
    src/TrayIcon.cpp
    src/OverlayWindow.cpp
    src/SettingsWindow.cpp
    src/LauncherToolbar.cpp
    src/InputBox.cpp
    src/Renderer.cpp
    src/Widget.cpp
    src/WidgetManager.cpp
    src/widgets/PanelWidget.cpp
    src/widgets/TimerWidget.cpp
    src/widgets/TodoWidget.cpp
    src/widgets/CalculatorWidget.cpp
    src/Logger.cpp
    src/Config.cpp
)

add_executable(Overlay WIN32 ${SOURCES})

target_include_directories(Overlay PRIVATE src)

target_link_libraries(Overlay PRIVATE
    nlohmann_json::nlohmann_json
    shell32
    user32
    gdi32
    ole32
    d2d1
    dwrite
)

# /W4 warnings-as-errors, UTF-8 source encoding
target_compile_options(Overlay PRIVATE /W4 /WX /utf-8)
target_compile_definitions(Overlay PRIVATE UNICODE _UNICODE)

# Strip default libs in Release for a smaller binary
target_link_options(Overlay PRIVATE
    $<$<CONFIG:Release>:/SUBSYSTEM:WINDOWS /ENTRY:wWinMainCRTStartup>
)
