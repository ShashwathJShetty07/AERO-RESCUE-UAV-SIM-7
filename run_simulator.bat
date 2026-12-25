@echo off
echo =====================================================================
echo   Interactive 3D Drone Disaster Rescue & Emergency Response Simulator
echo =====================================================================
echo.

if not exist drone_rescue_sim.exe (
    echo Executable not found. Compiling first...
    call build.bat
)

echo Launching 3D Drone Disaster Rescue Simulator...
start "" "drone_rescue_sim.exe"
