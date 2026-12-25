#include "drone_sim.h"

SimState g_sim;
static int s_running = 1;
static int s_windowWidth = 1280;
static int s_windowHeight = 720;
static HWND s_hwnd = NULL;
static HDC s_hdc = NULL;
static HGLRC s_hglrc = NULL;

/* Mouse drag states for orbit camera */
static int s_mouseDown = 0;
static int s_lastMouseX = 0;
static int s_lastMouseY = 0;

static void setup_viewport(int width, int height) {
    if (height <= 0) height = 1;
    s_windowWidth = width;
    s_windowHeight = height;

    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, (double)width / (double)height, 0.2, 1000.0);
    glMatrixMode(GL_MODELVIEW);
}

static void init_opengl() {
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glShadeModel(GL_SMOOTH);

    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);

    glEnable(GL_NORMALIZE);
    glClearColor(0.08f, 0.10f, 0.14f, 1.0f);

    setup_viewport(s_windowWidth, s_windowHeight);
}

static void reset_simulation(int missionNum) {
    drone_init(&g_sim.drone);
    city_init();
    particles_init();
    disaster_init(missionNum);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CLOSE:
        case WM_DESTROY:
            s_running = 0;
            PostQuitMessage(0);
            return 0;

        case WM_SIZE:
            setup_viewport(LOWORD(lParam), HIWORD(lParam));
            return 0;

        case WM_KEYDOWN:
            switch (wParam) {
                case 'W': g_sim.keyW = 1; break;
                case 'S': g_sim.keyS = 1; break;
                case 'A': g_sim.keyA = 1; break;
                case 'D': g_sim.keyD = 1; break;
                case VK_UP:    g_sim.keyUp = 1; break;
                case VK_DOWN:  g_sim.keyDown = 1; break;
                case VK_LEFT:  g_sim.keyLeft = 1; break;
                case VK_RIGHT: g_sim.keyRight = 1; break;
                case VK_SHIFT: g_sim.keyShift = 1; break;
                case VK_CONTROL: g_sim.keyCtrl = 1; break;

                case 'C':
                    g_sim.camMode = (CameraMode)((g_sim.camMode + 1) % CAM_COUNT);
                    break;
                case '1':
                    drone_drop_payload(1); /* Drop Medical Kit */
                    break;
                case '2':
                    drone_drop_payload(2); /* Drop Foam Suppressant */
                    break;
                case VK_SPACE:
                    drone_toggle_winch();
                    break;
                case 'L':
                    g_sim.drone.spotlightOn = !g_sim.drone.spotlightOn;
                    break;
                case 'T':
                    g_sim.drone.thermalMode = !g_sim.drone.thermalMode;
                    break;
                case 'M':
                    g_sim.showMinimap = !g_sim.showMinimap;
                    break;
                case 'H':
                    g_sim.showHelp = !g_sim.showHelp;
                    break;
                case 'P':
                    drone_toggle_autopilot();
                    break;
                case 'O':
                    g_sim.isPaused = !g_sim.isPaused;
                    break;
                case 'R':
                    reset_simulation(g_sim.mission.currentMission);
                    break;
                case VK_F1:
                    reset_simulation(1);
                    break;
                case VK_F2:
                    reset_simulation(2);
                    break;
                case VK_F3:
                    reset_simulation(3);
                    break;
                case VK_ESCAPE:
                    s_running = 0;
                    PostQuitMessage(0);
                    break;
            }
            return 0;

        case WM_KEYUP:
            switch (wParam) {
                case 'W': g_sim.keyW = 0; break;
                case 'S': g_sim.keyS = 0; break;
                case 'A': g_sim.keyA = 0; break;
                case 'D': g_sim.keyD = 0; break;
                case VK_UP:    g_sim.keyUp = 0; break;
                case VK_DOWN:  g_sim.keyDown = 0; break;
                case VK_LEFT:  g_sim.keyLeft = 0; break;
                case VK_RIGHT: g_sim.keyRight = 0; break;
                case VK_SHIFT: g_sim.keyShift = 0; break;
                case VK_CONTROL: g_sim.keyCtrl = 0; break;
            }
            return 0;

        case WM_LBUTTONDOWN:
            s_mouseDown = 1;
            s_lastMouseX = LOWORD(lParam);
            s_lastMouseY = HIWORD(lParam);
            return 0;

        case WM_LBUTTONUP:
            s_mouseDown = 0;
            return 0;

        case WM_MOUSEMOVE:
            if (s_mouseDown && g_sim.camMode == CAM_TACTICAL_ORBIT) {
                int curX = LOWORD(lParam);
                int curY = HIWORD(lParam);
                int dx = curX - s_lastMouseX;
                int dy = curY - s_lastMouseY;
                g_sim.orbitYaw += dx * 0.45f;
                g_sim.orbitPitch += dy * 0.35f;
                if (g_sim.orbitPitch > 85.0f) g_sim.orbitPitch = 85.0f;
                if (g_sim.orbitPitch < 5.0f)  g_sim.orbitPitch = 5.0f;
                s_lastMouseX = curX;
                s_lastMouseY = curY;
            }
            return 0;

        case WM_MOUSEWHEEL:
            if (g_sim.camMode == CAM_TACTICAL_ORBIT) {
                short zDelta = GET_WHEEL_DELTA_WPARAM(wParam);
                g_sim.orbitDist -= (float)zDelta * 0.05f;
                if (g_sim.orbitDist < 5.0f)  g_sim.orbitDist = 5.0f;
                if (g_sim.orbitDist > 160.0f) g_sim.orbitDist = 160.0f;
            }
            return 0;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    (void)hPrevInstance; (void)lpCmdLine;

    /* Register Window Class */
    WNDCLASSA wc = {0};
    wc.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = "DroneDisasterRescueSim";
    RegisterClassA(&wc);

    /* Center Window on Screen */
    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);
    int winX = (screenW - s_windowWidth) / 2;
    int winY = (screenH - s_windowHeight) / 2;

    s_hwnd = CreateWindowExA(
        0, "DroneDisasterRescueSim",
        "Interactive 3D Drone Disaster Rescue & Emergency Response Simulator (C / OpenGL)",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        winX, winY, s_windowWidth, s_windowHeight,
        NULL, NULL, hInstance, NULL
    );

    if (!s_hwnd) {
        MessageBoxA(NULL, "Failed to create OpenGL application window.", "Fatal Error", MB_ICONERROR);
        return 1;
    }

    /* Initialize Pixel Format & OpenGL Context */
    s_hdc = GetDC(s_hwnd);
    PIXELFORMATDESCRIPTOR pfd = {
        sizeof(PIXELFORMATDESCRIPTOR), 1,
        PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER,
        PFD_TYPE_RGBA, 32, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        24, 8, 0, PFD_MAIN_PLANE, 0, 0, 0, 0
    };
    int pixelFormat = ChoosePixelFormat(s_hdc, &pfd);
    SetPixelFormat(s_hdc, pixelFormat, &pfd);
    s_hglrc = wglCreateContext(s_hdc);
    wglMakeCurrent(s_hdc, s_hglrc);

    /* Initialize Simulator State */
    memset(&g_sim, 0, sizeof(SimState));
    g_sim.camMode = CAM_CHASE;
    g_sim.orbitDist = 35.0f;
    g_sim.orbitPitch = 30.0f;
    g_sim.orbitYaw = 0.0f;
    g_sim.showMinimap = 1;
    g_sim.showHelp = 0;
    g_sim.isPaused = 0;

    init_opengl();
    audio_init();
    reset_simulation(1);

    /* High Precision Performance Timer */
    LARGE_INTEGER freq, prevTime, curTime;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&prevTime);

    MSG msg;
    while (s_running) {
        while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                s_running = 0;
                break;
            }
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }

        if (!s_running) break;

        /* Delta Time Calculation */
        QueryPerformanceCounter(&curTime);
        float dt = (float)(curTime.QuadPart - prevTime.QuadPart) / (float)freq.QuadPart;
        prevTime = curTime;

        /* Clamp dt to avoid physics spiral */
        if (dt > 0.1f) dt = 0.1f;
        g_sim.deltaTime = dt;

        /* Simulation Update Loop */
        if (!g_sim.isPaused) {
            drone_update(&g_sim.drone, dt);
            disaster_update(dt);
            particles_update(dt);
            audio_update(dt);
        }

        /* 3D Scene & 2D HUD Rendering */
        render_scene();
        render_hud(s_windowWidth, s_windowHeight);

        SwapBuffers(s_hdc);

        /* Yield CPU briefly for ~60 FPS smooth timing */
        Sleep(1);
    }

    /* Cleanup Resources */
    wglMakeCurrent(NULL, NULL);
    wglDeleteContext(s_hglrc);
    ReleaseDC(s_hwnd, s_hdc);
    DestroyWindow(s_hwnd);

    return 0;
}

int main() {
    return WinMain(GetModuleHandle(NULL), NULL, GetCommandLineA(), SW_SHOW);
}
