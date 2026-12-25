#ifndef DRONE_SIM_H
#define DRONE_SIM_H

#include <windows.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define DEG2RAD (M_PI / 180.0f)
#define RAD2DEG (180.0f / M_PI)

/* World & Simulation Constants */
#define CITY_SIZE            240.0f
#define CITY_GRID_CELLS      12
#define MAX_BUILDINGS        80
#define MAX_SURVIVORS        16
#define MAX_FIRE_ZONES       12
#define MAX_SUPPLY_DROPS     24
#define MAX_PARTICLES        1200
#define MAX_AMBULANCES       8

/* Camera Modes */
typedef enum {
    CAM_CHASE = 0,       /* 3rd-person trailing chase camera */
    CAM_FPV,             /* First-person drone nose camera */
    CAM_THERMAL_DOWN,    /* Downward-looking rescue FLIR camera */
    CAM_TACTICAL_ORBIT,  /* God-eye free orbit / overview camera */
    CAM_COUNT
} CameraMode;

/* Triage Health Status */
typedef enum {
    TRIAGE_CRITICAL = 0, /* Red: Needs immediate medical kit */
    TRIAGE_SERIOUS,      /* Yellow: Stranded, requires rescue */
    TRIAGE_STABLE,       /* Green: Safe / Stabilized */
    TRIAGE_RESCUED       /* White: Airlifted to base */
} TriageStatus;

/* Vector3 Data Structure */
typedef struct {
    float x, y, z;
} Vec3;

/* Color RGBA */
typedef struct {
    float r, g, b, a;
} Color4;

/* 3D Particle Structure */
typedef struct {
    Vec3 pos;
    Vec3 vel;
    Color4 color;
    float size;
    float life;
    float maxLife;
    int type; /* 0: Smoke, 1: Fire, 2: Water/Foam, 3: Dust, 4: Spark/Flare */
    int active;
} Particle;

/* Drone State Structure (6-DOF) */
typedef struct {
    Vec3 pos;             /* World position (x, y=altitude, z) */
    Vec3 vel;             /* Velocity vector (m/s) */
    Vec3 acc;             /* Acceleration vector */
    float pitch;          /* Pitch angle in degrees (tilt nose up/down) */
    float roll;           /* Roll angle in degrees (tilt bank left/right) */
    float yaw;            /* Heading angle in degrees (0 = North, 90 = East) */
    float targetPitch;
    float targetRoll;
    float targetYaw;
    float throttle;       /* Lift throttle [0.0 - 1.0] */
    
    float rotorAngle;     /* Animation angle for spinning propellers */
    float rotorSpeed;     /* Current RPM factor */
    
    float battery;        /* 0.0 - 100.0 percent */
    float batteryDrainRate;
    
    int spotlightOn;      /* Gimbal spotlight toggle */
    float gimbalPitch;    /* Gimbal tilt angle (-90 down to 20 up) */
    
    int thermalMode;      /* FLIR thermal vision toggle */
    
    int medKits;          /* Medical supply kit inventory */
    int foamBombs;        /* Fire suppressant foam bomb inventory */
    
    /* Winch Hoist for Survivor Rescue */
    int winchActive;
    float winchLength;    /* Current cable extension */
    int rescuedSurvivorIdx;
    
    int collisionWarning;
    int isGrounded;

    /* Autonomous AI Autopilot System */
    int autopilotActive;
    int autopilotTargetType; /* 0: None, 1: Fire, 2: Survivor, 3: Base Helipad */
    int autopilotTargetIdx;
    Vec3 autopilotTargetPos;
    char autopilotStatus[64];
    float autopilotTimer;
} Drone;

/* Supply Drop / Parachute Item */
typedef struct {
    Vec3 pos;
    Vec3 vel;
    int type;             /* 1: Medical Kit, 2: Foam Suppressant */
    int active;
    float parachuteOpen;
    float timer;
} SupplyDrop;

