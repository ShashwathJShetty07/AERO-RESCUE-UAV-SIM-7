#include "drone_sim.h"

void particles_init() {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        g_sim.particles[i].active = 0;
    }
}

void particles_spawn(Vec3 pos, Vec3 vel, Color4 col, float size, float life, int type) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (!g_sim.particles[i].active) {
            g_sim.particles[i].pos = pos;
            g_sim.particles[i].vel = vel;
            g_sim.particles[i].color = col;
            g_sim.particles[i].size = size;
            g_sim.particles[i].life = life;
            g_sim.particles[i].maxLife = life;
            g_sim.particles[i].type = type;
            g_sim.particles[i].active = 1;
            return;
        }
    }
}

void particles_update(float dt) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (!g_sim.particles[i].active) continue;

        Particle *p = &g_sim.particles[i];
        p->life -= dt;
        if (p->life <= 0.0f) {
            p->active = 0;
            continue;
        }

        /* Update particle position */
        p->pos = vec3_add(p->pos, vec3_scale(p->vel, dt));

        /* Particle specific physics */
        if (p->type == 0) {
            /* Smoke: rises, drifts slightly with wind, grows in size, fades */
            p->vel.y += 0.8f * dt;
            p->vel.x += 0.2f * dt;
            p->size += 0.4f * dt;
            p->color.a = (p->life / p->maxLife) * 0.45f;
        } else if (p->type == 1) {
            /* Fire: rises fast, flickers, shrinks and changes color from yellow to red */
            p->vel.y += 2.5f * dt;
            p->size = (p->life / p->maxLife) * 0.6f + 0.1f;
            p->color.r = 1.0f;
            p->color.g = (p->life / p->maxLife) * 0.8f;
            p->color.b = 0.0f;
            p->color.a = (p->life / p->maxLife) * 0.8f;
        } else if (p->type == 2) {
            /* Water/Foam: gravity pulls down, spreads */
            p->vel.y -= 9.8f * dt;
            p->size += 0.2f * dt;
            p->color.a = (p->life / p->maxLife) * 0.7f;
        } else if (p->type == 3) {
            /* Rotor Downwash Dust: spreads outwards on ground */
            p->vel.x *= 0.95f;
            p->vel.z *= 0.95f;
            p->color.a = (p->life / p->maxLife) * 0.35f;
        } else if (p->type == 4) {
            /* Flare/Spark: rapid descent with trail */
            p->vel.y -= 4.0f * dt;
            p->color.a = (p->life / p->maxLife) * 0.9f;
        }
    }
}

void particles_draw() {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);

    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (!g_sim.particles[i].active) continue;
        Particle *p = &g_sim.particles[i];

        glColor4f(p->color.r, p->color.g, p->color.b, p->color.a);
        glPushMatrix();
        glTranslatef(p->pos.x, p->pos.y, p->pos.z);

        /* Draw camera-facing quad or billboard point */
        float s = p->size;
        glBegin(GL_QUADS);
            glVertex3f(-s, -s, 0);
            glVertex3f( s, -s, 0);
            glVertex3f( s,  s, 0);
            glVertex3f(-s,  s, 0);
            glVertex3f(0, -s, -s);
            glVertex3f(0, -s,  s);
            glVertex3f(0,  s,  s);
            glVertex3f(0,  s, -s);
        glEnd();

        glPopMatrix();
    }

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}
