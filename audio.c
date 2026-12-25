#include "drone_sim.h"

/* Audio flags and timers */
static float s_audioTimer = 0.0f;
static float s_alarmTimer = 0.0f;

void audio_init() {
    s_audioTimer = 0.0f;
    s_alarmTimer = 0.0f;
}

void audio_play_drop() {
    /* Fast frequency chirp for mechanical payload release */
    Beep(880, 45);
    Beep(660, 45);
}

void audio_play_success() {
    /* Uplifting arpeggio for rescue success (C5 -> E5 -> G5) */
    Beep(523, 70);
    Beep(659, 70);
    Beep(784, 120);
}

void audio_play_alarm() {
    /* Urgent alert beep */
    Beep(1200, 80);
}

void audio_update(float dt) {
    s_audioTimer += dt;
    s_alarmTimer += dt;

    /* Proximity collision warning or low battery alarm periodic beep */
    if (g_sim.drone.collisionWarning || g_sim.drone.battery < 20.0f) {
        if (s_alarmTimer > 1.2f) {
            s_alarmTimer = 0.0f;
            Beep(g_sim.drone.collisionWarning ? 1400 : 900, 60);
        }
    }
}
