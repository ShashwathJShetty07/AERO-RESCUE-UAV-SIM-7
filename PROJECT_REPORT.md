# Academic Project Report & Viva Reference Guide
## Interactive 3D Drone Disaster Rescue & Emergency Response Simulator
**Domain:** Computer Graphics & Real-Time Simulation  
**Implementation Language:** C (C99 Standard)  
**Graphics API:** Hardware-Accelerated OpenGL & Win32 Core APIs  

---

## 1. Abstract
Urban catastrophic events such as earthquakes, tsunamis, and high-rise infernos often impede traditional terrestrial rescue vehicles. Unmanned Aerial Vehicles (UAVs) provide critical reconnaissance, triage delivery, and aerial evacuation capabilities.

This project presents a real-time, interactive **3D Drone Disaster Rescue & Emergency Response Simulator** built from the ground up in C using native OpenGL. The system implements a complete 6-DOF (Degrees of Freedom) aerodynamic flight dynamics model, procedural multi-hazard disaster environment generation, real-time particle simulation for smoke and fire, hierarchical 3D object modeling, and an orthogonal Head-Up Display (HUD) avionics pipeline with a 360° tactical radar.

---

## 2. Core Computer Graphics Principles Implemented

### 2.1 Coordinate Systems & Transformations
The simulation operates across standard 3D graphics coordinate pipelines:
1. **Object (Local) Space:** Drone components (chassis, arms, rotor blades, gimbal) and city buildings are modeled with local origin $(0,0,0)$.
2. **World Space:** Placed into a global coordinate frame ($240m \times 240m$) using translation matrices $\mathbf{T}(x, y, z)$.
3. **Eye (Camera / View) Space:** Transformed via `gluLookAt` into the camera viewpoint using position $\mathbf{P}_{cam}$, target $\mathbf{P}_{target}$, and up vector $\mathbf{U}=(0,1,0)$.
4. **Clip & Normalized Device Coordinates (NDC):** Computed via perspective projection `gluPerspective(60.0, aspect, 0.2, 1000.0)`.
5. **Screen Space:** Mapped to screen pixels via `glViewport(0, 0, width, height)`.

### 2.2 Hierarchical 3D Modeling
The drone is rendered as a kinematic tree of matrix transformations:
- **Root Node:** Drone World Position $(x, y, z)$
  - `glRotatef(yaw, 0, 1, 0)` $\rightarrow$ `glRotatef(pitch, 1, 0, 0)` $\rightarrow$ `glRotatef(roll, 0, 0, 1)`
  - **Child 1:** Central Chassis & Battery Bay
  - **Child 2..5:** 4 Diagonal Carbon Arms at angles $\theta \in \{45^\circ, 135^\circ, 225^\circ, 315^\circ\}$
    - Motor Bell Pod
    - Propeller Blade: `glRotatef(rotorAngle * dir, 0, 1, 0)`
    - LED Navigation Strobe: Red (Port), Green (Starboard), White (Aft)
  - **Child 6:** Front Camera & Gimbal Spotlight: `glRotatef(gimbalPitch, 1, 0, 0)`
  - **Child 7:** Rescue Winch Cable & Magnetic Hook: Scaled vertically by `winchLength`.

### 2.3 Lighting & Shading Pipeline (Phong Reflection Model)
The system employs the classic OpenGL Phong lighting equation:
$$I = I_{ambient} + I_{diffuse} (\mathbf{N} \cdot \mathbf{L}) + I_{specular} (\mathbf{R} \cdot \mathbf{V})^\alpha$$

Three dynamic light sources are active simultaneously:
1. **`GL_LIGHT0` (Directional Sunlight / Moonlight):** Represents global atmospheric illumination with ambient, diffuse, and specular components.
2. **`GL_LIGHT1` (Positional Spotlight on Drone Gimbal):**
   - Configured with `GL_SPOT_CUTOFF` ($35^\circ$), `GL_SPOT_EXPONENT` ($12.0$), and dynamic direction $\vec{D}_{spot}$ matching the drone's heading and gimbal tilt.
3. **`GL_LIGHT2` (Point Light for Inferno Zones):**
   - Positioned at fire origins with radial attenuation:
     $$A(d) = \frac{1}{k_c + k_l d + k_q d^2}$$

### 2.4 Atmospheric Fog Simulation
To render the visual effect of disaster smoke, dust, and haze, OpenGL hardware fog is enabled:
- Mode: `GL_EXP2`
- Density factor: $\rho = 0.007$ (Day) / $\rho = 0.012$ (Night)
- Fog blending formula:
  $$f = e^{-(\rho \cdot d)^2}$$
  $$C = f \cdot C_{object} + (1 - f) \cdot C_{fog}$$

### 2.5 Real-Time 3D Particle Systems
The particle engine (`particles.c`) manages up to 1,200 concurrent active particles:
- **Smoke Plumes:** Positive buoyancy ($\vec{v}_y > 0$), wind drift ($\vec{v}_x > 0$), expanding scale, alpha fading.
- **Fire Embers:** Short lifespan, intense upward velocity, color shift from yellow $(1, 0.8, 0)$ to red $(1, 0, 0)$.
- **Rotor Downwash:** Triggered when the drone altitude $y < 8m$; dust particles disperse radially along the ground surface:
  $$\vec{v}_{dust} = (\cos\theta \cdot s, 0.4, \sin\theta \cdot s)$$
- **Extinguishing Foam:** Burst dispersion with gravity pulling downward and collision checking against active flame zones.

