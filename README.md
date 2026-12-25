# Interactive 3D Drone Disaster Rescue & Emergency Response Simulator
**Computer Graphics Course Project | C & OpenGL Architecture**

A high-performance, real-time 3D flight simulation and disaster management system implemented in pure **C** using **Hardware-Accelerated OpenGL**, with an interactive WebGL companion.

Designed for simulating autonomous and piloted UAV (Unmanned Aerial Vehicle) emergency response in catastrophic urban disaster zones (earthquake fissures, structural collapses, raging multi-story fires, and flooded residential sectors).

---

## 🚁 Key Features & Visual Capabilities

### 1. 6-DOF Drone Flight Dynamics & Aerodynamics
- **Euler Angle Physics Model**: Pitch, Roll, Yaw attitude dynamics with angular damping and stabilization.
- **Lift & Gravity**: Vertical aerodynamic thrust opposing gravity ($9.81 m/s^2$), dynamic throttle modulation.
- **Rotor Spinning & Downwash**: 4 independent brushless motors with spinning props and procedural ground dust particle downwash.
- **Obstacle Proximity & AABB Collision System**: Real-time 3D bounding box testing against skyscrapers, rubble mounds, and terrain, with automatic deflection and proximity alerts.

### 2. Multi-Hazard 3D Disaster City Environment
- **Procedural 3D City Block**: Intact high-rise skyscrapers, shattered leaning towers, collapsed concrete rubble piles.
- **Flooded Urban Basin**: Dynamic sine-wave water surface with alpha blending and reflections.
- **Base Hospital & Triage Command Zone**: Elevated landing helipad with Red Cross insignias and parked emergency ambulances with rotating Red/Blue strobe light bars.
- **Stranded 3D Survivors**: Procedurally animated human figures with waving arms and floating diamond SOS beacons with triage health color coding (Critical Red, Serious Yellow, Stabilized Green).

### 3. Emergency Payload & Rescue Mechanics
- **Emergency Medical Aid Drop**: Deploys a relief crate with a deployed billowing parachute dome to stabilize injured victims.
- **Foam Fire Suppressant Bomb**: High-velocity projectile that explodes upon impact into expanding foam particle clouds, extinguishing building infernos.
- **Rescue Winch Hoist**: Extendable and retractable high-strength rescue cable with a magnetic hook to airlift stranded victims to safety.
- **Dynamic 3D Danger Highlighting**: Active infernos and critical casualties project glowing 3D hazard boundary rings, ascending beacon columns, and rotating overhead danger markers visible across the entire disaster sector.
- **Autonomous AI Autopilot System**: Intelligent tactical flight director system. Press <kbd>P</kbd> or click any danger blip on the radar to dispatch the UAV autonomously. The autopilot calculates safe obstacle clearance altitude, cruises to the hazard coordinates, stabilizes into a precision hover, deploys fire suppression foam bombs or rescue winches automatically, and initiates Return-To-Helipad (RTH) upon casualty securing.

### 4. Aviation HUD (Head-Up Display) & Cockpit Avionics
- **Vector Stroke HUD**: High-contrast green cockpit overlay rendered via orthogonal projection (`glOrtho`).
- **Instruments**: Real-time Airspeed (km/h), Altitude AGL (meters), Heading Compass Tape (0°–360°), and Battery Percentage meter.
- **Artificial Horizon & Pitch Ladder**: Rotating attitude director indicator synchronized with drone roll and pitch.
- **360° Tactical Radar Minimap & Threat Radar**: Real-time radar sweep displaying the base station, animated pulsing danger rings around active fires and critical casualties, threat count tag, and live projected flight path vector line. Click any blip on the radar to engage autopilot directly!
- **Multiple Camera Views**:
  1. `Chase Cam`: 3rd-person trailing chase camera.
  2. `FPV Nose Cam`: First-person perspective from the drone cockpit.
  3. `Thermal FLIR Cam`: Downward-looking rescue targeting camera.
  4. `Tactical Orbit Cam`: God-eye overview with interactive mouse rotation and zoom.

---

## 🎮 Flight Controls