/* Survivor Structure */
typedef struct {
    Vec3 pos;
    TriageStatus status;
    float health;         /* 100.0 down to 0.0 (decay if critical) */
    float waveAnim;       /* Arm wave animation cycle */
    int isRooftop;
    int active;
    char name[32];
} Survivor;

/* Fire Hazard Zone */
typedef struct {
    Vec3 pos;
    float radius;
    float intensity;      /* 1.0 = raging, 0.0 = extinguished */
    int active;
} FireZone;

/* Building Structure */
typedef struct {
    Vec3 pos;
    Vec3 size;            /* Width (x), Height (y), Depth (z) */
    Color4 color;
    int isCollapsed;
    float tiltAngle;      /* For damaged/leaning structures */
    int hasHelipad;
    int hasSurvivor;
} Building;

/* Emergency Vehicle */
typedef struct {
    Vec3 pos;
    float rot;
    int type;             /* 0: Ambulance, 1: Fire Engine */
    float lightAnim;
} EmergencyVehicle;

/* Mission System State */
typedef struct {
    int currentMission;   /* 1: Flood Rescue, 2: Fire Extinguish, 3: Night Thermal Search */
    int survivorsRemaining;
    int survivorsRescued;
    int firesRemaining;
    int firesExtinguished;
    float missionTime;
    float timeLimit;
    int score;
    int missionComplete;
    int missionFailed;
    char statusMsg[128];
    float msgTimer;
} MissionState;

/* Simulator Context */
typedef struct {
    Drone drone;
    CameraMode camMode;
    Vec3 camPos;
    Vec3 camTarget;
    float orbitDist;
    float orbitPitch;
    float orbitYaw;
    
    Building buildings[MAX_BUILDINGS];
    int buildingCount;
    
    Survivor survivors[MAX_SURVIVORS];
    int survivorCount;
    
    FireZone fireZones[MAX_FIRE_ZONES];
    int fireCount;
    
    SupplyDrop supplyDrops[MAX_SUPPLY_DROPS];
    
    Particle particles[MAX_PARTICLES];
    
    EmergencyVehicle vehicles[MAX_AMBULANCES];
    int vehicleCount;
    
    MissionState mission;
    
    float waterLevel;
    float waterAnim;
    
    int isNight;
    int showHelp;
    int showMinimap;
    int isPaused;
    
    /* Control states */
    int keyW, keyS, keyA, keyD;
    int keyUp, keyDown, keyLeft, keyRight;
    int keyShift, keyCtrl;
    int keySpace;
    
    float deltaTime;
} SimState;

extern SimState g_sim;

/* Function Declarations */

/* Math functions */
Vec3 vec3_create(float x, float y, float z);
Vec3 vec3_add(Vec3 a, Vec3 b);
Vec3 vec3_sub(Vec3 a, Vec3 b);
Vec3 vec3_scale(Vec3 v, float s);
float vec3_len(Vec3 v);
Vec3 vec3_norm(Vec3 v);
float vec3_dist(Vec3 a, Vec3 b);
float vec3_dot(Vec3 a, Vec3 b);
Vec3 vec3_cross(Vec3 a, Vec3 b);

/* Drone functions */
void drone_init(Drone *drone);
void drone_update(Drone *drone, float dt);
void drone_drop_payload(int type);
void drone_toggle_winch();
void drone_toggle_autopilot();
void drone_update_autopilot(float dt);

/* City & Environment */
void city_init();
void city_draw();

/* Disaster Simulation */
void disaster_init(int missionNum);
void disaster_update(float dt);

/* Particle System */
void particles_init();
void particles_update(float dt);
void particles_spawn(Vec3 pos, Vec3 vel, Color4 col, float size, float life, int type);
void particles_draw();

/* Render Pipeline */
void render_scene();
void render_drone(const Drone *drone);
void render_hud(int screenWidth, int screenHeight);

/* Audio System */
void audio_init();
void audio_update(float dt);
void audio_play_drop();
void audio_play_success();
void audio_play_alarm();

#endif /* DRONE_SIM_H */
