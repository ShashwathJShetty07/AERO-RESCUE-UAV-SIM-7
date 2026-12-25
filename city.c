#include "drone_sim.h"

/* Helper to draw a textured/colored 3D cuboid */
static void draw_box(float wx, float wy, float wz, float r, float g, float b) {
    float hx = wx * 0.5f;
    float hy = wy;
    float hz = wz * 0.5f;

    /* Base material */
    GLfloat mat_ambient[] = { r * 0.3f, g * 0.3f, b * 0.3f, 1.0f };
    GLfloat mat_diffuse[] = { r, g, b, 1.0f };
    GLfloat mat_specular[] = { 0.2f, 0.2f, 0.2f, 1.0f };
    glMaterialfv(GL_FRONT, GL_AMBIENT, mat_ambient);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, mat_diffuse);
    glMaterialfv(GL_FRONT, GL_SPECULAR, mat_specular);
    glMaterialf(GL_FRONT, GL_SHININESS, 16.0f);

    glBegin(GL_QUADS);
        /* Front */
        glNormal3f(0, 0, 1);
        glVertex3f(-hx, 0,  hz);
        glVertex3f( hx, 0,  hz);
        glVertex3f( hx, hy, hz);
        glVertex3f(-hx, hy, hz);

        /* Back */
        glNormal3f(0, 0, -1);
        glVertex3f(-hx, 0,  -hz);
        glVertex3f(-hx, hy, -hz);
        glVertex3f( hx, hy, -hz);
        glVertex3f( hx, 0,  -hz);

        /* Top */
        glNormal3f(0, 1, 0);
        glVertex3f(-hx, hy, -hz);
        glVertex3f(-hx, hy,  hz);
        glVertex3f( hx, hy,  hz);
        glVertex3f( hx, hy, -hz);

        /* Bottom */
        glNormal3f(0, -1, 0);
        glVertex3f(-hx, 0, -hz);
        glVertex3f( hx, 0, -hz);
        glVertex3f( hx, 0,  hz);
        glVertex3f(-hx, 0,  hz);

        /* Right */
        glNormal3f(1, 0, 0);
        glVertex3f(hx, 0,  -hz);
        glVertex3f(hx, hy, -hz);
        glVertex3f(hx, hy,  hz);
        glVertex3f(hx, 0,   hz);

        /* Left */
        glNormal3f(-1, 0, 0);
        glVertex3f(-hx, 0,  -hz);
        glVertex3f(-hx, 0,   hz);
        glVertex3f(-hx, hy,  hz);
        glVertex3f(-hx, hy, -hz);
    glEnd();
}

/* Draw building window grid details */
static void draw_window_grid(float wx, float wy, float wz) {
    glDisable(GL_LIGHTING);
    glColor3f(0.85f, 0.9f, 0.95f);
    glLineWidth(1.0f);

    float hx = wx * 0.5f;
    float hz = wz * 0.5f;

    glBegin(GL_LINES);
    /* Window stripes on front & back */
    for (float y = 3.0f; y < wy - 2.0f; y += 3.5f) {
        glVertex3f(-hx + 0.5f, y, hz + 0.05f);
        glVertex3f( hx - 0.5f, y, hz + 0.05f);

        glVertex3f(-hx + 0.5f, y, -hz - 0.05f);
        glVertex3f( hx - 0.5f, y, -hz - 0.05f);

        glVertex3f(hx + 0.05f, y, -hz + 0.5f);
        glVertex3f(hx + 0.05f, y,  hz - 0.5f);

        glVertex3f(-hx - 0.05f, y, -hz + 0.5f);
        glVertex3f(-hx - 0.05f, y,  hz - 0.5f);
    }
    glEnd();
    glEnable(GL_LIGHTING);
}

/* Helipad circle & 'H' */
static void draw_helipad(float x, float y, float z, float radius) {
    glDisable(GL_LIGHTING);
    /* Outer yellow circle */
    glColor3f(1.0f, 0.85f, 0.1f);
    glLineWidth(3.0f);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 32; i++) {
        float theta = i * 2.0f * (float)M_PI / 32.0f;
        glVertex3f(x + cosf(theta) * radius, y + 0.05f, z + sinf(theta) * radius);
    }
    glEnd();

    /* Red Cross or Bold White 'H' */
    glColor3f(1.0f, 1.0f, 1.0f);
    float s = radius * 0.5f;
    glBegin(GL_LINES);
        /* Left bar */
        glVertex3f(x - s, y + 0.06f, z - s);
        glVertex3f(x - s, y + 0.06f, z + s);
        /* Right bar */
        glVertex3f(x + s, y + 0.06f, z - s);
        glVertex3f(x + s, y + 0.06f, z + s);
        /* Crossbar */
        glVertex3f(x - s, y + 0.06f, z);
        glVertex3f(x + s, y + 0.06f, z);
    glEnd();
    glEnable(GL_LIGHTING);
}