### 2.6 Dual Projection Engine (3D Scene + 2D Orthogonal Avionics HUD)
In each frame:
1. The 3D world is drawn with `GL_PROJECTION` set to `gluPerspective`.
2. The pipeline switches to an orthogonal matrix (`glOrtho(0, width, height, 0, -1, 1)`) with `glDisable(GL_DEPTH_TEST)` to draw the avionics HUD overlay (pitch ladder, airspeed, altitude tape, heading compass, and the 360° tactical radar minimap).

---

## 3. Mathematical & Physics Modeling

### 3.1 6-DOF Aerodynamic Equations
The drone's acceleration in world space is derived from the net forces acting on the airframe:
$$\mathbf{F}_{total} = \mathbf{T}_{rotor} + \mathbf{F}_g + \mathbf{F}_{drag}$$

- **Thrust Vector:** Directed perpendicular to the rotor plane:
  $$T_x = (\sin\psi \sin\theta + \cos\psi \sin\phi) \cdot T_{throttle}$$
  $$T_z = (\cos\psi \sin\theta - \sin\psi \sin\phi) \cdot T_{throttle}$$
  $$T_y = (\cos\theta \cos\phi) \cdot T_{throttle}$$
  *(where $\psi$ = Yaw, $\theta$ = Pitch, $\phi$ = Roll)*
- **Gravity:** $\mathbf{F}_g = (0, -9.81, 0) \cdot m$
- **Aerodynamic Drag:** Proportional to velocity: $\mathbf{F}_{drag} = -k_d \cdot \vec{v}$

### 3.2 Axis-Aligned Bounding Box (AABB) Collision Detection
For any building with center $\mathbf{C} = (c_x, 0, c_z)$ and extents $\mathbf{E} = (w, h, d)$, collision with the drone radius $r$ occurs if:
$$|x_{drone} - c_x| \le \frac{w}{2} + r \quad \land \quad |z_{drone} - c_z| \le \frac{d}{2} + r \quad \land \quad 0 \le y_{drone} \le h + 0.2$$

When a collision is detected:
- If descending onto the roof ($y \ge h - 1.0$), the drone lands securely on the roof surface.
- Otherwise, horizontal velocity is reflected ($\vec{v}_{lateral} \leftarrow -0.3 \cdot \vec{v}_{lateral}$) with a collision deflection vector, and the proximity alert is triggered.

---

## 4. Viva / Examination Preparation Questions & Answers

### Q1: Why use pure C with native Win32 and OpenGL instead of a heavy engine?
**Answer:** Implementing the simulator in pure C with OpenGL demonstrates fundamental mastery of computer graphics mathematics—such as model-view-projection matrix transformations, the graphics rendering pipeline, depth buffering, and custom lighting models—without relying on high-level engine abstractions. Furthermore, the compiled executable is ultra-compact (~152 KB) and has zero external dependencies.

### Q2: What is double buffering and why is it essential here?
**Answer:** Double buffering maintains two frame buffers in video memory: the *front buffer* (currently displayed on screen) and the *back buffer* (where OpenGL renders the next frame). Once drawing is complete, `SwapBuffers(hdc)` flips them during the vertical retrace interval. This completely eliminates screen tearing and flicker.

### Q3: How is the 2D HUD drawn over the 3D scene?
**Answer:** The HUD is drawn by switching the projection mode from perspective to orthogonal:
```c
glDisable(GL_DEPTH_TEST);
glMatrixMode(GL_PROJECTION);
glPushMatrix();
glLoadIdentity();
glOrtho(0, screenWidth, screenHeight, 0, -1, 1);
glMatrixMode(GL_MODELVIEW);
glPushMatrix();
glLoadIdentity();
// Draw HUD lines, text, radar, gauges...
glPopMatrix();
glMatrixMode(GL_PROJECTION);
glPopMatrix();
glEnable(GL_DEPTH_TEST);
```
This isolates 2D coordinate calculations from the 3D camera transforms.

### Q4: How is the dynamic drone spotlight achieved in OpenGL?
**Answer:** The spotlight is created using `GL_LIGHT1`:
- Its position is set to the drone's front gimbal coordinates.
- Its direction is calculated using the drone's yaw and gimbal pitch angles:
  $$\vec{D}_{spot} = (\sin\psi \cos\theta_{gimbal}, \; \sin\theta_{gimbal}, \; \cos\psi \cos\theta_{gimbal})$$
- `GL_SPOT_CUTOFF` is set to $35^\circ$ to confine light to a cone, and `GL_SPOT_EXPONENT` is set to $12.0$ for smooth edge falloff.

### Q5: How do the particle systems function without degrading performance?
**Answer:** Particles are managed in an efficient pre-allocated static array (`MAX_PARTICLES = 1200`). During rendering, depth masking is disabled (`glDepthMask(GL_FALSE)`), additive blending is enabled (`GL_ONE`), and particles are drawn as camera-aligned quads or billboards. When life expires, the slot is marked inactive and reused without dynamic heap allocation.

---

## 5. Summary of Deliverables
- **Native Executable:** `drone_rescue_sim.exe` (Standalone, zero-dependency C OpenGL binary).
- **One-Click Scripts:** `run_simulator.bat` and `build.bat`.
- **Source Code:** Modular C files (`main.c`, `drone.c`, `city.c`, `disaster.c`, `particles.c`, `render.c`, `math_utils.c`, `audio.c`).
- **Web Simulation Engine:** `index.html`, `style.css`, and `web_sim.js` for instant browser-based execution.
