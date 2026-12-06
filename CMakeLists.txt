cmake_minimum_required(VERSION 3.21)
project(TheRange VERSION 2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Test)
qt_standard_project_setup()

# Game logic + rendering, shared by the game and the tests.
add_library(therange_core STATIC
    src/core/Balance.h
    src/core/Types.h
    src/core/Input.h        src/core/Input.cpp
    src/core/World.h        src/core/World.cpp
    src/core/Game.h         src/core/Game.cpp
    src/entities/Entity.h   src/entities/Entity.cpp
    src/entities/Player.h   src/entities/Player.cpp
    src/fx/ProceduralAnim.h src/fx/ProceduralAnim.cpp
    src/fx/Dust.h           src/fx/Dust.cpp
)
target_include_directories(therange_core PUBLIC src)
target_link_libraries(therange_core PUBLIC Qt6::Widgets)
target_compile_options(therange_core PRIVATE -Wall -Wextra -Wimplicit-fallthrough)

qt_add_executable(TheRange src/main.cpp)
target_link_libraries(TheRange PRIVATE therange_core)

qt_add_resources(TheRange "assets"
    PREFIX "/"
    BASE assets
    FILES
        assets/backgro22.png
        assets/backgroundTR.png
        assets/big.png
        assets/medium.png
        assets/small.png
        assets/nemesis.png
        assets/speeder.png
        assets/bomber.png
        assets/destroyer.png
        assets/speederbullet.png
        assets/bomberbullet.png
        assets/destroyerbullet.png
        assets/nemesisbullet.png
)

enable_testing()
foreach(name test_input test_player test_anim)
    qt_add_executable(${name} tests/${name}.cpp)
    target_link_libraries(${name} PRIVATE therange_core Qt6::Test)
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endforeach()