void city_init() {
    g_sim.buildingCount = 0;
    g_sim.waterLevel = 1.2f;
    g_sim.waterAnim = 0.0f;

    /* Base Hospital & Triage Command Center at (0, 0, 0) */
    Building b_base;
    b_base.pos = vec3_create(0, 0, 0);
    b_base.size = vec3_create(26, 14, 26);
    b_base.color = (Color4){ 0.85f, 0.88f, 0.92f, 1.0f };
    b_base.isCollapsed = 0;
    b_base.tiltAngle = 0.0f;
    b_base.hasHelipad = 1;
    b_base.hasSurvivor = 0;
    g_sim.buildings[g_sim.buildingCount++] = b_base;

    /* Seeded pseudo-random city generation with disaster blocks */
    srand(1024);

    float spacing = 28.0f;
    int halfGrid = 4;

    for (int gx = -halfGrid; gx <= halfGrid; gx++) {
        for (int gz = -halfGrid; gz <= halfGrid; gz++) {
            /* Skip center block (reserved for Rescue HQ Base) */
            if (abs(gx) <= 0 && abs(gz) <= 0) continue;
            if (g_sim.buildingCount >= MAX_BUILDINGS) break;

            float bx = gx * spacing + ((rand() % 10) - 5) * 0.5f;
            float bz = gz * spacing + ((rand() % 10) - 5) * 0.5f;

            /* Check if in flood zone (e.g., negative X sector) */
            int isFloodSector = (bx < -35.0f);
            
            float width = 14.0f + (rand() % 10);
            float depth = 14.0f + (rand() % 10);
            float height = 18.0f + (rand() % 45);

            Building b;
            b.pos = vec3_create(bx, 0, bz);
            b.size = vec3_create(width, height, depth);
            b.hasHelipad = 0;
            b.hasSurvivor = 0;

            /* Disaster damage profiles */
            int damageType = rand() % 5;
            if (damageType == 0) {
                /* Intact skyscraper */
                b.isCollapsed = 0;
                b.tiltAngle = 0.0f;
                b.color = (Color4){ 0.35f, 0.45f, 0.55f, 1.0f };
                if (height > 35.0f && (rand() % 3 == 0)) {
                    b.hasHelipad = 1;
                }
            } else if (damageType == 1) {
                /* Earthquake cracked / leaning tower */
                b.isCollapsed = 1;
                b.tiltAngle = (float)(rand() % 16 - 8);
                b.color = (Color4){ 0.45f, 0.42f, 0.38f, 1.0f };
                b.size.y *= 0.75f;
            } else if (damageType == 2) {
                /* Collapsed rubble mound */
                b.isCollapsed = 2;
                b.tiltAngle = 0.0f;
                b.size.y = 4.0f + (rand() % 6);
                b.color = (Color4){ 0.35f, 0.33f, 0.30f, 1.0f };
            } else if (damageType == 3) {
                /* Fire-damaged blackened building */
                b.isCollapsed = 0;
                b.tiltAngle = 0.0f;
                b.color = (Color4){ 0.22f, 0.20f, 0.18f, 1.0f };
            } else {
                /* Commercial / residential block */
                b.isCollapsed = 0;
                b.tiltAngle = 0.0f;
                b.color = (Color4){ 0.50f, 0.52f, 0.55f, 1.0f };
            }

            g_sim.buildings[g_sim.buildingCount++] = b;
        }
    }

    /* Emergency Vehicles setup */
    g_sim.vehicleCount = 4;
    g_sim.vehicles[0] = (EmergencyVehicle){ vec3_create(18, 0, 10), 45.0f, 0, 0.0f };
    g_sim.vehicles[1] = (EmergencyVehicle){ vec3_create(18, 0, -10), 135.0f, 0, 0.0f };
    g_sim.vehicles[2] = (EmergencyVehicle){ vec3_create(-18, 0, 12), -45.0f, 1, 0.0f };
    g_sim.vehicles[3] = (EmergencyVehicle){ vec3_create(-18, 0, -12), -135.0f, 1, 0.0f };
}

