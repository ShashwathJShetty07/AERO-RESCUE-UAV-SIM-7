#include "drone_sim.h"

void drone_init(Drone *drone) {
    /* Start at Base Hospital Helipad */
    drone->pos = vec3_create(0.0f, 15.5f, 0.0f);
    drone->vel = vec3_create(0.0f, 0.0f, 0.0f);
    drone->acc = vec3_create(0.0f, 0.0f, 0.0f);
    drone->pitch = 0.0f;
    drone->roll = 0.0f;
    drone->yaw = 0.0f;
    drone->targetPitch = 0.0f;
    drone->targetRoll = 0.0f;
    drone->targetYaw = 0.0f;
    drone->throttle = 0.5f; /* Hover throttle */
    
    drone->rotorAngle = 0.0f;
    drone->rotorSpeed = 2500.0f;
    
    drone->battery = 100.0f;
    drone->batteryDrainRate = 0.015f;
    
    drone->spotlightOn = 0;
    drone->gimbalPitch = -25.0f;
    drone->thermalMode = 0;
    
    drone->medKits = 4;
    drone->foamBombs = 4;
    
    drone->winchActive = 0;
    drone->winchLength = 0.0f;
    drone->rescuedSurvivorIdx = -1;
    
    drone->collisionWarning = 0;
    drone->isGrounded = 0;

    drone->autopilotActive = 0;
    drone->autopilotTargetType = 0;
    drone->autopilotTargetIdx = -1;
    drone->autopilotTargetPos = vec3_create(0, 0, 0);
    strcpy(drone->autopilotStatus, "AUTOPILOT STANDBY");
    drone->autopilotTimer = 0.0f;
}

void drone_drop_payload(int type) {
    /* Find inactive supply drop slot */
    for (int i = 0; i < MAX_SUPPLY_DROPS; i++) {
        SupplyDrop *d = &g_sim.supplyDrops[i];
        if (!d->active) {
            if (type == 1 && g_sim.drone.medKits > 0) {
                /* Medical Kit */
                g_sim.drone.medKits--;
                d->pos = g_sim.drone.pos;
                d->vel = vec3_create(g_sim.drone.vel.x * 0.4f, -1.0f, g_sim.drone.vel.z * 0.4f);
                d->type = 1;
                d->active = 1;
                d->timer = 0.0f;
                audio_play_drop();
                strcpy(g_sim.mission.statusMsg, "MEDICAL AID KIT DEPLOYED!");
                g_sim.mission.msgTimer = 2.5f;
                return;
            } else if (type == 2 && g_sim.drone.foamBombs > 0) {
                /* Foam Fire Suppressant */
                g_sim.drone.foamBombs--;
                d->pos = g_sim.drone.pos;
                d->vel = vec3_create(g_sim.drone.vel.x * 0.5f, -3.0f, g_sim.drone.vel.z * 0.5f);
                d->type = 2;
                d->active = 1;
                d->timer = 0.0f;
                audio_play_drop();
                strcpy(g_sim.mission.statusMsg, "FOAM SUPPRESSANT BOMB RELEASED!");
                g_sim.mission.msgTimer = 2.5f;
                return;
            }
        }
    }
}

void drone_toggle_winch() {
    g_sim.drone.winchActive = !g_sim.drone.winchActive;
    if (g_sim.drone.winchActive) {
        strcpy(g_sim.mission.statusMsg, "RESCUE WINCH HOIST DEPLOYED!");
        audio_play_drop();
    } else {
        strcpy(g_sim.mission.statusMsg, "RESCUE WINCH RETRACTED");
    }
    g_sim.mission.msgTimer = 2.0f;
}

static float get_safe_altitude_at(float x, float z, float margin) {
    float maxTop = 0.0f;
    for (int i = 0; i < g_sim.buildingCount; i++) {
        Building *b = &g_sim.buildings[i];
        float hx = b->size.x * 0.5f + 3.0f;
        float hz = b->size.z * 0.5f + 3.0f;
        if (fabsf(x - b->pos.x) < hx && fabsf(z - b->pos.z) < hz) {
            if (b->size.y > maxTop) maxTop = b->size.y;
        }
    }
    float res = maxTop + margin;
    return (res > 15.5f) ? res : 15.5f;
}

