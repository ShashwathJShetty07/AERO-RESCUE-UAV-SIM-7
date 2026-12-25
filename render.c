#include "drone_sim.h"

/* Simple vector font drawing routine for HUD */
static void draw_char(char c, float x, float y, float scale) {
    glBegin(GL_LINES);
    switch (c) {
        case '0':
            glVertex2f(x, y); glVertex2f(x + scale, y);
            glVertex2f(x + scale, y); glVertex2f(x + scale, y + scale * 1.6f);
            glVertex2f(x + scale, y + scale * 1.6f); glVertex2f(x, y + scale * 1.6f);
            glVertex2f(x, y + scale * 1.6f); glVertex2f(x, y);
            glVertex2f(x, y); glVertex2f(x + scale, y + scale * 1.6f);
            break;
        case '1':
            glVertex2f(x + scale * 0.5f, y); glVertex2f(x + scale * 0.5f, y + scale * 1.6f);
            glVertex2f(x + scale * 0.2f, y + scale * 0.4f); glVertex2f(x + scale * 0.5f, y);
            break;
        case '2':
            glVertex2f(x, y); glVertex2f(x + scale, y);
            glVertex2f(x + scale, y); glVertex2f(x + scale, y + scale * 0.8f);
            glVertex2f(x + scale, y + scale * 0.8f); glVertex2f(x, y + scale * 0.8f);
            glVertex2f(x, y + scale * 0.8f); glVertex2f(x, y + scale * 1.6f);
            glVertex2f(x, y + scale * 1.6f); glVertex2f(x + scale, y + scale * 1.6f);
            break;
        case '3':
            glVertex2f(x, y); glVertex2f(x + scale, y);
            glVertex2f(x + scale, y); glVertex2f(x + scale, y + scale * 1.6f);
            glVertex2f(x, y + scale * 0.8f); glVertex2f(x + scale, y + scale * 0.8f);
            glVertex2f(x, y + scale * 1.6f); glVertex2f(x, y + scale * 1.6f);
            break;
        case '4':
            glVertex2f(x, y); glVertex2f(x, y + scale * 0.8f);
            glVertex2f(x, y + scale * 0.8f); glVertex2f(x + scale, y + scale * 0.8f);
            glVertex2f(x + scale, y); glVertex2f(x + scale, y + scale * 1.6f);
            break;
        case '5':
            glVertex2f(x + scale, y); glVertex2f(x, y);
            glVertex2f(x, y); glVertex2f(x, y + scale * 0.8f);
            glVertex2f(x, y + scale * 0.8f); glVertex2f(x + scale, y + scale * 0.8f);
            glVertex2f(x + scale, y + scale * 0.8f); glVertex2f(x + scale, y + scale * 1.6f);
            glVertex2f(x + scale, y + scale * 1.6f); glVertex2f(x, y + scale * 1.6f);
            break;
        case '6':
            glVertex2f(x + scale, y); glVertex2f(x, y);
            glVertex2f(x, y); glVertex2f(x, y + scale * 1.6f);
            glVertex2f(x, y + scale * 1.6f); glVertex2f(x + scale, y + scale * 1.6f);
            glVertex2f(x + scale, y + scale * 1.6f); glVertex2f(x + scale, y + scale * 0.8f);
            glVertex2f(x + scale, y + scale * 0.8f); glVertex2f(x, y + scale * 0.8f);
            break;
        case '7':
            glVertex2f(x, y); glVertex2f(x + scale, y);
            glVertex2f(x + scale, y); glVertex2f(x + scale * 0.2f, y + scale * 1.6f);
            break;
        case '8':
            glVertex2f(x, y); glVertex2f(x + scale, y);
            glVertex2f(x + scale, y); glVertex2f(x + scale, y + scale * 1.6f);
            glVertex2f(x + scale, y + scale * 1.6f); glVertex2f(x, y + scale * 1.6f);
            glVertex2f(x, y + scale * 1.6f); glVertex2f(x, y);
            glVertex2f(x, y + scale * 0.8f); glVertex2f(x + scale, y + scale * 0.8f);
            break;
        case '9':
            glVertex2f(x, y + scale * 0.8f); glVertex2f(x + scale, y + scale * 0.8f);
            glVertex2f(x, y); glVertex2f(x, y + scale * 0.8f);
            glVertex2f(x, y); glVertex2f(x + scale, y);
            glVertex2f(x + scale, y); glVertex2f(x + scale, y + scale * 1.6f);
            break;
        case ':':
            glVertex2f(x + scale * 0.5f, y + scale * 0.4f); glVertex2f(x + scale * 0.5f, y + scale * 0.5f);
            glVertex2f(x + scale * 0.5f, y + scale * 1.1f); glVertex2f(x + scale * 0.5f, y + scale * 1.2f);
            break;
        case '%':
            glVertex2f(x + scale, y); glVertex2f(x, y + scale * 1.6f);
            glVertex2f(x + scale * 0.2f, y + scale * 0.3f); glVertex2f(x + scale * 0.3f, y + scale * 0.3f);
            glVertex2f(x + scale * 0.7f, y + scale * 1.3f); glVertex2f(x + scale * 0.8f, y + scale * 1.3f);
            break;
        case '-':
            glVertex2f(x, y + scale * 0.8f); glVertex2f(x + scale, y + scale * 0.8f);
            break;
        case '.':
            glVertex2f(x + scale * 0.4f, y + scale * 1.5f); glVertex2f(x + scale * 0.6f, y + scale * 1.5f);
            break;
        case 'A':
            glVertex2f(x, y + scale * 1.6f); glVertex2f(x + scale * 0.5f, y);
            glVertex2f(x + scale * 0.5f, y); glVertex2f(x + scale, y + scale * 1.6f);
            glVertex2f(x + scale * 0.25f, y + scale * 0.9f); glVertex2f(x + scale * 0.75f, y + scale * 0.9f);
            break;
        case 'B':
            glVertex2f(x, y); glVertex2f(x, y + scale * 1.6f);
            glVertex2f(x, y); glVertex2f(x + scale * 0.8f, y);
            glVertex2f(x, y + scale * 0.8f); glVertex2f(x + scale * 0.8f, y + scale * 0.8f);
            glVertex2f(x, y + scale * 1.6f); glVertex2f(x + scale * 0.8f, y + scale * 1.6f);
            glVertex2f(x + scale * 0.8f, y); glVertex2f(x + scale, y + scale * 0.4f);
            glVertex2f(x + scale, y + scale * 0.4f); glVertex2f(x + scale * 0.8f, y + scale * 0.8f);
            glVertex2f(x + scale * 0.8f, y + scale * 0.8f); glVertex2f(x + scale, y + scale * 1.2f);
            glVertex2f(x + scale, y + scale * 1.2f); glVertex2f(x + scale * 0.8f, y + scale * 1.6f);
            break;
        case 'C':
            glVertex2f(x + scale, y); glVertex2f(x, y);
            glVertex2f(x, y); glVertex2f(x, y + scale * 1.6f);
            glVertex2f(x, y + scale * 1.6f); glVertex2f(x + scale, y + scale * 1.6f);
            break;
        case 'D':
            glVertex2f(x, y); glVertex2f(x, y + scale * 1.6f);
            glVertex2f(x, y); glVertex2f(x + scale * 0.6f, y);
            glVertex2f(x + scale * 0.6f, y); glVertex2f(x + scale, y + scale * 0.8f);
            glVertex2f(x + scale, y + scale * 0.8f); glVertex2f(x + scale * 0.6f, y + scale * 1.6f);
            glVertex2f(x + scale * 0.6f, y + scale * 1.6f); glVertex2f(x, y + scale * 1.6f);
            break;
        case 'E':
            glVertex2f(x + scale, y); glVertex2f(x, y);
            glVertex2f(x, y); glVertex2f(x, y + scale * 1.6f);
            glVertex2f(x, y + scale * 1.6f); glVertex2f(x + scale, y + scale * 1.6f);
            glVertex2f(x, y + scale * 0.8f); glVertex2f(x + scale * 0.7f, y + scale * 0.8f);
            break;
        case 'F':
            glVertex2f(x + scale, y); glVertex2f(x, y);
            glVertex2f(x, y); glVertex2f(x, y + scale * 1.6f);
            glVertex2f(x, y + scale * 0.8f); glVertex2f(x + scale * 0.7f, y + scale * 0.8f);
            break;
        case 'H':
            glVertex2f(x, y); glVertex2f(x, y + scale * 1.6f);
            glVertex2f(x + scale, y); glVertex2f(x + scale, y + scale * 1.6f);
            glVertex2f(x, y + scale * 0.8f); glVertex2f(x + scale, y + scale * 0.8f);
            break;
        case 'M':
            glVertex2f(x, y + scale * 1.6f); glVertex2f(x, y);
            glVertex2f(x, y); glVertex2f(x + scale * 0.5f, y + scale * 0.9f);
            glVertex2f(x + scale * 0.5f, y + scale * 0.9f); glVertex2f(x + scale, y);
            glVertex2f(x + scale, y); glVertex2f(x + scale, y + scale * 1.6f);
            break;
        case 'N':
            glVertex2f(x, y + scale * 1.6f); glVertex2f(x, y);
            glVertex2f(x, y); glVertex2f(x + scale, y + scale * 1.6f);
            glVertex2f(x + scale, y + scale * 1.6f); glVertex2f(x + scale, y);
            break;
        case 'O':
            glVertex2f(x, y); glVertex2f(x + scale, y);
            glVertex2f(x + scale, y); glVertex2f(x + scale, y + scale * 1.6f);
            glVertex2f(x + scale, y + scale * 1.6f); glVertex2f(x, y + scale * 1.6f);
            glVertex2f(x, y + scale * 1.6f); glVertex2f(x, y);
            break;
        case 'P':
            glVertex2f(x, y + scale * 1.6f); glVertex2f(x, y);
            glVertex2f(x, y); glVertex2f(x + scale, y);
            glVertex2f(x + scale, y); glVertex2f(x + scale, y + scale * 0.8f);
            glVertex2f(x + scale, y + scale * 0.8f); glVertex2f(x, y + scale * 0.8f);
            break;
        case 'R':
            glVertex2f(x, y + scale * 1.6f); glVertex2f(x, y);
            glVertex2f(x, y); glVertex2f(x + scale, y);
            glVertex2f(x + scale, y); glVertex2f(x + scale, y + scale * 0.8f);
            glVertex2f(x + scale, y + scale * 0.8f); glVertex2f(x, y + scale * 0.8f);
            glVertex2f(x + scale * 0.3f, y + scale * 0.8f); glVertex2f(x + scale, y + scale * 1.6f);
            break;
        case 'S':
            glVertex2f(x + scale, y); glVertex2f(x, y);
            glVertex2f(x, y); glVertex2f(x, y + scale * 0.8f);
            glVertex2f(x, y + scale * 0.8f); glVertex2f(x + scale, y + scale * 0.8f);
            glVertex2f(x + scale, y + scale * 0.8f); glVertex2f(x + scale, y + scale * 1.6f);
            glVertex2f(x + scale, y + scale * 1.6f); glVertex2f(x, y + scale * 1.6f);
            break;
        case 'T':
            glVertex2f(x, y); glVertex2f(x + scale, y);
            glVertex2f(x + scale * 0.5f, y); glVertex2f(x + scale * 0.5f, y + scale * 1.6f);
            break;
        case 'U':
            glVertex2f(x, y); glVertex2f(x, y + scale * 1.6f);
            glVertex2f(x, y + scale * 1.6f); glVertex2f(x + scale, y + scale * 1.6f);
            glVertex2f(x + scale, y + scale * 1.6f); glVertex2f(x + scale, y);
            break;
        case 'V':
            glVertex2f(x, y); glVertex2f(x + scale * 0.5f, y + scale * 1.6f);
            glVertex2f(x + scale * 0.5f, y + scale * 1.6f); glVertex2f(x + scale, y);
            break;
        case 'W':
            glVertex2f(x, y); glVertex2f(x + scale * 0.25f, y + scale * 1.6f);
            glVertex2f(x + scale * 0.25f, y + scale * 1.6f); glVertex2f(x + scale * 0.5f, y + scale * 0.7f);
            glVertex2f(x + scale * 0.5f, y + scale * 0.7f); glVertex2f(x + scale * 0.75f, y + scale * 1.6f);
            glVertex2f(x + scale * 0.75f, y + scale * 1.6f); glVertex2f(x + scale, y);
            break;
        default:
            /* Fallback generic box */
            glVertex2f(x, y); glVertex2f(x + scale, y);
            glVertex2f(x + scale, y); glVertex2f(x + scale, y + scale * 1.6f);
            glVertex2f(x + scale, y + scale * 1.6f); glVertex2f(x, y + scale * 1.6f);
            glVertex2f(x, y + scale * 1.6f); glVertex2f(x, y);
            break;
    }
    glEnd();
}