| Key | Action |
|---|---|
| <kbd>W</kbd> / <kbd>S</kbd> | Pitch Nose Down (Forward) / Nose Up (Backward) |
| <kbd>A</kbd> / <kbd>D</kbd> | Bank Roll Left / Right |
| <kbd>◄</kbd> / <kbd>►</kbd> (Left/Right Arrows) | Rotate Yaw Heading Left / Right |
| <kbd>Shift</kbd> / <kbd>Ctrl</kbd> (or Up/Down) | Throttle Up (Ascend) / Throttle Down (Descend) |
| <kbd>P</kbd> | **Toggle Autonomous AI Autopilot** (Auto-Navigates, Rescues & Suppresses Hazards) |
| <kbd>1</kbd> | Drop Emergency Medical Aid Kit (with Parachute) |
| <kbd>2</kbd> | Drop Fire Extinguishing Foam Suppressant Bomb |
| <kbd>Space</kbd> | Deploy / Retract Rescue Winch Hoist Cable |
| <kbd>C</kbd> | Cycle Camera Modes (Chase ➔ FPV ➔ FLIR Down ➔ Tactical Orbit) |
| <kbd>L</kbd> | Toggle High-Power Gimbal Searchlight Spotlight |
| <kbd>T</kbd> | Toggle FLIR Thermal / Night Vision Mode |
| <kbd>M</kbd> | Toggle 360° Tactical Radar Minimap |
| <kbd>H</kbd> | Toggle Controls & Avionics Help Screen |
| <kbd>O</kbd> | Toggle Simulation Pause |
| <kbd>F1</kbd> / <kbd>F2</kbd> / <kbd>F3</kbd> | Switch Missions (1: Flood Airlift, 2: Fire Containment, 3: Night Search) |
| <kbd>R</kbd> | Reset Simulator to Base Hospital Helipad |
| <kbd>Esc</kbd> | Exit Simulator |

---

## 💻 How to Compile & Run the Native C Simulator

The project is written in pure standard C (C99) using native Windows Win32 and OpenGL APIs. It has **ZERO external DLL dependencies** and runs out-of-the-box on any Windows computer.

### Option 1: One-Click Launch (Recommended)
Simply double-click:
```bat
run_simulator.bat
```
*(If the executable has not been built yet, this script will automatically compile the project and launch it immediately).*

### Option 2: Build Manually with GCC / MinGW
Open PowerShell or Command Prompt in the project folder and run:
```bat
gcc main.c drone.c city.c disaster.c particles.c render.c math_utils.c audio.c -o drone_rescue_sim.exe -O2 -lopengl32 -lglu32 -lgdi32 -luser32 -lwinmm
```
Then run:
```bat
.\drone_rescue_sim.exe
```

### Option 3: Using Make
```bash
make
make run
```

---

## 🌐 Interactive WebGL Simulator

A fully featured WebGL / Three.js companion version is included in the project:
1. Open `index.html` in any modern web browser, or launch a quick local server:
   ```bash
   python -m http.server 8080
   ```
2. Navigate to `http://localhost:8080/index.html` to experience the complete 3D simulation with audio, dynamic HUD, and missions directly inside your browser!

---

## 📂 Project Structure

```
computer graphics/
├── drone_sim.h          # Core header: structs, math types, constants, function declarations
├── main.c               # Application entry point, Win32 window loop, OpenGL context setup
├── drone.c              # 6-DOF drone physics, aerodynamics, collision detection, payload servos
├── city.c               # 3D procedural disaster city, damaged skyscrapers, flood basin, helipads
├── disaster.c           # Survivor triage state, health decay, fire spread, mission objectives
├── particles.c          # 3D particle systems: smoke plumes, fire embers, rotor wash dust
├── render.c             # OpenGL 3D drawing pipeline, lighting, materials, fog, and 2D HUD overlay
├── math_utils.c         # 3D vector and matrix math utilities
├── audio.c              # Procedural audio generator using Windows Multimedia API
├── build.bat            # One-click Windows build script
├── run_simulator.bat    # One-click simulator launcher
├── Makefile             # Makefile for GCC / MinGW
├── index.html           # WebGL simulator interactive interface
├── style.css            # Cockpit glassmorphism HUD stylesheet
├── web_sim.js           # WebGL simulation engine with Three.js
├── README.md            # Project overview & manual
└── PROJECT_REPORT.md    # Comprehensive academic report & viva preparation guide
```