static float get_path_clearance_alt(Vec3 startPos, Vec3 endPos, float targetSafeAlt) {
    float maxBuildingH = 0.0f;
    float dx = endPos.x - startPos.x;
    float dz = endPos.z - startPos.z;
    float lenSq = dx * dx + dz * dz;

    for (int i = 0; i < g_sim.buildingCount; i++) {
        Building *b = &g_sim.buildings[i];
        if (b->hasHelipad) continue;
        float t = 0.0f;
        if (lenSq > 0.001f) {
            t = ((b->pos.x - startPos.x) * dx + (b->pos.z - startPos.z) * dz) / lenSq;
            if (t < 0.0f) t = 0.0f;
            if (t > 1.0f) t = 1.0f;
        }
        float projX = startPos.x + t * dx;
        float projZ = startPos.z + t * dz;
        float distToPath = sqrtf((b->pos.x - projX) * (b->pos.x - projX) + (b->pos.z - projZ) * (b->pos.z - projZ));
        float radius = (b->size.x > b->size.z ? b->size.x : b->size.z) * 0.6f + 3.5f;
        if (distToPath < radius) {
            if (b->size.y > maxBuildingH) {
                maxBuildingH = b->size.y;
            }
        }
    }
    float safeCorridor = (maxBuildingH > 0.0f) ? (maxBuildingH + 7.0f) : 26.0f;
    return (safeCorridor > targetSafeAlt) ? safeCorridor : targetSafeAlt;
}

static void drone_select_best_target() {
    float minDist = 99999.0f;
    int found = 0;

    /* If carrying a rescued survivor, destination MUST be Base Helipad */
    if (g_sim.drone.rescuedSurvivorIdx >= 0) {
        g_sim.drone.autopilotTargetType = 3;
        g_sim.drone.autopilotTargetIdx = -1;
        g_sim.drone.autopilotTargetPos = vec3_create(0.0f, 15.5f, 0.0f);
        strcpy(g_sim.drone.autopilotStatus, "RETURNING TO HOSPITAL BASE HELIPAD");
        return;
    }

    /* Priority 1: Active fire zones */
    for (int f = 0; f < g_sim.fireCount; f++) {
        if (g_sim.fireZones[f].active) {
            float d = vec3_dist(g_sim.drone.pos, g_sim.fireZones[f].pos);
            if (d < minDist) {
                minDist = d;
                g_sim.drone.autopilotTargetType = 1;
                g_sim.drone.autopilotTargetIdx = f;
                g_sim.drone.autopilotTargetPos = g_sim.fireZones[f].pos;
                snprintf(g_sim.drone.autopilotStatus, sizeof(g_sim.drone.autopilotStatus), "INTERVENING AT INFERNO #%d", f + 1);
                found = 1;
            }
        }
    }

    /* Priority 2: Critical / Active survivors */
    if (!found) {
        for (int s = 0; s < g_sim.survivorCount; s++) {
            if (g_sim.survivors[s].active && g_sim.survivors[s].status != TRIAGE_RESCUED) {
                float d = vec3_dist(g_sim.drone.pos, g_sim.survivors[s].pos);
                if (g_sim.survivors[s].status == TRIAGE_CRITICAL) d *= 0.6f;
                if (d < minDist) {
                    minDist = d;
                    g_sim.drone.autopilotTargetType = 2;
                    g_sim.drone.autopilotTargetIdx = s;
                    g_sim.drone.autopilotTargetPos = g_sim.survivors[s].pos;
                    snprintf(g_sim.drone.autopilotStatus, sizeof(g_sim.drone.autopilotStatus), "DISPATCHING TO %s", g_sim.survivors[s].name);
                    found = 1;
                }
            }
        }
    }

    /* Priority 3: Return to Hospital Base Helipad */
    if (!found) {
        g_sim.drone.autopilotTargetType = 3;
        g_sim.drone.autopilotTargetIdx = -1;
        g_sim.drone.autopilotTargetPos = vec3_create(0.0f, 15.5f, 0.0f);
        strcpy(g_sim.drone.autopilotStatus, "RETURNING TO HOSPITAL BASE HELIPAD");
    }
}