/* Draw an Emergency Ambulance / Fire Truck */
static void draw_vehicle(const EmergencyVehicle *v) {
    glPushMatrix();
    glTranslatef(v->pos.x, v->pos.y, v->pos.z);
    glRotatef(v->rot, 0, 1, 0);

    /* Body */
    if (v->type == 0) {
        /* Ambulance: White with Red Stripe */
        draw_box(3.2f, 2.2f, 6.0f, 0.95f, 0.95f, 0.95f);
        /* Red Cross logo */
        glDisable(GL_LIGHTING);
        glColor3f(0.9f, 0.1f, 0.1f);
        glLineWidth(3.0f);
        glBegin(GL_LINES);
            glVertex3f(-1.62f, 1.2f, -0.6f);
            glVertex3f(-1.62f, 1.2f,  0.6f);
            glVertex3f(-1.62f, 0.6f,  0.0f);
            glVertex3f(-1.62f, 1.8f,  0.0f);
        glEnd();
        glEnable(GL_LIGHTING);
    } else {
        /* Fire Engine: Red body */
        draw_box(3.4f, 2.6f, 7.5f, 0.85f, 0.15f, 0.1f);
    }

    /* Flashing Emergency Light Bar on roof */
    glDisable(GL_LIGHTING);
    float pulse = sinf(v->lightAnim * 12.0f);
    if (pulse > 0.0f) {
        glColor3f(1.0f, 0.1f, 0.1f); /* Red strobe */
    } else {
        glColor3f(0.1f, 0.4f, 1.0f); /* Blue strobe */
    }
    glPushMatrix();
    glTranslatef(0, (v->type == 0 ? 2.3f : 2.7f), 0);
    draw_box(1.6f, 0.4f, 0.8f, 1.0f, 0.2f, 0.2f);
    glPopMatrix();
    glEnable(GL_LIGHTING);

    glPopMatrix();
}

void city_draw() {
    /* Ground Grid and Roads */
    float s = CITY_SIZE * 0.5f;

    /* Base ground plane */
    GLfloat mat_ground[] = { 0.18f, 0.20f, 0.22f, 1.0f };
    glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, mat_ground);

    glBegin(GL_QUADS);
        glNormal3f(0, 1, 0);
        glVertex3f(-s, 0, -s);
        glVertex3f(-s, 0,  s);
        glVertex3f( s, 0,  s);
        glVertex3f( s, 0, -s);
    glEnd();

    /* Road Network & Yellow Lane Markings */
    glDisable(GL_LIGHTING);
    glColor3f(0.9f, 0.8f, 0.2f);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    for (float r = -100.0f; r <= 100.0f; r += 28.0f) {
        /* X roads */
        glVertex3f(-s, 0.02f, r);
        glVertex3f( s, 0.02f, r);
        /* Z roads */
        glVertex3f(r, 0.02f, -s);
        glVertex3f(r, 0.02f,  s);
    }
    glEnd();

    /* Base Hospital Helipad at (0, 14.05, 0) */
    draw_helipad(0, 14.05f, 0, 7.0f);

    /* Triage Command Zone perimeter markings */
    glColor3f(0.1f, 0.8f, 0.4f);
    glLineWidth(2.5f);
    glBegin(GL_LINE_LOOP);
        glVertex3f(-20, 0.03f, -20);
        glVertex3f(-20, 0.03f,  20);
        glVertex3f( 20, 0.03f,  20);
        glVertex3f( 20, 0.03f, -20);
    glEnd();
    glEnable(GL_LIGHTING);

    /* Render Buildings */
    for (int i = 0; i < g_sim.buildingCount; i++) {
        Building *b = &g_sim.buildings[i];
        glPushMatrix();
        glTranslatef(b->pos.x, b->pos.y, b->pos.z);

        if (b->tiltAngle != 0.0f) {
            glRotatef(b->tiltAngle, 1, 0, 0);
        }

        draw_box(b->size.x, b->size.y, b->size.z, b->color.r, b->color.g, b->color.b);

        if (b->isCollapsed == 0 && b->size.y > 15.0f) {
            draw_window_grid(b->size.x, b->size.y, b->size.z);
        }

        if (b->hasHelipad && i != 0) {
            draw_helipad(0, b->size.y + 0.02f, 0, b->size.x * 0.35f);
        }

        glPopMatrix();
    }

    /* Flooded River / Basin in Sector X < -40 */
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    GLfloat mat_water[] = { 0.15f, 0.35f, 0.55f, 0.72f };
    glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, mat_water);

    float wY = g_sim.waterLevel + sinf(g_sim.waterAnim) * 0.25f;
    glBegin(GL_QUADS);
        glNormal3f(0, 1, 0);
        glVertex3f(-s, wY, -s);
        glVertex3f(-s, wY,  s);
        glVertex3f(-35.0f, wY,  s);
        glVertex3f(-35.0f, wY, -s);
    glEnd();
    glDisable(GL_BLEND);

    /* Render Emergency Vehicles */
    for (int v = 0; v < g_sim.vehicleCount; v++) {
        draw_vehicle(&g_sim.vehicles[v]);
    }
}
