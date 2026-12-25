#include "drone_sim.h"

Vec3 vec3_create(float x, float y, float z) {
    Vec3 v;
    v.x = x;
    v.y = y;
    v.z = z;
    return v;
}

Vec3 vec3_add(Vec3 a, Vec3 b) {
    Vec3 v;
    v.x = a.x + b.x;
    v.y = a.y + b.y;
    v.z = a.z + b.z;
    return v;
}

Vec3 vec3_sub(Vec3 a, Vec3 b) {
    Vec3 v;
    v.x = a.x - b.x;
    v.y = a.y - b.y;
    v.z = a.z - b.z;
    return v;
}

Vec3 vec3_scale(Vec3 v, float s) {
    Vec3 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    return r;
}

float vec3_len(Vec3 v) {
    return (float)sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

Vec3 vec3_norm(Vec3 v) {
    float len = vec3_len(v);
    if (len > 0.00001f) {
        float inv = 1.0f / len;
        return vec3_scale(v, inv);
    }
    return vec3_create(0, 0, 0);
}

float vec3_dist(Vec3 a, Vec3 b) {
    return vec3_len(vec3_sub(a, b));
}

float vec3_dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 vec3_cross(Vec3 a, Vec3 b) {
    Vec3 r;
    r.x = a.y * b.z - a.z * b.y;
    r.y = a.z * b.x - a.x * b.z;
    r.z = a.x * b.y - a.y * b.x;
    return r;
}