void drone_toggle_autopilot() {
    g_sim.drone.autopilotActive = !g_sim.drone.autopilotActive;
    if (g_sim.drone.autopilotActive) {
        drone_select_best_target();
        g_sim.drone.autopilotTimer = 0.0f;
        strcpy(g_sim.mission.statusMsg, "AI AUTOPILOT ENGAGED!");
        g_sim.mission.msgTimer = 3.0f;
        audio_play_success();
    } else {
        strcpy(g_sim.mission.statusMsg, "AUTOPILOT DISENGAGED (MANUAL MODE)");
        g_sim.mission.msgTimer = 2.0f;
    }
}

void drone_update_autopilot(float dt) {
    Drone *drone = &g_sim.drone;
    if (!drone->autopilotActive) return;

    /* Validate current target */
    if (drone->autopilotTargetType == 1) {
        if (!g_sim.fireZones[drone->autopilotTargetIdx].active) {
            drone_select_best_target();
        }
    } else if (drone->autopilotTargetType == 2) {
        if (!g_sim.survivors[drone->autopilotTargetIdx].active || g_sim.survivors[drone->autopilotTargetIdx].status == TRIAGE_RESCUED) {
            drone_select_best_target();
        }
    }

    float dx = drone->autopilotTargetPos.x - drone->pos.x;
    float dz = drone->autopilotTargetPos.z - drone->pos.z;
    float dist2D = sqrtf(dx * dx + dz * dz);

    /* Heading guidance: smooth yaw towards target */
    float desiredYaw = atan2f(dx, dz) * RAD2DEG;
    float yawDiff = desiredYaw - drone->yaw;
    while (yawDiff > 180.0f) yawDiff -= 360.0f;
    while (yawDiff < -180.0f) yawDiff += 360.0f;
    float turnRate = (dist2D > 2.5f) ? 85.0f : 45.0f;
    float maxTurn = turnRate * dt;
    if (yawDiff > maxTurn) yawDiff = maxTurn;
    if (yawDiff < -maxTurn) yawDiff = -maxTurn;
    drone->yaw += yawDiff;
    if (drone->yaw >= 360.0f) drone->yaw -= 360.0f;
    if (drone->yaw < 0.0f)    drone->yaw += 360.0f;

    /* Altitude clearance guidance */
    float targetSafeAlt = 26.0f;
    if (drone->autopilotTargetType == 1) {
        targetSafeAlt = get_safe_altitude_at(drone->autopilotTargetPos.x, drone->autopilotTargetPos.z, 7.5f);
    } else if (drone->autopilotTargetType == 2) {
        targetSafeAlt = get_safe_altitude_at(drone->autopilotTargetPos.x, drone->autopilotTargetPos.z, 4.8f);
    } else if (drone->autopilotTargetType == 3) {
        targetSafeAlt = (dist2D < 4.0f) ? 15.5f : 24.0f;
    }

    float corridorAlt = get_path_clearance_alt(drone->pos, drone->autopilotTargetPos, targetSafeAlt);
    float desiredAlt = targetSafeAlt;
    if (dist2D > 14.0f) {
        desiredAlt = corridorAlt;
    } else if (dist2D > 3.2f) {
        float blend = (dist2D - 3.2f) / 10.8f;
        desiredAlt = targetSafeAlt + (corridorAlt - targetSafeAlt) * blend;
    }

    /* PD Altitude Controller with tilt feedforward */
    float tiltCos = cosf(drone->pitch * DEG2RAD) * cosf(drone->roll * DEG2RAD);
    if (tiltCos < 0.65f) tiltCos = 0.65f;
    float hoverThrottle = (9.81f / 16.5f) / tiltCos;
    float throttleDelta = (desiredAlt - drone->pos.y) * 0.10f - drone->vel.y * 0.15f;
    drone->throttle = hoverThrottle + throttleDelta;
    if (drone->throttle < 0.18f) drone->throttle = 0.18f;
    if (drone->throttle > 0.92f) drone->throttle = 0.92f;

    /* Horizontal PD velocity controller in body frame */
    float radYaw = drone->yaw * DEG2RAD;
    float fwdX = sinf(radYaw);
    float fwdZ = cosf(radYaw);
    float rightX = cosf(radYaw);
    float rightZ = -sinf(radYaw);

    float fwdVel = drone->vel.x * fwdX + drone->vel.z * fwdZ;
    float rightVel = drone->vel.x * rightX + drone->vel.z * rightZ;

    float headingCos = cosf(yawDiff * DEG2RAD);
    if (headingCos < 0.0f) headingCos = 0.0f;

    float verticalClearanceNeeded = desiredAlt - drone->pos.y;
    float climbSpeedCap = (verticalClearanceNeeded > 6.0f) ? 4.0f : 13.0f;

    if (dist2D > 14.0f) {
        float desiredSpeed = (13.0f < climbSpeedCap ? 13.0f : climbSpeedCap) * headingCos;
        drone->targetPitch = (desiredSpeed - fwdVel) * 1.6f;
        if (drone->targetPitch < -6.0f) drone->targetPitch = -6.0f;
        if (drone->targetPitch > 14.0f) drone->targetPitch = 14.0f;
        drone->targetRoll = -rightVel * 1.8f;
        if (drone->targetRoll < -6.0f) drone->targetRoll = -6.0f;
        if (drone->targetRoll > 6.0f)  drone->targetRoll = 6.0f;
    } else if (dist2D > 3.5f) {
        float desiredSpeed = (dist2D * 0.45f) * headingCos;
        if (desiredSpeed > 5.5f) desiredSpeed = 5.5f;
        drone->targetPitch = (desiredSpeed - fwdVel) * 2.0f;
        if (drone->targetPitch < -9.0f) drone->targetPitch = -9.0f;
        if (drone->targetPitch > 10.0f) drone->targetPitch = 10.0f;
        drone->targetRoll = -rightVel * 2.2f;
        if (drone->targetRoll < -6.0f) drone->targetRoll = -6.0f;
        if (drone->targetRoll > 6.0f)  drone->targetRoll = 6.0f;
    } else {
        /* Station-keeping / Hover Lock */
        float localZ = dx * fwdX + dz * fwdZ;
        float localX = dx * rightX + dz * rightZ;
        drone->targetPitch = localZ * 2.0f - fwdVel * 2.4f;
        if (drone->targetPitch < -8.0f) drone->targetPitch = -8.0f;
        if (drone->targetPitch > 8.0f)  drone->targetPitch = 8.0f;
        drone->targetRoll = localX * 2.0f - rightVel * 2.4f;
        if (drone->targetRoll < -8.0f) drone->targetRoll = -8.0f;
        if (drone->targetRoll > 8.0f)  drone->targetRoll = 8.0f;

        drone->vel.x *= (1.0f - 0.70f * dt);
        drone->vel.z *= (1.0f - 0.70f * dt);

        /* Autonomous actions */
        drone->autopilotTimer += dt;
        if (drone->autopilotTargetType == 1) {
            if (drone->autopilotTimer >= 0.8f && drone->foamBombs > 0) {
                drone->autopilotTimer = 0.0f;
                drone_drop_payload(2);
            }
        } else if (drone->autopilotTargetType == 2) {
            if (drone->rescuedSurvivorIdx < 0) {
                if (!drone->winchActive) drone_toggle_winch();
                if (g_sim.survivors[drone->autopilotTargetIdx].status == TRIAGE_CRITICAL && drone->medKits > 0 && drone->autopilotTimer >= 0.5f && drone->autopilotTimer < 1.0f) {
                    drone_drop_payload(1);
                }
            } else {
                /* Survivor hooked! Dispatch to Base Helipad */
                drone->autopilotTargetType = 3;
                drone->autopilotTargetIdx = -1;
                drone->autopilotTargetPos = vec3_create(0.0f, 15.5f, 0.0f);
                strcpy(drone->autopilotStatus, "SURVIVOR SECURED! RETURNING TO HOSPITAL HELIPAD");
                drone->autopilotTimer = 0.0f;
            }
        } else if (drone->autopilotTargetType == 3) {
            if (drone->rescuedSurvivorIdx < 0) {
                /* Survivor was offloaded. Re-target next casualty if any remain */
                if (drone->autopilotTimer >= 1.2f) {
                    drone->autopilotTimer = 0.0f;
                    drone_select_best_target();
                }
            }
        }
    }
}

