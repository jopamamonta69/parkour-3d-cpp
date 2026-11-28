@echo off
g++ src/main.cpp src/core/Game.cpp src/entities/Player.cpp -o Parkour3D.exe -std=c++17 -Isrc -IC:/msys64/ucrt64/include -LC:/msys64/ucrt64/lib -lraylib -lopengl32 -lgdi32 -lwinmm
if %errorlevel% equ 0 (
    echo Build succeeded! Starting game...
    Parkour3D.exe
) else (
    echo Build failed!
    pause
)