static void draw_string(const char *str, float x, float y, float scale) {
    float curX = x;
    while (*str) {
        if (*str != ' ') {
            draw_char(*str, curX, y, scale);
        }
        curX += scale * 1.55f;
        str++;
    }
}

/* 3D Drone Model Renderer */
void render_drone(const Drone *drone) {
    glPushMatrix();
    glTranslatef(drone->pos.x, drone->pos.y, drone->pos.z);

    /* 6-DOF Attitude rotations (Yaw -> Pitch -> Roll) */
    glRotatef(drone->yaw, 0, 1, 0);
    glRotatef(drone->pitch, 1, 0, 0);
    glRotatef(drone->roll, 0, 0, 1);

    /* Carbon Fiber Chassis */
    GLfloat mat_chassis[] = { 0.12f, 0.14f, 0.16f, 1.0f };
    GLfloat mat_spec[] = { 0.4f, 0.4f, 0.4f, 1.0f };
    glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, mat_chassis);
    glMaterialfv(GL_FRONT, GL_SPECULAR, mat_spec);
    glMaterialf(GL_FRONT, GL_SHININESS, 32.0f);

    /* Central Body Pod */
    glPushMatrix();
    glScalef(1.2f, 0.35f, 1.6f);
    glBegin(GL_QUADS);
        /* Top */
        glNormal3f(0, 1, 0);
        glVertex3f(-0.5f, 0.5f, -0.5f);
        glVertex3f(-0.5f, 0.5f,  0.5f);
        glVertex3f( 0.5f, 0.5f,  0.5f);
        glVertex3f( 0.5f, 0.5f, -0.5f);
        /* Sides */
        glNormal3f(0, 0, 1);
        glVertex3f(-0.5f, -0.5f, 0.5f); glVertex3f(0.5f, -0.5f, 0.5f);
        glVertex3f(0.5f, 0.5f, 0.5f); glVertex3f(-0.5f, 0.5f, 0.5f);
        glNormal3f(0, 0, -1);
        glVertex3f(-0.5f, -0.5f, -0.5f); glVertex3f(-0.5f, 0.5f, -0.5f);
        glVertex3f(0.5f, 0.5f, -0.5f); glVertex3f(0.5f, -0.5f, -0.5f);
        glNormal3f(1, 0, 0);
        glVertex3f(0.5f, -0.5f, -0.5f); glVertex3f(0.5f, 0.5f, -0.5f);
        glVertex3f(0.5f, 0.5f, 0.5f); glVertex3f(0.5f, -0.5f, 0.5f);
        glNormal3f(-1, 0, 0);
        glVertex3f(-0.5f, -0.5f, -0.5f); glVertex3f(-0.5f, -0.5f, 0.5f);
        glVertex3f(-0.5f, 0.5f, 0.5f); glVertex3f(-0.5f, 0.5f, -0.5f);
    glEnd();
    glPopMatrix();

    /* 4 Motor Arms (Diagonal carbon tubes) */
    float armDist = 1.35f;
    float angles[4] = { 45.0f, 135.0f, 225.0f, 315.0f };

    for (int i = 0; i < 4; i++) {
        float a = angles[i] * DEG2RAD;
        float mx = cosf(a) * armDist;
        float mz = sinf(a) * armDist;

        /* Arm strut */
        glLineWidth(4.0f);
        glBegin(GL_LINES);
            glNormal3f(0, 1, 0);
            glVertex3f(0, 0, 0);
            glVertex3f(mx, 0.05f, mz);
        glEnd();

        /* Brushless Motor Bell */
        glPushMatrix();
        glTranslatef(mx, 0.12f, mz);
        glScalef(0.25f, 0.2f, 0.25f);
        glBegin(GL_QUADS);
            glVertex3f(-0.5f, 0, -0.5f); glVertex3f(0.5f, 0, -0.5f);
            glVertex3f(0.5f, 1.0f, -0.5f); glVertex3f(-0.5f, 1.0f, -0.5f);
            glVertex3f(-0.5f, 1.0f, -0.5f); glVertex3f(0.5f, 1.0f, -0.5f);
            glVertex3f(0.5f, 1.0f, 0.5f); glVertex3f(-0.5f, 1.0f, 0.5f);
        glEnd();

        /* Spinning Propeller Rotor Blades */
        float dir = (i % 2 == 0) ? 1.0f : -1.0f;
        glRotatef(drone->rotorAngle * dir, 0, 1, 0);

        GLfloat mat_prop[] = { 0.2f, 0.8f, 0.95f, 0.7f };
        glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, mat_prop);
        glBegin(GL_QUADS);
            /* Propeller blade 1 */
            glVertex3f(-0.9f, 1.05f, -0.12f);
            glVertex3f( 0.9f, 1.05f, -0.12f);
            glVertex3f( 0.9f, 1.05f,  0.12f);
            glVertex3f(-0.9f, 1.05f,  0.12f);
            /* Propeller blade 2 */
            glVertex3f(-0.12f, 1.05f, -0.9f);
            glVertex3f( 0.12f, 1.05f, -0.9f);
            glVertex3f( 0.12f, 1.05f,  0.9f);
            glVertex3f(-0.12f, 1.05f,  0.9f);
        glEnd();

        glPopMatrix();

        /* Navigation LED Strobes */
        glDisable(GL_LIGHTING);
        if (i == 0) glColor3f(0.1f, 1.0f, 0.2f);      /* Front Right: Green */
        else if (i == 1) glColor3f(1.0f, 0.1f, 0.1f); /* Front Left: Red */
        else glColor3f(1.0f, 1.0f, 1.0f);             /* Rear: White */

        glPushMatrix();
        glTranslatef(mx, 0.0f, mz);
        glPointSize(6.0f);
        glBegin(GL_POINTS);
            glVertex3f(0, 0, 0);
        glEnd();
        glPopMatrix();
        glEnable(GL_LIGHTING);
    }

    /* Gimbal Spotlight Bulb under the nose */
    glPushMatrix();
    glTranslatef(0, -0.2f, 0.8f);
    glRotatef(drone->gimbalPitch, 1, 0, 0);

    if (drone->spotlightOn) {
        GLfloat mat_light_bulb[] = { 1.0f, 1.0f, 0.8f, 1.0f };
        glMaterialfv(GL_FRONT, GL_EMISSION, mat_light_bulb);
    }
    glScalef(0.3f, 0.2f, 0.3f);
    glBegin(GL_QUADS);
        glVertex3f(-0.5f, -0.5f, 0.5f); glVertex3f(0.5f, -0.5f, 0.5f);
        glVertex3f(0.5f, 0.5f, 0.5f); glVertex3f(-0.5f, 0.5f, 0.5f);
    glEnd();
    GLfloat zero_emit[] = { 0, 0, 0, 1 };
    glMaterialfv(GL_FRONT, GL_EMISSION, zero_emit);
    glPopMatrix();

    /* Winch Rescue Cable & Hook */
    if (drone->winchActive || drone->winchLength > 0.1f) {
        glDisable(GL_LIGHTING);
        glColor3f(0.95f, 0.95f, 0.1f); /* High visibility rescue cable */
        glLineWidth(2.5f);
        glBegin(GL_LINES);
            glVertex3f(0, -0.2f, 0);
            glVertex3f(0, -drone->winchLength, 0);
        glEnd();

        /* Rescue Magnetic Hook */
        glPushMatrix();
        glTranslatef(0, -drone->winchLength, 0);
        glColor3f(1.0f, 0.2f, 0.2f);
        glPointSize(8.0f);
        glBegin(GL_POINTS);
            glVertex3f(0, 0, 0);
        glEnd();
        glPopMatrix();
        glEnable(GL_LIGHTING);
    }

    glPopMatrix();
}