void drone_update(Drone *drone, float dt) {
    if (drone->battery <= 0.0f) {
        /* Dead battery - freefall */
        drone->throttle = 0.0f;
        drone->vel.y -= 9.8f * dt;
        drone->pos = vec3_add(drone->pos, vec3_scale(drone->vel, dt));
        if (drone->pos.y < 0.5f) drone->pos.y = 0.5f;
        return;
    }

    /* Battery consumption */
    float drain = drone->batteryDrainRate * dt;
    if (drone->throttle > 0.6f) drain *= 1.8f;
    if (drone->spotlightOn) drain *= 1.25f;
    drone->battery -= drain;
    if (drone->battery < 0.0f) drone->battery = 0.0f;

    /* Handle Inputs */
    float pitchInput = 0.0f;
    float rollInput = 0.0f;
    float yawInput = 0.0f;
    float throttleInput = 0.0f;

    if (g_sim.keyW) pitchInput += 1.0f;   /* Pitch forward */
    if (g_sim.keyS) pitchInput -= 1.0f;   /* Pitch backward */
    if (g_sim.keyA) rollInput -= 1.0f;    /* Bank left */
    if (g_sim.keyD) rollInput += 1.0f;    /* Bank right */

    if (g_sim.keyLeft)  yawInput -= 1.0f; /* Turn left */
    if (g_sim.keyRight) yawInput += 1.0f; /* Turn right */

    if (g_sim.keyShift || g_sim.keyUp)   throttleInput += 1.0f; /* Ascend */
    if (g_sim.keyCtrl  || g_sim.keyDown) throttleInput -= 1.0f; /* Descend */

    /* Manual pilot override check */
    int hasManualInput = (pitchInput != 0.0f || rollInput != 0.0f || yawInput != 0.0f || throttleInput != 0.0f);
    if (hasManualInput && drone->autopilotActive) {
        drone->autopilotActive = 0;
        strcpy(g_sim.mission.statusMsg, "AUTOPILOT OVERRIDE (MANUAL MODE)");
        g_sim.mission.msgTimer = 2.0f;
    }

    if (drone->autopilotActive) {
        drone_update_autopilot(dt);
    } else {
        /* Target attitude - gentle, controlled tilt for smooth flight */
        float maxTilt = 14.0f;
        drone->targetPitch = pitchInput * maxTilt;
        drone->targetRoll  = rollInput * maxTilt;

        /* Heading Yaw rotation (smooth, steady turn rate) */
        float yawSpeed = 42.0f; /* deg/sec */
        drone->yaw += yawInput * yawSpeed * dt;
        if (drone->yaw >= 360.0f) drone->yaw -= 360.0f;
        if (drone->yaw < 0.0f)    drone->yaw += 360.0f;

        /* Throttle update */
        float throttleSensitivity = 0.65f;
        drone->throttle += throttleInput * throttleSensitivity * dt;
        if (drone->throttle < 0.0f) drone->throttle = 0.0f;
        if (drone->throttle > 1.0f) drone->throttle = 1.0f;
    }

    /* Smooth attitude interpolation (flight stabilization controller) */
    float responseRate = 6.0f;
    drone->pitch += (drone->targetPitch - drone->pitch) * responseRate * dt;
    drone->roll  += (drone->targetRoll - drone->roll)   * responseRate * dt;

    /* Rotor RPM */
    drone->rotorSpeed = 1200.0f + drone->throttle * 2800.0f;
    drone->rotorAngle += drone->rotorSpeed * dt;
    if (drone->rotorAngle >= 360.0f) drone->rotorAngle -= 360.0f;

    /* 6-DOF Aerodynamics & Thrust */
    float gravity = 9.81f;
    float maxThrustAcc = 16.5f; /* m/s^2 at full throttle */
    float currentThrust = drone->throttle * maxThrustAcc;

    /* Pitch and Roll into directional vectors */
    float radYaw = drone->yaw * DEG2RAD;
    float radPitch = drone->pitch * DEG2RAD;
    float radRoll = drone->roll * DEG2RAD;

    /* Forward direction in world space */
    float forwardX = sinf(radYaw);
    float forwardZ = cosf(radYaw);
    /* Right direction in world space */
    float rightX = cosf(radYaw);
    float rightZ = -sinf(radYaw);

    /* Horizontal accelerations from tilted rotor disc (scaled for calm, steady cruising speed) */
    float speedDamp = 0.60f;
    float accX = (forwardX * sinf(radPitch) + rightX * sinf(radRoll)) * currentThrust * speedDamp;
    float accZ = (forwardZ * sinf(radPitch) + rightZ * sinf(radRoll)) * currentThrust * speedDamp;
    float accY = (cosf(radPitch) * cosf(radRoll)) * currentThrust - gravity;

    /* Velocity update with smooth aerodynamic drag */
    float dragCoeff = 0.80f;
    drone->vel.x += accX * dt;
    drone->vel.y += accY * dt;
    drone->vel.z += accZ * dt;

    drone->vel.x -= drone->vel.x * dragCoeff * dt;
    drone->vel.y -= drone->vel.y * (dragCoeff * 0.35f) * dt;
    drone->vel.z -= drone->vel.z * dragCoeff * dt;

    /* Position update */
    drone->pos = vec3_add(drone->pos, vec3_scale(drone->vel, dt));

    /* Ground & World Boundary Clamping */
    float minAltitude = 0.6f;
    if (drone->pos.y <= minAltitude) {
        drone->pos.y = minAltitude;
        if (drone->vel.y < 0.0f) drone->vel.y = 0.0f;
        drone->isGrounded = 1;
    } else {
        drone->isGrounded = 0;
    }

    float worldHalf = CITY_SIZE * 0.48f;
    if (drone->pos.x < -worldHalf) { drone->pos.x = -worldHalf; drone->vel.x = 0; }
    if (drone->pos.x >  worldHalf) { drone->pos.x =  worldHalf; drone->vel.x = 0; }
    if (drone->pos.z < -worldHalf) { drone->pos.z = -worldHalf; drone->vel.z = 0; }
    if (drone->pos.z >  worldHalf) { drone->pos.z =  worldHalf; drone->vel.z = 0; }

    /* Winch Extension / Retraction */
    if (drone->winchActive) {
        if (drone->winchLength < 16.0f) {
            drone->winchLength += 5.0f * dt;
        }
    } else {
        if (drone->winchLength > 0.0f) {
            drone->winchLength -= 7.0f * dt;
            if (drone->winchLength < 0.0f) drone->winchLength = 0.0f;
        }
    }

    /* Building Collision Detection & Proximity Warning */
    drone->collisionWarning = 0;
    float droneRadius = 1.6f;

    for (int i = 0; i < g_sim.buildingCount; i++) {
        Building *b = &g_sim.buildings[i];
        float hx = b->size.x * 0.5f;
        float hz = b->size.z * 0.5f;
        float topY = b->size.y;

        /* Proximity warning sphere */
        float distToCenter = vec3_dist(drone->pos, vec3_create(b->pos.x, topY * 0.5f, b->pos.z));
        if (distToCenter < (hx + hz) * 0.5f + 4.0f) {
            drone->collisionWarning = 1;
        }

        /* AABB Collision Box */
        if (drone->pos.x >= b->pos.x - hx - droneRadius &&
            drone->pos.x <= b->pos.x + hx + droneRadius &&
            drone->pos.z >= b->pos.z - hz - droneRadius &&
            drone->pos.z <= b->pos.z + hz + droneRadius &&
            drone->pos.y <= topY + 0.2f && drone->pos.y >= 0.0f) {
            
            /* Check if landing on rooftop */
            if (drone->pos.y >= topY - 1.0f && drone->vel.y <= 0.0f) {
                drone->pos.y = topY + 0.6f;
                drone->vel.y = 0.0f;
                drone->isGrounded = 1;
            } else {
                /* Deflect off building sides */
                float pushX = (drone->pos.x > b->pos.x) ? 1.0f : -1.0f;
                float pushZ = (drone->pos.z > b->pos.z) ? 1.0f : -1.0f;
                drone->pos.x += pushX * 0.8f;
                drone->pos.z += pushZ * 0.8f;
                drone->vel.x *= -0.3f;
                drone->vel.z *= -0.3f;
                audio_play_alarm();
            }
        }
    }

    /* Rotor Downwash Dust Particles when near ground or roof */
    if (drone->pos.y < 8.0f && drone->throttle > 0.4f) {
        for (int p = 0; p < 2; p++) {
            float angle = (float)(rand() % 360) * DEG2RAD;
            float speed = 2.5f + (rand() % 40) * 0.1f;
            Vec3 dPos = vec3_create(drone->pos.x + cosf(angle) * 0.8f, 0.2f, drone->pos.z + sinf(angle) * 0.8f);
            Vec3 dVel = vec3_create(cosf(angle) * speed, 0.4f, sinf(angle) * speed);
            Color4 dCol = { 0.6f, 0.55f, 0.45f, 0.35f };
            particles_spawn(dPos, dVel, dCol, 0.8f, 0.6f, 3);
        }
    }
}
