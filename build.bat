@echo off
echo =====================================================================
echo   Compiling Interactive 3D Drone Disaster Rescue Simulator (C/OpenGL)
echo =====================================================================

where gcc >nul 2>nul
if %errorlevel% neq 0 (
    set "PATH=C:\Users\RISHAB RAJ K\w64devkit\bin;%PATH%"
)

gcc main.c drone.c city.c disaster.c particles.c render.c math_utils.c audio.c -o drone_rescue_sim.exe -O2 -lopengl32 -lglu32 -lgdi32 -luser32 -lwinmm

if %errorlevel% equ 0 (
    echo.
    echo [SUCCESS] Compilation successful!
    echo Output executable: drone_rescue_sim.exe
    echo.
) else (
    echo.
    echo [ERROR] Compilation failed. Please inspect the error messages above.
    echo.
)
pause