/* Render 3D Stranded Survivors */
static void render_survivors() {
    for (int i = 0; i < g_sim.survivorCount; i++) {
        Survivor *s = &g_sim.survivors[i];
        if (!s->active || s->status == TRIAGE_RESCUED) continue;

        glPushMatrix();
        glTranslatef(s->pos.x, s->pos.y, s->pos.z);

        /* Survivor Body (Torso) */
        GLfloat mat_surv[] = { 0.15f, 0.45f, 0.85f, 1.0f };
        glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, mat_surv);
        glPushMatrix();
        glTranslatef(0, 0.7f, 0);
        glScalef(0.45f, 0.8f, 0.35f);
        glBegin(GL_QUADS);
            glVertex3f(-0.5f, -0.5f, 0.5f); glVertex3f(0.5f, -0.5f, 0.5f);
            glVertex3f(0.5f, 0.5f, 0.5f); glVertex3f(-0.5f, 0.5f, 0.5f);
            glVertex3f(-0.5f, -0.5f, -0.5f); glVertex3f(0.5f, -0.5f, -0.5f);
            glVertex3f(0.5f, 0.5f, -0.5f); glVertex3f(-0.5f, 0.5f, -0.5f);
        glEnd();
        glPopMatrix();

        /* Head */
        GLfloat mat_head[] = { 0.95f, 0.8f, 0.65f, 1.0f };
        glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, mat_head);
        glPushMatrix();
        glTranslatef(0, 1.35f, 0);
        glScalef(0.3f, 0.3f, 0.3f);
        glBegin(GL_QUADS);
            glVertex3f(-0.5f, -0.5f, 0.5f); glVertex3f(0.5f, -0.5f, 0.5f);
            glVertex3f(0.5f, 0.5f, 0.5f); glVertex3f(-0.5f, 0.5f, 0.5f);
        glEnd();
        glPopMatrix();

        /* Waving Signaling Arms */
        float armWave = sinf(s->waveAnim) * 35.0f;
        glDisable(GL_LIGHTING);
        glColor3f(0.95f, 0.8f, 0.65f);
        glLineWidth(3.0f);
        glBegin(GL_LINES);
            /* Left waving arm */
            glVertex3f(-0.25f, 1.0f, 0);
            glVertex3f(-0.6f, 1.4f + sinf(s->waveAnim * 0.8f) * 0.3f, 0);
            /* Right waving arm */
            glVertex3f(0.25f, 1.0f, 0);
            glVertex3f(0.6f, 1.4f + cosf(s->waveAnim * 0.8f) * 0.3f, 0);
        glEnd();

        /* Triage Marker Beacon Glowing Above Head */
        if (s->status == TRIAGE_CRITICAL) {
            glColor3f(1.0f, 0.1f, 0.1f); /* Red strobe for critical */
        } else if (s->status == TRIAGE_SERIOUS) {
            glColor3f(1.0f, 0.85f, 0.1f); /* Yellow for serious */
        } else {
            glColor3f(0.1f, 1.0f, 0.3f); /* Green for stable */
        }

        glPushMatrix();
        glTranslatef(0, 2.2f + sinf(s->waveAnim * 0.5f) * 0.2f, 0);
        /* Draw diamond SOS marker */
        glBegin(GL_LINE_LOOP);
            glVertex3f( 0.0f,  0.4f, 0.0f);
            glVertex3f( 0.3f,  0.0f, 0.0f);
            glVertex3f( 0.0f, -0.4f, 0.0f);
            glVertex3f(-0.3f,  0.0f, 0.0f);
        glEnd();
        glPopMatrix();

        glEnable(GL_LIGHTING);
        glPopMatrix();
    }
}

