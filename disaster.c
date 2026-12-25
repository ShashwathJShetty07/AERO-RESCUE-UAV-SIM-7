#include "drone_sim.h"

void disaster_init(int missionNum) {
    g_sim.mission.currentMission = missionNum;
    g_sim.mission.survivorsRescued = 0;
    g_sim.mission.firesExtinguished = 0;
    g_sim.mission.missionTime = 0.0f;
    g_sim.mission.missionComplete = 0;
    g_sim.mission.missionFailed = 0;
    g_sim.mission.score = 0;
    g_sim.mission.msgTimer = 4.0f;

    /* Reset supply drops */
    for (int i = 0; i < MAX_SUPPLY_DROPS; i++) {
        g_sim.supplyDrops[i].active = 0;
    }

    g_sim.survivorCount = 0;
    g_sim.fireCount = 0;

    if (missionNum == 1) {
        /* Mission 1: Flood Evacuation & Rooftop Airlift */
        strcpy(g_sim.mission.statusMsg, "MISSION 1: AIRLIFT 4 ROOFTOP SURVIVORS & DROP MED KITS");
        g_sim.mission.timeLimit = 360.0f; /* 6 Minutes */
        g_sim.isNight = 0;

        /* Place survivors on top of damaged buildings and rubble */
        int survivorsTarget = 4;
        for (int i = 1; i < g_sim.buildingCount && g_sim.survivorCount < survivorsTarget; i += 3) {
            Building *b = &g_sim.buildings[i];
            if (b->size.y > 6.0f && b->size.y < 35.0f) {
                Survivor s;
                s.pos = vec3_create(b->pos.x, b->pos.y + b->size.y, b->pos.z);
                s.status = (g_sim.survivorCount % 2 == 0) ? TRIAGE_CRITICAL : TRIAGE_SERIOUS;
                s.health = 100.0f;
                s.waveAnim = (float)(rand() % 100);
                s.isRooftop = 1;
                s.active = 1;
                snprintf(s.name, sizeof(s.name), "Survivor #%d", g_sim.survivorCount + 1);
                g_sim.survivors[g_sim.survivorCount++] = s;
                b->hasSurvivor = 1;
            }
        }
        g_sim.mission.survivorsRemaining = g_sim.survivorCount;
        g_sim.mission.firesRemaining = 0;

    } else if (missionNum == 2) {
        /* Mission 2: Inferno Suppression & Hazardous Fire Containment */
        strcpy(g_sim.mission.statusMsg, "MISSION 2: EXTINGUISH 3 ACTIVE INFERNO ZONES WITH FOAM");
        g_sim.mission.timeLimit = 300.0f; /* 5 Minutes */
        g_sim.isNight = 0;

        /* Create 3 fire zones on collapsed / damaged buildings */
        for (int i = 2; i < g_sim.buildingCount && g_sim.fireCount < 3; i += 5) {
            Building *b = &g_sim.buildings[i];
            FireZone fz;
            fz.pos = vec3_create(b->pos.x, b->pos.y + b->size.y * 0.5f, b->pos.z);
            fz.radius = 8.0f;
            fz.intensity = 1.0f;
            fz.active = 1;
            g_sim.fireZones[g_sim.fireCount++] = fz;
        }
        g_sim.mission.firesRemaining = g_sim.fireCount;
        g_sim.mission.survivorsRemaining = 0;

    } else {
        /* Mission 3: Night Thermal FLIR Search & Rescue */
        strcpy(g_sim.mission.statusMsg, "MISSION 3: NIGHT FLIR RESCUE - SEARCH FLOOD BASIN");
        g_sim.mission.timeLimit = 420.0f; /* 7 Minutes */
        g_sim.isNight = 1;
        g_sim.drone.spotlightOn = 1;

        /* Place survivors in flooded sector (X < -35) and on rooftops */
        Survivor s1 = { vec3_create(-45, g_sim.waterLevel + 0.3f, 20), TRIAGE_CRITICAL, 100.0f, 0, 0, 1, "Victim in Water" };
        Survivor s2 = { vec3_create(-60, g_sim.waterLevel + 0.3f, -30), TRIAGE_CRITICAL, 100.0f, 1.2f, 0, 1, "Flood Victim" };
        Survivor s3 = { vec3_create(-40, g_sim.waterLevel + 0.3f, -5), TRIAGE_SERIOUS, 100.0f, 2.4f, 0, 1, "Raft Survivor" };
        
        g_sim.survivors[g_sim.survivorCount++] = s1;
        g_sim.survivors[g_sim.survivorCount++] = s2;
        g_sim.survivors[g_sim.survivorCount++] = s3;

        g_sim.mission.survivorsRemaining = g_sim.survivorCount;
        g_sim.mission.firesRemaining = 0;
    }
}

