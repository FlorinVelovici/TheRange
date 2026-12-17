cmake_minimum_required(VERSION 3.21)
project(TheRange VERSION 2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(EMSCRIPTEN OR ANDROID)
    find_package(Qt6 REQUIRED COMPONENTS Widgets Network)
else()
    find_package(Qt6 REQUIRED COMPONENTS Widgets Network Test)
endif()
qt_standard_project_setup()

# Game logic + rendering, shared by the game and the tests.
add_library(therange_core STATIC
    src/art/Art.h           src/art/Art.cpp
    src/art/Placeholders.h  src/art/Placeholders.cpp
    src/art/PixelArt.h
    src/art/Icons.h         src/art/Icons.cpp
    src/core/Balance.h
    src/core/Types.h
    src/core/Level.h        src/core/Level.cpp
    src/core/Input.h        src/core/Input.cpp
    src/core/Gamepad.h      src/core/Gamepad.cpp
    src/core/World.h        src/core/World.cpp
    src/core/Game.h         src/core/Game.cpp
    src/core/GameMenus.cpp
    src/core/GameFeedback.cpp
    src/core/GameView.cpp
    src/entities/Entity.h   src/entities/Entity.cpp
    src/entities/Player.h   src/entities/Player.cpp
    src/fx/ProceduralAnim.h src/fx/ProceduralAnim.cpp
    src/fx/Dust.h           src/fx/Dust.cpp
    src/fx/Particle.h       src/fx/Particle.cpp
    src/fx/Darkness.h       src/fx/Darkness.cpp
    src/fx/Tethers.h        src/fx/Tethers.cpp
    src/fx/FloatingText.h   src/fx/FloatingText.cpp
    src/fx/Synth.h          src/fx/Synth.cpp
    src/fx/Sound.h          src/fx/Sound.cpp
    src/systems/Combo.h
    src/systems/Bot.h       src/systems/Bot.cpp
    src/core/Frame.h
    src/entities/Enemy.h    src/entities/Enemy.cpp
    src/entities/Projectile.h src/entities/Projectile.cpp
    src/movement/MovementPattern.h src/movement/MovementPattern.cpp
    src/systems/Rules.h
    src/systems/Spawner.h   src/systems/Spawner.cpp
    src/systems/Hazards.h   src/systems/Hazards.cpp
    src/systems/Combat.h    src/systems/Combat.cpp
    src/ui/Hud.h            src/ui/Hud.cpp
    src/systems/BossFight.h src/systems/BossFight.cpp
    src/systems/Tutorial.cpp
    src/systems/Upgrades.h  src/systems/Upgrades.cpp
    src/systems/TouchControls.h src/systems/TouchControls.cpp
    src/ui/TouchOverlay.h   src/ui/TouchOverlay.cpp
    src/systems/PowerUps.cpp
    src/entities/PowerUp.cpp
    src/entities/Boss.h     src/entities/Boss.cpp
    src/systems/BossPatterns.h src/systems/BossPatterns.cpp
    src/entities/Nuke.h     src/entities/Nuke.cpp
    src/entities/EnemyShot.h src/entities/EnemyShot.cpp
    src/systems/Records.h   src/systems/Records.cpp
    src/systems/Progress.h  src/systems/Progress.cpp
    src/systems/Share.h     src/systems/Share.cpp
    src/systems/Leaderboard.h src/systems/Leaderboard.cpp
    src/systems/Challenge.h src/systems/Challenge.cpp
    src/art/Skins.h         src/art/Skins.cpp
    src/fx/Haptics.h        src/fx/Haptics.cpp
    src/net/OnlineScores.h  src/net/OnlineScores.cpp
    src/ui/MenuModel.h
    src/ui/Overlay.h        src/ui/Overlay.cpp
    src/ui/OutlinedText.h   src/ui/OutlinedText.cpp
    src/ui/LevelSelect.h    src/ui/LevelSelect.cpp
    src/ui/Inventory.h      src/ui/Inventory.cpp
)
target_include_directories(therange_core PUBLIC src)
target_link_libraries(therange_core PUBLIC Qt6::Widgets Qt6::Network)
# Desktop: draw through OpenGL so frames follow the screen's refresh (vsync).
# Not in the browser: there Qt's WebGL drawing measured slower than its CPU
# drawing (integrated Intel GPU), and the download is smaller without it.
if(NOT EMSCRIPTEN)
    find_package(Qt6 QUIET COMPONENTS OpenGLWidgets)
    if(Qt6OpenGLWidgets_FOUND)
        target_link_libraries(therange_core PUBLIC Qt6::OpenGLWidgets)
        target_compile_definitions(therange_core PRIVATE THERANGE_GL)
    endif()
endif()

# Sound needs Qt Multimedia; without it the game is silent but otherwise the same.
option(THERANGE_SOUND "Play sound effects (needs Qt Multimedia)" ON)
if(THERANGE_SOUND)
    find_package(Qt6 QUIET COMPONENTS Multimedia)
endif()
if(THERANGE_SOUND AND Qt6Multimedia_FOUND)
    target_link_libraries(therange_core PUBLIC Qt6::Multimedia)
    target_compile_definitions(therange_core PRIVATE THERANGE_SOUND)
    message(STATUS "Sound: on")
else()
    message(STATUS "Sound: off (Qt Multimedia not found or THERANGE_SOUND=OFF)")
endif()
target_compile_options(therange_core PRIVATE -Wall -Wextra -Wimplicit-fallthrough)

qt_add_executable(TheRange src/main.cpp)
target_link_libraries(TheRange PRIVATE therange_core)

# Android app (an APK for itch.io / sideloading): sideways, full screen,
# with its own icon and manifest in android/.
if(ANDROID)
    set_target_properties(TheRange PROPERTIES
        QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
        QT_ANDROID_PACKAGE_NAME "io.github.florinvelovici.therange"
        QT_ANDROID_APP_NAME "TheRange"
        QT_ANDROID_VERSION_NAME "${PROJECT_VERSION}"
        QT_ANDROID_VERSION_CODE 1
        QT_ANDROID_MIN_SDK_VERSION 28
        QT_ANDROID_TARGET_SDK_VERSION 34)
    # Android's own fonts draw outlined text with seams inside the letters:
    # the app brings the Liberation fonts it has on Linux (SIL OFL, assets/fonts).
    qt_add_resources(TheRange "fonts" PREFIX "/fonts" BASE assets/fonts
        FILES assets/fonts/LiberationSans-Regular.ttf assets/fonts/LiberationSans-Bold.ttf
              assets/fonts/LiberationMono-Regular.ttf)
    # HTTPS (leaderboards) needs OpenSSL, which Android apps bring themselves:
    # point THERANGE_ANDROID_OPENSSL at a clone of github.com/KDAB/android_openssl.
    set(THERANGE_ANDROID_OPENSSL "" CACHE PATH "Clone of KDAB/android_openssl")
    if(THERANGE_ANDROID_OPENSSL)
        include("${THERANGE_ANDROID_OPENSSL}/android_openssl.cmake")
        add_android_openssl_libraries(TheRange)
    else()
        message(WARNING "No THERANGE_ANDROID_OPENSSL: the app will have no online leaderboards")
    endif()
endif()

# The 2019 images are third-party art and are not published. If you have
# them, put them in assets/original/ and they replace the placeholders.
option(THERANGE_ORIGINAL_ART "Use assets/original/ if present" ON)
file(GLOB ORIGINAL_ART CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/original/*.png")
if(THERANGE_ORIGINAL_ART AND ORIGINAL_ART)
    message(STATUS "Using local original art: assets/original/")
    qt_add_resources(TheRange "original_art"
        PREFIX "/original"
        BASE assets/original
        FILES ${ORIGINAL_ART}
    )
endif()

# In the browser (Qt for WebAssembly) and on Android only the game itself is built.
if(EMSCRIPTEN OR ANDROID)
    return()
endif()

# Balance tool: plays many runs headless with the Bot (not installed).
qt_add_executable(therange_balance tools/balance.cpp)
target_link_libraries(therange_balance PRIVATE therange_core)

enable_testing()
foreach(name test_input test_player test_anim test_rules test_movement test_spawner test_combat test_difficulty test_boss test_menu test_juice test_extras test_levels test_mechanics test_progress)
    qt_add_executable(${name} tests/${name}.cpp)
    target_link_libraries(${name} PRIVATE therange_core Qt6::Test)
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endforeach()