/* Render Supply Drops & Parachutes */
static void render_supply_drops() {
    for (int i = 0; i < MAX_SUPPLY_DROPS; i++) {
        SupplyDrop *d = &g_sim.supplyDrops[i];
        if (!d->active) continue;

        glPushMatrix();
        glTranslatef(d->pos.x, d->pos.y, d->pos.z);

        if (d->type == 1) {
            /* Medical Kit Crate */
            GLfloat mat_crate[] = { 0.95f, 0.95f, 0.95f, 1.0f };
            glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, mat_crate);
            glScalef(0.8f, 0.8f, 0.8f);
            glBegin(GL_QUADS);
                glVertex3f(-0.5f, -0.5f, 0.5f); glVertex3f(0.5f, -0.5f, 0.5f);
                glVertex3f(0.5f, 0.5f, 0.5f); glVertex3f(-0.5f, 0.5f, 0.5f);
                glVertex3f(-0.5f, -0.5f, -0.5f); glVertex3f(0.5f, -0.5f, -0.5f);
                glVertex3f(0.5f, 0.5f, -0.5f); glVertex3f(-0.5f, 0.5f, -0.5f);
                glVertex3f(-0.5f, 0.5f, -0.5f); glVertex3f(0.5f, 0.5f, -0.5f);
                glVertex3f(0.5f, 0.5f, 0.5f); glVertex3f(-0.5f, 0.5f, 0.5f);
            glEnd();

            /* Billowed Parachute Dome */
            glDisable(GL_LIGHTING);
            glColor3f(1.0f, 0.3f, 0.2f);
            glPushMatrix();
            glTranslatef(0, 1.8f, 0);
            glBegin(GL_LINE_LOOP);
            for (int k = 0; k < 16; k++) {
                float theta = k * 2.0f * (float)M_PI / 16.0f;
                glVertex3f(cosf(theta) * 1.5f, 0, sinf(theta) * 1.5f);
            }
            glEnd();
            /* Suspension cords */
            glLineWidth(1.5f);
            glBegin(GL_LINES);
                glVertex3f(0, -1.3f, 0); glVertex3f(-1.5f, 0, 0);
                glVertex3f(0, -1.3f, 0); glVertex3f( 1.5f, 0, 0);
                glVertex3f(0, -1.3f, 0); glVertex3f(0, 0, -1.5f);
                glVertex3f(0, -1.3f, 0); glVertex3f(0, 0,  1.5f);
            glEnd();
            glPopMatrix();
            glEnable(GL_LIGHTING);

        } else {
            /* Foam Fire Suppressant Canister */
            GLfloat mat_can[] = { 0.85f, 0.2f, 0.15f, 1.0f };
            glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, mat_can);
            glScalef(0.6f, 1.2f, 0.6f);
            glBegin(GL_QUADS);
                glVertex3f(-0.5f, -0.5f, 0.5f); glVertex3f(0.5f, -0.5f, 0.5f);
                glVertex3f(0.5f, 0.5f, 0.5f); glVertex3f(-0.5f, 0.5f, 0.5f);
            glEnd();
        }

        glPopMatrix();
    }
}