void disaster_update(float dt) {
    if (g_sim.mission.missionComplete || g_sim.mission.missionFailed) return;

    g_sim.mission.missionTime += dt;
    g_sim.waterAnim += dt * 1.5f;

    if (g_sim.mission.msgTimer > 0.0f) {
        g_sim.mission.msgTimer -= dt;
    }

    /* Check time limit */
    if (g_sim.mission.missionTime >= g_sim.mission.timeLimit) {
        g_sim.mission.missionFailed = 1;
        strcpy(g_sim.mission.statusMsg, "MISSION FAILED: TIME EXPIRED!");
        audio_play_alarm();
        return;
    }

    /* Update Survivors */
    for (int i = 0; i < g_sim.survivorCount; i++) {
        Survivor *s = &g_sim.survivors[i];
        if (!s->active || s->status == TRIAGE_RESCUED) continue;

        s->waveAnim += dt * 5.0f;

        /* Health decay for critical patients (calm pace) */
        if (s->status == TRIAGE_CRITICAL) {
            s->health -= dt * 0.45f;
            if (s->health <= 0.0f) {
                s->health = 0.0f;
                s->active = 0;
                snprintf(g_sim.mission.statusMsg, sizeof(g_sim.mission.statusMsg), "CASUALTY: %s LOST TO INJURIES!", s->name);
                g_sim.mission.msgTimer = 3.5f;
                audio_play_alarm();
            }
        }

        /* Check Drone Winch rescue hoist proximity */
        if (g_sim.drone.winchActive && g_sim.drone.rescuedSurvivorIdx < 0) {
            Vec3 hookPos = g_sim.drone.pos;
            hookPos.y -= g_sim.drone.winchLength;

            if (vec3_dist(hookPos, s->pos) < 3.2f) {
                /* Hook survivor onto winch! */
                g_sim.drone.rescuedSurvivorIdx = i;
                snprintf(g_sim.mission.statusMsg, sizeof(g_sim.mission.statusMsg), "%s SECURED TO HOIST! RETURN TO BASE!", s->name);
                g_sim.mission.msgTimer = 4.0f;
                audio_play_success();
            }
        }
    }

    /* If survivor is hooked on drone winch, follow winch hook position */
    if (g_sim.drone.rescuedSurvivorIdx >= 0) {
        int idx = g_sim.drone.rescuedSurvivorIdx;
        Vec3 hookPos = g_sim.drone.pos;
        hookPos.y -= g_sim.drone.winchLength;
        g_sim.survivors[idx].pos = hookPos;

        /* Check if drone brought survivor to Base Helipad at (0, 14, 0) */
        Vec3 baseHelipad = vec3_create(0, 14.5f, 0);
        if (vec3_dist(g_sim.drone.pos, baseHelipad) < 8.0f && g_sim.drone.pos.y < 20.0f) {
            g_sim.survivors[idx].status = TRIAGE_RESCUED;
            g_sim.mission.survivorsRescued++;
            g_sim.mission.score += 500;
            g_sim.drone.rescuedSurvivorIdx = -1;
            g_sim.drone.winchActive = 0;
            g_sim.drone.winchLength = 0.0f;

            snprintf(g_sim.mission.statusMsg, sizeof(g_sim.mission.statusMsg), "SUCCESS! %s DELIVERED TO HOSPITAL!", g_sim.survivors[idx].name);
            g_sim.mission.msgTimer = 4.0f;
            audio_play_success();

            /* Check Mission 1 or 3 Completion */
            if (g_sim.mission.survivorsRescued >= g_sim.mission.survivorsRemaining) {
                g_sim.mission.missionComplete = 1;
                strcpy(g_sim.mission.statusMsg, "MISSION COMPLETE! ALL SURVIVORS RESCUED!");
                audio_play_success();
            }
        }
    }

    /* Update Fire Zones & Spawn Fire / Smoke Particles */
    for (int f = 0; f < g_sim.fireCount; f++) {
        FireZone *fz = &g_sim.fireZones[f];
        if (!fz->active) continue;

        /* Spawn flame particles */
        for (int p = 0; p < 2; p++) {
            float ox = ((rand() % 100) / 100.0f - 0.5f) * fz->radius * 0.8f;
            float oz = ((rand() % 100) / 100.0f - 0.5f) * fz->radius * 0.8f;
            Vec3 flamePos = vec3_create(fz->pos.x + ox, fz->pos.y, fz->pos.z + oz);
            Vec3 flameVel = vec3_create(((rand() % 100) / 100.0f - 0.5f) * 0.8f, 2.5f + (rand() % 50) * 0.05f, ((rand() % 100) / 100.0f - 0.5f) * 0.8f);
            Color4 flameCol = { 1.0f, 0.7f, 0.1f, 0.9f };
            particles_spawn(flamePos, flameVel, flameCol, 1.2f, 0.6f, 1);

            /* Spawn smoke plume */
            Vec3 smokePos = vec3_create(fz->pos.x + ox, fz->pos.y + 2.0f, fz->pos.z + oz);
            Vec3 smokeVel = vec3_create(0.4f, 2.0f, 0.3f);
            Color4 smokeCol = { 0.25f, 0.25f, 0.25f, 0.5f };
            particles_spawn(smokePos, smokeVel, smokeCol, 1.8f, 2.5f, 0);
        }
    }

    /* Update Supply Drops */
    for (int d = 0; d < MAX_SUPPLY_DROPS; d++) {
        SupplyDrop *drop = &g_sim.supplyDrops[d];
        if (!drop->active) continue;

        drop->timer += dt;

        /* Parachute deployment drag */
        if (drop->type == 1) {
            /* Medical kit with parachute */
            drop->vel.y = -3.2f; /* Terminal descent velocity */
            drop->pos = vec3_add(drop->pos, vec3_scale(drop->vel, dt));
        } else {
            /* Foam bomb - fast projectile */
            drop->vel.y -= 9.8f * dt;
            drop->pos = vec3_add(drop->pos, vec3_scale(drop->vel, dt));
        }

        /* Check collision with ground or buildings */
        float groundY = 0.0f;
        for (int b = 0; b < g_sim.buildingCount; b++) {
            Building *bld = &g_sim.buildings[b];
            float hx = bld->size.x * 0.5f;
            float hz = bld->size.z * 0.5f;
            if (drop->pos.x >= bld->pos.x - hx && drop->pos.x <= bld->pos.x + hx &&
                drop->pos.z >= bld->pos.z - hz && drop->pos.z <= bld->pos.z + hz) {
                if (bld->size.y > groundY && drop->pos.y <= bld->size.y + 0.5f) {
                    groundY = bld->size.y;
                }
            }
        }

        if (drop->pos.y <= groundY + 0.5f) {
            /* Impact! */
            drop->active = 0;

            if (drop->type == 1) {
                /* Medical kit impact: check proximity to survivors */
                for (int s = 0; s < g_sim.survivorCount; s++) {
                    Survivor *surv = &g_sim.survivors[s];
                    if (surv->active && surv->status != TRIAGE_RESCUED) {
                        if (vec3_dist(drop->pos, surv->pos) < 9.0f) {
                            surv->status = TRIAGE_STABLE;
                            surv->health = 100.0f;
                            g_sim.mission.score += 250;
                            snprintf(g_sim.mission.statusMsg, sizeof(g_sim.mission.statusMsg), "MED KIT DELIVERED! %s STABILIZED!", surv->name);
                            g_sim.mission.msgTimer = 4.0f;
                            audio_play_success();
                        }
                    }
                }
            } else if (drop->type == 2) {
                /* Foam suppressant bomb: spawn foam burst */
                for (int p = 0; p < 30; p++) {
                    Vec3 fVel = vec3_create(((rand() % 100) / 50.0f - 1.0f) * 6.0f,
                                            ((rand() % 100) / 100.0f) * 8.0f,
                                            ((rand() % 100) / 50.0f - 1.0f) * 6.0f);
                    Color4 fCol = { 0.85f, 0.95f, 1.0f, 0.8f };
                    particles_spawn(drop->pos, fVel, fCol, 1.8f, 1.4f, 2);
                }

                /* Check proximity to fire zones */
                for (int f = 0; f < g_sim.fireCount; f++) {
                    FireZone *fz = &g_sim.fireZones[f];
                    if (fz->active && vec3_dist(drop->pos, fz->pos) < fz->radius + 4.0f) {
                        fz->intensity -= 0.6f;
                        if (fz->intensity <= 0.05f) {
                            fz->active = 0;
                            g_sim.mission.firesExtinguished++;
                            g_sim.mission.score += 350;
                            strcpy(g_sim.mission.statusMsg, "FIRE EXTINGUISHED! BLAZE SUPPRESSED!");
                            g_sim.mission.msgTimer = 3.5f;
                            audio_play_success();

                            if (g_sim.mission.firesExtinguished >= g_sim.mission.firesRemaining) {
                                g_sim.mission.missionComplete = 1;
                                strcpy(g_sim.mission.statusMsg, "MISSION COMPLETE! ALL INFERNO ZONES EXTINGUISHED!");
                                audio_play_success();
                            }
                        }
                    }
                }
            }
        }
    }

    /* Update emergency vehicle lights */
    for (int v = 0; v < g_sim.vehicleCount; v++) {
        g_sim.vehicles[v].lightAnim += dt;
    }
}