/* 3D Hazard & Danger Zone Visual Highlighting */
static void render_danger_zones() {
    static float s_hazardAnim = 0.0f;
    s_hazardAnim += 0.035f;

    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    /* Render Active Fire Zone Hazards in 3D */
    for (int f = 0; f < g_sim.fireCount; f++) {
        FireZone *fz = &g_sim.fireZones[f];
        if (!fz->active) continue;

        glPushMatrix();
        glTranslatef(fz->pos.x, fz->pos.y, fz->pos.z);

        /* Pulsing Ground/Rooftop Hazard Perimeter Ring */
        float pulseScale = 1.0f + sinf(s_hazardAnim * 2.5f) * 0.12f;
        float r = fz->radius * pulseScale;
        glColor4f(1.0f, 0.25f, 0.0f, 0.70f);
        glLineWidth(2.5f);
        glBegin(GL_LINE_LOOP);
        for (int k = 0; k < 24; k++) {
            float th = k * 2.0f * (float)M_PI / 24.0f;
            glVertex3f(cosf(th) * r, 0.15f, sinf(th) * r);
        }
        glEnd();

        /* Vertical Danger Beacon Pillar */
        float alpha = 0.18f + sinf(s_hazardAnim * 3.5f) * 0.08f;
        glColor4f(1.0f, 0.15f, 0.0f, alpha);
        glBegin(GL_LINES);
        for (int k = 0; k < 8; k++) {
            float th = k * 2.0f * (float)M_PI / 8.0f;
            glVertex3f(cosf(th) * (r * 0.7f), 0.0f, sinf(th) * (r * 0.7f));
            glVertex3f(cosf(th) * (r * 0.9f), 35.0f, sinf(th) * (r * 0.9f));
        }
        glEnd();

        /* Overhead Rotating Danger Marker Diamond */
        glPushMatrix();
        glTranslatef(0.0f, fz->radius + 4.5f + sinf(s_hazardAnim * 2.5f) * 0.4f, 0.0f);
        glRotatef(s_hazardAnim * 50.0f, 0, 1, 0);
        glColor4f(1.0f, 0.35f, 0.05f, 0.95f);
        glBegin(GL_LINE_LOOP);
            glVertex3f( 0.0f,  1.2f, 0.0f);
            glVertex3f( 0.8f,  0.0f, 0.0f);
            glVertex3f( 0.0f, -1.2f, 0.0f);
            glVertex3f(-0.8f,  0.0f, 0.0f);
        glEnd();
        glPopMatrix();

        glPopMatrix();
    }

    /* 3D Holographic Target Lock Reticle if Autopilot is active */
    if (g_sim.drone.autopilotActive) {
        Vec3 tPos = g_sim.drone.autopilotTargetPos;
        glPushMatrix();
        glTranslatef(tPos.x, tPos.y + 0.3f, tPos.z);
        glRotatef(s_hazardAnim * 60.0f, 0, 1, 0);

        glColor4f(0.0f, 1.0f, 0.7f, 0.85f);
        glLineWidth(2.0f);
        glBegin(GL_LINE_LOOP);
        for (int k = 0; k < 20; k++) {
            float th = k * 2.0f * (float)M_PI / 20.0f;
            glVertex3f(cosf(th) * 3.5f, 0.0f, sinf(th) * 3.5f);
        }
        glEnd();

        /* Crosshair tick marks */
        glBegin(GL_LINES);
            glVertex3f(-4.2f, 0.0f, 0.0f); glVertex3f(-2.8f, 0.0f, 0.0f);
            glVertex3f( 2.8f, 0.0f, 0.0f); glVertex3f( 4.2f, 0.0f, 0.0f);
            glVertex3f(0.0f, 0.0f, -4.2f); glVertex3f(0.0f, 0.0f, -2.8f);
            glVertex3f(0.0f, 0.0f,  2.8f); glVertex3f(0.0f, 0.0f,  4.2f);
        glEnd();

        glPopMatrix();
    }

    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

/* 3D Scene Rendering Pipeline */
void render_scene() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    /* Atmospheric Fog (Smoke and haze) */
    glEnable(GL_FOG);
    GLfloat fogColor[4] = { 0.25f, 0.28f, 0.32f, 1.0f };
    if (g_sim.isNight) {
        fogColor[0] = 0.05f; fogColor[1] = 0.06f; fogColor[2] = 0.08f;
    }
    glFogfv(GL_FOG_COLOR, fogColor);
    glFogi(GL_FOG_MODE, GL_EXP2);
    glFogf(GL_FOG_DENSITY, g_sim.isNight ? 0.012f : 0.007f);

    /* Lighting Pipeline */
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    /* Directional Sky / Sun / Moon light */
    if (g_sim.isNight) {
        GLfloat light_dir[] = { 0.3f, 1.0f, 0.4f, 0.0f };
        GLfloat light_diff[] = { 0.2f, 0.25f, 0.35f, 1.0f };
        GLfloat light_amb[] = { 0.1f, 0.12f, 0.18f, 1.0f };
        glLightfv(GL_LIGHT0, GL_POSITION, light_dir);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, light_diff);
        glLightfv(GL_LIGHT0, GL_AMBIENT, light_amb);
    } else {
        GLfloat light_dir[] = { 0.6f, 0.8f, 0.5f, 0.0f };
        GLfloat light_diff[] = { 0.85f, 0.85f, 0.80f, 1.0f };
        GLfloat light_amb[] = { 0.35f, 0.35f, 0.38f, 1.0f };
        glLightfv(GL_LIGHT0, GL_POSITION, light_dir);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, light_diff);
        glLightfv(GL_LIGHT0, GL_AMBIENT, light_amb);
    }

    /* Dynamic Gimbal Spotlight on Drone */
    if (g_sim.drone.spotlightOn) {
        glEnable(GL_LIGHT1);
        GLfloat spot_pos[] = { g_sim.drone.pos.x, g_sim.drone.pos.y - 0.2f, g_sim.drone.pos.z, 1.0f };
        float radYaw = g_sim.drone.yaw * DEG2RAD;
        float radGimbal = g_sim.drone.gimbalPitch * DEG2RAD;
        GLfloat spot_dir[] = { sinf(radYaw) * cosf(radGimbal), sinf(radGimbal), cosf(radYaw) * cosf(radGimbal) };
        GLfloat spot_diff[] = { 1.0f, 0.98f, 0.85f, 1.0f };
        glLightfv(GL_LIGHT1, GL_POSITION, spot_pos);
        glLightfv(GL_LIGHT1, GL_SPOT_DIRECTION, spot_dir);
        glLightfv(GL_LIGHT1, GL_DIFFUSE, spot_diff);
        glLightf(GL_LIGHT1, GL_SPOT_CUTOFF, 35.0f);
        glLightf(GL_LIGHT1, GL_SPOT_EXPONENT, 12.0f);
    } else {
        glDisable(GL_LIGHT1);
    }

    /* Setup Camera View Matrix */
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    if (g_sim.camMode == CAM_CHASE) {
        /* 3rd Person Smooth Trailing Chase Cam */
        float chaseDist = 9.0f;
        float chaseHeight = 3.5f;
        float radYaw = g_sim.drone.yaw * DEG2RAD;
        float cx = g_sim.drone.pos.x - sinf(radYaw) * chaseDist;
        float cy = g_sim.drone.pos.y + chaseHeight;
        float cz = g_sim.drone.pos.z - cosf(radYaw) * chaseDist;
        if (cy < 1.0f) cy = 1.0f;

        gluLookAt(cx, cy, cz,
                  g_sim.drone.pos.x, g_sim.drone.pos.y + 0.5f, g_sim.drone.pos.z,
                  0, 1, 0);

    } else if (g_sim.camMode == CAM_FPV) {
        /* FPV Nose Camera View */
        float radYaw = g_sim.drone.yaw * DEG2RAD;
        float nx = g_sim.drone.pos.x + sinf(radYaw) * 0.8f;
        float ny = g_sim.drone.pos.y + 0.1f;
        float nz = g_sim.drone.pos.z + cosf(radYaw) * 0.8f;

        float tx = nx + sinf(radYaw) * 20.0f;
        float ty = ny - sinf(g_sim.drone.pitch * DEG2RAD) * 20.0f;
        float tz = nz + cosf(radYaw) * 20.0f;

        gluLookAt(nx, ny, nz, tx, ty, tz, 0, 1, 0);

    } else if (g_sim.camMode == CAM_THERMAL_DOWN) {
        /* Downward-Looking Rescue / FLIR Cam */
        gluLookAt(g_sim.drone.pos.x, g_sim.drone.pos.y - 0.2f, g_sim.drone.pos.z,
                  g_sim.drone.pos.x, 0.0f, g_sim.drone.pos.z,
                  0, 0, 1);

    } else {
        /* CAM_TACTICAL_ORBIT: God-eye Overview */
        float ox = g_sim.drone.pos.x + sinf(g_sim.orbitYaw * DEG2RAD) * g_sim.orbitDist;
        float oy = g_sim.drone.pos.y + sinf(g_sim.orbitPitch * DEG2RAD) * g_sim.orbitDist;
        float oz = g_sim.drone.pos.z + cosf(g_sim.orbitYaw * DEG2RAD) * g_sim.orbitDist;
        gluLookAt(ox, oy, oz, g_sim.drone.pos.x, g_sim.drone.pos.y, g_sim.drone.pos.z, 0, 1, 0);
    }

    /* Draw World Elements */
    city_draw();
    render_survivors();
    render_supply_drops();
    render_danger_zones();

    /* Render Drone (except in FPV mode) */
    if (g_sim.camMode != CAM_FPV) {
        render_drone(&g_sim.drone);
    }

    /* Render 3D Particle Systems */
    particles_draw();
}

/* Head-Up Display (HUD) & Aviation Avionics */
void render_hud(int screenWidth, int screenHeight) {
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, screenWidth, screenHeight, 0, -1, 1);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    /* FLIR Thermal Vision Screen Filter */
    if (g_sim.drone.thermalMode) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(0.05f, 0.25f, 0.05f, 0.22f); /* Night-vision phosphor green tint */
        glBegin(GL_QUADS);
            glVertex2f(0, 0);
            glVertex2f(screenWidth, 0);
            glVertex2f(screenWidth, screenHeight);
            glVertex2f(0, screenHeight);
        glEnd();
        glDisable(GL_BLEND);
    }

    float cx = screenWidth * 0.5f;
    float cy = screenHeight * 0.5f;

    /* Primary HUD Green color */
    glColor3f(0.15f, 0.95f, 0.35f);
    glLineWidth(1.8f);

    /* Center Crosshair & Flight Path Reticle */
    glBegin(GL_LINES);
        /* Center reticle */
        glVertex2f(cx - 24, cy); glVertex2f(cx - 8, cy);
        glVertex2f(cx + 8, cy);  glVertex2f(cx + 24, cy);
        glVertex2f(cx, cy - 24); glVertex2f(cx, cy - 8);
        glVertex2f(cx, cy + 8);  glVertex2f(cx, cy + 24);
        /* Target box */
        glVertex2f(cx - 4, cy - 4); glVertex2f(cx + 4, cy - 4);
        glVertex2f(cx + 4, cy - 4); glVertex2f(cx + 4, cy + 4);
        glVertex2f(cx + 4, cy + 4); glVertex2f(cx - 4, cy + 4);
        glVertex2f(cx - 4, cy + 4); glVertex2f(cx - 4, cy - 4);
    glEnd();

    /* Artificial Horizon Pitch Ladder */
    float pitchOffset = g_sim.drone.pitch * 3.2f;
    glPushMatrix();
    glTranslatef(cx, cy + pitchOffset, 0);
    glRotatef(g_sim.drone.roll, 0, 0, 1);

    glBegin(GL_LINES);
        /* Level Horizon Line */
        glVertex2f(-60, 0); glVertex2f(-20, 0);
        glVertex2f( 20, 0); glVertex2f( 60, 0);
        /* +10 deg pitch bar */
        glVertex2f(-40, -32); glVertex2f(-15, -32);
        glVertex2f( 15, -32); glVertex2f( 40, -32);
        /* -10 deg pitch bar */
        glVertex2f(-40,  32); glVertex2f(-15,  32);
        glVertex2f( 15,  32); glVertex2f( 40,  32);
    glEnd();
    glPopMatrix();

    /* Airspeed & Altitude Tapes */
    float speed = vec3_len(g_sim.drone.vel) * 3.6f; /* km/h */
    char buf[64];

    /* Left: Speed Indicator */
    snprintf(buf, sizeof(buf), "SPD: %02.0f KM/H", speed);
    draw_string(buf, 25, cy - 10, 6.5f);

    /* Right: Altitude Indicator */
    snprintf(buf, sizeof(buf), "ALT: %02.0f M", g_sim.drone.pos.y);
    draw_string(buf, screenWidth - 170, cy - 10, 6.5f);

    /* Top: Heading Compass Tape */
    snprintf(buf, sizeof(buf), "HDG: %03.0f DEG", g_sim.drone.yaw);
    draw_string(buf, cx - 60, 30, 7.0f);

    /* Top Bar: Mission Objective Banner */
    glColor3f(1.0f, 0.9f, 0.2f);
    draw_string(g_sim.mission.statusMsg, cx - 240, 65, 6.5f);

    /* Top Left: Battery & Status */
    float bat = g_sim.drone.battery;
    if (bat > 30.0f) glColor3f(0.2f, 0.9f, 0.3f);
    else glColor3f(1.0f, 0.2f, 0.2f);
    snprintf(buf, sizeof(buf), "BATTERY: %03.0f%%", bat);
    draw_string(buf, 25, 30, 7.0f);

    /* Battery Graphic Bar */
    glBegin(GL_LINE_LOOP);
        glVertex2f(25, 48); glVertex2f(145, 48);
        glVertex2f(145, 58); glVertex2f(25, 58);
    glEnd();
    glBegin(GL_QUADS);
        glVertex2f(26, 49); glVertex2f(26 + (bat * 1.18f), 49);
        glVertex2f(26 + (bat * 1.18f), 57); glVertex2f(26, 57);
    glEnd();

    /* Payload Status */
    glColor3f(0.2f, 0.85f, 1.0f);
    snprintf(buf, sizeof(buf), "MED KITS: %d | FOAM BOMBS: %d", g_sim.drone.medKits, g_sim.drone.foamBombs);
    draw_string(buf, 25, 80, 6.0f);

    /* Mission Timer & Score (Top Right) */
    glColor3f(1.0f, 1.0f, 1.0f);
    float timeLeft = g_sim.mission.timeLimit - g_sim.mission.missionTime;
    if (timeLeft < 0) timeLeft = 0;
    snprintf(buf, sizeof(buf), "TIME: %02.0f S | SCORE: %d", timeLeft, g_sim.mission.score);
    draw_string(buf, screenWidth - 280, 30, 6.5f);

    /* Camera Mode Indicator */
    const char *camNames[] = { "CAM: CHASE 3RD", "CAM: FPV COCKPIT", "CAM: RESCUE FLIR", "CAM: TACTICAL ORBIT" };
    draw_string(camNames[g_sim.camMode], screenWidth - 230, 60, 5.5f);

    /* Bottom: 360° Tactical Radar Minimap */
    if (g_sim.showMinimap) {
        float rx = screenWidth - 110;
        float ry = screenHeight - 110;
        float radR = 80.0f;

        /* Circular radar border */
        glColor3f(0.1f, 0.8f, 0.3f);
        glBegin(GL_LINE_LOOP);
        for (int k = 0; k < 32; k++) {
            float th = k * 2.0f * (float)M_PI / 32.0f;
            glVertex2f(rx + cosf(th) * radR, ry + sinf(th) * radR);
        }
        glEnd();
        /* Radar crosshairs */
        glBegin(GL_LINES);
            glVertex2f(rx - radR, ry); glVertex2f(rx + radR, ry);
            glVertex2f(rx, ry - radR); glVertex2f(rx, ry + radR);
        glEnd();

        /* Drone center blip & heading pointer */
        glColor3f(1.0f, 1.0f, 1.0f);
        glPointSize(5.0f);
        glBegin(GL_POINTS);
            glVertex2f(rx, ry);
        glEnd();
        float yawRad = g_sim.drone.yaw * DEG2RAD;
        glBegin(GL_LINES);
            glVertex2f(rx, ry);
            glVertex2f(rx + sinf(yawRad) * 12.0f, ry - cosf(yawRad) * 12.0f);
        glEnd();

        /* Base hospital blip */
        float bdx = (0.0f - g_sim.drone.pos.x) * (radR / 120.0f);
        float bdz = (0.0f - g_sim.drone.pos.z) * (radR / 120.0f);
        if (bdx * bdx + bdz * bdz < radR * radR) {
            glColor3f(0.2f, 0.9f, 1.0f);
            glPointSize(7.0f);
            glBegin(GL_POINTS);
                glVertex2f(rx + bdx, ry + bdz);
            glEnd();
        }

        /* Survivor blips with Danger Highlighting */
        static float s_radarPulse = 0.0f;
        s_radarPulse += 0.04f;

        for (int s = 0; s < g_sim.survivorCount; s++) {
            Survivor *sv = &g_sim.survivors[s];
            if (!sv->active || sv->status == TRIAGE_RESCUED) continue;
            float sdx = (sv->pos.x - g_sim.drone.pos.x) * (radR / 120.0f);
            float sdz = (sv->pos.z - g_sim.drone.pos.z) * (radR / 120.0f);
            if (sdx * sdx + sdz * sdz < radR * radR) {
                if (sv->status == TRIAGE_CRITICAL) {
                    glColor3f(1.0f, 0.15f, 0.15f);
                    float sR = 5.0f + fabsf(sinf(s_radarPulse * 2.5f)) * 4.0f;
                    glBegin(GL_LINE_LOOP);
                    for (int k = 0; k < 12; k++) {
                        float th = k * 2.0f * (float)M_PI / 12.0f;
                        glVertex2f(rx + sdx + cosf(th) * sR, ry + sdz + sinf(th) * sR);
                    }
                    glEnd();
                } else {
                    glColor3f(1.0f, 0.9f, 0.1f);
                }
                glPointSize(6.0f);
                glBegin(GL_POINTS);
                    glVertex2f(rx + sdx, ry + sdz);
                glEnd();
            }
        }

        /* Fire blips with Pulsing Danger Alert Rings */
        for (int f = 0; f < g_sim.fireCount; f++) {
            FireZone *fz = &g_sim.fireZones[f];
            if (!fz->active) continue;
            float fdx = (fz->pos.x - g_sim.drone.pos.x) * (radR / 120.0f);
            float fdz = (fz->pos.z - g_sim.drone.pos.z) * (radR / 120.0f);
            if (fdx * fdx + fdz * fdz < radR * radR) {
                glColor3f(1.0f, 0.5f, 0.0f);
                glPointSize(6.0f);
                glBegin(GL_POINTS);
                    glVertex2f(rx + fdx, ry + fdz);
                glEnd();

                /* Pulsing Danger Alert Ring */
                float pR = 6.0f + fabsf(sinf(s_radarPulse * 3.0f + f)) * 5.0f;
                glColor3f(1.0f, 0.2f, 0.0f);
                glBegin(GL_LINE_LOOP);
                for (int k = 0; k < 12; k++) {
                    float th = k * 2.0f * (float)M_PI / 12.0f;
                    glVertex2f(rx + fdx + cosf(th) * pR, ry + fdz + sinf(th) * pR);
                }
                glEnd();
            }
        }

        /* Autopilot Radar Flight Vector Line & Lock Reticle */
        if (g_sim.drone.autopilotActive) {
            float tdx = (g_sim.drone.autopilotTargetPos.x - g_sim.drone.pos.x) * (radR / 120.0f);
            float tdz = (g_sim.drone.autopilotTargetPos.z - g_sim.drone.pos.z) * (radR / 120.0f);
            float len = sqrtf(tdx * tdx + tdz * tdz);
            float maxLen = radR - 5.0f;
            float factor = (len > maxLen) ? (maxLen / len) : 1.0f;
            float px = rx + tdx * factor;
            float py = ry + tdz * factor;

            /* Vector line from drone to danger target */
            glColor3f(0.0f, 1.0f, 0.6f);
            glLineWidth(2.0f);
            glBegin(GL_LINES);
                glVertex2f(rx, ry);
                glVertex2f(px, py);
            glEnd();

            /* Target lock bracket [ ] */
            glColor3f(0.2f, 0.9f, 1.0f);
            glBegin(GL_LINE_LOOP);
                glVertex2f(px - 5, py - 5);
                glVertex2f(px + 5, py - 5);
                glVertex2f(px + 5, py + 5);
                glVertex2f(px - 5, py + 5);
            glEnd();
        }

        draw_string("RADAR: 360", rx - 35, ry + radR + 14, 5.0f);
    }

    /* Proximity Collision Warning */
    if (g_sim.drone.collisionWarning) {
        glColor3f(1.0f, 0.15f, 0.15f);
        draw_string("WARNING: OBSTACLE PROXIMITY ALERT!", cx - 180, cy + 90, 7.5f);
    }

    /* Autopilot Avionics HUD Status & Danger Detected Notice */
    if (g_sim.drone.autopilotActive) {
        glColor3f(0.1f, 1.0f, 0.5f);
        draw_string("AI AUTOPILOT ENGAGED [ACTIVE INTERVENTION]", cx - 210, 85, 7.0f);
        glColor3f(0.4f, 0.9f, 1.0f);
        draw_string(g_sim.drone.autopilotStatus, cx - 180, 110, 6.0f);
        glColor3f(0.7f, 0.8f, 0.9f);
        draw_string("PRESS 'P' OR MOVE FLIGHT STICK TO DISENGAGE", cx - 170, 130, 5.5f);
    } else {
        /* Check if danger is nearby to show alert */
        int hasDanger = 0;
        for (int f = 0; f < g_sim.fireCount; f++) {
            if (g_sim.fireZones[f].active && vec3_dist(g_sim.drone.pos, g_sim.fireZones[f].pos) < 140.0f) {
                hasDanger = 1; break;
            }
        }
        if (hasDanger) {
            glColor3f(1.0f, 0.35f, 0.15f);
            draw_string("RADAR ALERT: HAZARD DETECTED! PRESS 'P' FOR AUTOPILOT", cx - 240, 85, 6.5f);
        }
    }

    /* Help & Controls Overlay (Toggled with H or F1) */
    if (g_sim.showHelp) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(0.05f, 0.08f, 0.12f, 0.88f);
        glBegin(GL_QUADS);
            glVertex2f(cx - 320, cy - 200);
            glVertex2f(cx + 320, cy - 200);
            glVertex2f(cx + 320, cy + 200);
            glVertex2f(cx - 320, cy + 200);
        glEnd();
        glDisable(GL_BLEND);

        glColor3f(0.2f, 0.95f, 0.4f);
        draw_string("3D DRONE DISASTER RESCUE SIMULATOR - CONTROLS", cx - 290, cy - 180, 7.0f);
        glColor3f(0.9f, 0.95f, 1.0f);
        draw_string("W / S : PITCH FORWARD / BACKWARD", cx - 280, cy - 145, 6.0f);
        draw_string("A / D : BANK ROLL LEFT / RIGHT", cx - 280, cy - 120, 6.0f);
        draw_string("LEFT / RIGHT ARROWS : ROTATE YAW HEADING", cx - 280, cy - 95, 6.0f);
        draw_string("SHIFT / CTRL (OR UP/DOWN) : THROTTLE ASCEND / DESCEND", cx - 280, cy - 70, 6.0f);
        draw_string("P : TOGGLE AI AUTOPILOT (AUTO-RESCUE & FIRE SUPPRESSION)", cx - 280, cy - 45, 6.0f);
        draw_string("C : CYCLE CAMERA (CHASE / FPV / THERMAL / ORBIT)", cx - 280, cy - 20, 6.0f);
        draw_string("1 : DROP EMERGENCY MEDICAL SUPPLY KIT", cx - 280, cy + 5, 6.0f);
        draw_string("2 : DROP FOAM FIRE EXTINGUISHER BOMB", cx - 280, cy + 30, 6.0f);
        draw_string("SPACE : DEPLOY / RETRACT RESCUE HOIST WINCH", cx - 280, cy + 55, 6.0f);
        draw_string("L : TOGGLE HIGH-POWER GIMBAL SPOTLIGHT", cx - 280, cy + 80, 6.0f);
        draw_string("T : TOGGLE FLIR THERMAL / NIGHT VISION", cx - 280, cy + 105, 6.0f);
        draw_string("M : TOGGLE RADAR MINIMAP | H : TOGGLE HELP", cx - 280, cy + 130, 6.0f);
        draw_string("F1 / F2 / F3 : SWITCH MISSIONS 1, 2, 3 | R : RESET | O : PAUSE", cx - 280, cy + 155, 5.5f);
        glColor3f(1.0f, 0.8f, 0.2f);
        draw_string("PRESS H TO CLOSE THIS HELP MENU", cx - 180, cy + 180, 6.5f);
    }

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}
