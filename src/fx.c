#include "gloam.h"

#define MAX_PARTS 5000
#define MAX_BEAMS 400
#define MAX_RINGS 64

typedef struct { Vector3 p, v; Color c; float size, life, max, grav, drag; uint8_t alive, smoke; } Particle;
typedef struct { Vector3 a, b; Color c; float w, life, max; uint8_t alive; } Beam;
typedef struct { Vector3 p; Color c; float r, life, max; uint8_t alive; } Ring;

static Particle s_parts[MAX_PARTS];
static Beam s_beams[MAX_BEAMS];
static Ring s_rings[MAX_RINGS];
static int s_partNext;
float g_shake;
static uint32_t s_rng = 777;

static float FR(void) { return RngF(&s_rng); }

void FxClear(void) {
    memset(s_parts, 0, sizeof(s_parts));
    memset(s_beams, 0, sizeof(s_beams));
    memset(s_rings, 0, sizeof(s_rings));
    g_shake = 0;
}

static Particle *NewPart(void) {
    for (int k = 0; k < MAX_PARTS; k++) {
        int i = (s_partNext + k) % MAX_PARTS;
        if (!s_parts[i].alive) { s_partNext = i + 1; return &s_parts[i]; }
    }
    s_partNext = (s_partNext + 1) % MAX_PARTS;
    return &s_parts[s_partNext];
}

void FxBeam(Vector3 a, Vector3 b, Color c, float width, float life) {
    for (int i = 0; i < MAX_BEAMS; i++) {
        Beam *bm = &s_beams[i];
        if (bm->alive) continue;
        bm->alive = 1; bm->a = a; bm->b = b; bm->c = c; bm->w = width; bm->life = bm->max = life;
        return;
    }
}

void FxBurst(Vector3 p, Color c, int n, float speed, float size, float life) {
    for (int k = 0; k < n; k++) {
        Particle *q = NewPart();
        Vector3 d = {FR() * 2 - 1, FR() * 1.6f - 0.3f, FR() * 2 - 1};
        d = Vector3Normalize(d);
        float s = speed * (0.3f + FR() * 0.9f);
        q->alive = 1; q->smoke = 0;
        q->p = p; q->v = Vector3Scale(d, s);
        q->c = c; q->size = size * (0.6f + FR() * 0.8f);
        q->life = q->max = life * (0.6f + FR() * 0.7f);
        q->grav = 3.0f; q->drag = 1.5f;
    }
}

void FxSpray(Vector3 a, Vector3 b, Color c, int n) {
    for (int k = 0; k < n; k++) {
        Particle *q = NewPart();
        float t = FR();
        Vector3 p = Vector3Lerp(a, b, t * 0.2f);
        Vector3 dir = Vector3Subtract(b, a);
        float flight = 0.35f;
        Vector3 v = Vector3Scale(dir, 1.0f / flight);
        v.x += (FR() - 0.5f) * 1.2f; v.z += (FR() - 0.5f) * 1.2f; v.y += 2.0f + FR();
        q->alive = 1; q->smoke = 0;
        q->p = p; q->v = v; q->c = c;
        q->size = 0.18f + FR() * 0.14f;
        q->life = q->max = flight * (0.9f + FR() * 0.3f);
        q->grav = 9.0f; q->drag = 0.2f;
    }
}

void FxRing(Vector3 p, Color c, float radius, float life) {
    for (int i = 0; i < MAX_RINGS; i++) {
        Ring *r = &s_rings[i];
        if (r->alive) continue;
        r->alive = 1; r->p = p; r->c = c; r->r = radius; r->life = r->max = life;
        return;
    }
}

void FxSmoke(Vector3 p, int n) {
    for (int k = 0; k < n; k++) {
        Particle *q = NewPart();
        q->alive = 1; q->smoke = 1;
        q->p = (Vector3){p.x + (FR() - 0.5f) * 0.6f, p.y + FR() * 0.3f, p.z + (FR() - 0.5f) * 0.6f};
        q->v = (Vector3){(FR() - 0.5f) * 0.6f, 0.8f + FR() * 0.8f, (FR() - 0.5f) * 0.6f};
        int g = 40 + (int)(FR() * 30);
        q->c = (Color){(unsigned char)g, (unsigned char)g, (unsigned char)(g + 8), 150};
        q->size = 0.7f + FR() * 0.6f;
        q->life = q->max = 1.6f + FR() * 1.2f;
        q->grav = -0.3f; q->drag = 0.8f;
    }
}

void FxExplosion(Vector3 p, float sc) {
    Particle *f = NewPart();
    f->alive = 1; f->smoke = 0; f->p = p; f->v = (Vector3){0, 0.5f, 0};
    f->c = (Color){255, 220, 170, 255}; f->size = 2.2f * sc; f->life = f->max = 0.22f + 0.05f * sc;
    f->grav = 0; f->drag = 0;
    FxBurst(p, (Color){255, 170, 90, 255}, (int)(14 * sc) + 4, 5.0f * sc, 0.32f * sc + 0.1f, 0.6f);
    FxBurst(p, (Color){255, 240, 200, 255}, (int)(8 * sc) + 2, 8.0f * sc, 0.16f, 0.35f);
    FxSmoke(p, (int)(4 * sc) + 2);
}

void FxShake(float amt) { if (amt > g_shake) g_shake = amt; }

void FxUpdate(float dt) {
    g_shake = fmaxf(0, g_shake - dt * 2.5f);
    for (int i = 0; i < MAX_PARTS; i++) {
        Particle *q = &s_parts[i];
        if (!q->alive) continue;
        q->life -= dt;
        if (q->life <= 0) { q->alive = 0; continue; }
        q->v.y -= q->grav * dt;
        float dr = 1.0f / (1.0f + q->drag * dt);
        q->v = Vector3Scale(q->v, dr);
        q->p = Vector3Add(q->p, Vector3Scale(q->v, dt));
        if (q->smoke) q->size += dt * 0.7f;
    }
    for (int i = 0; i < MAX_BEAMS; i++) {
        Beam *b = &s_beams[i];
        if (b->alive && (b->life -= dt) <= 0) b->alive = 0;
    }
    for (int i = 0; i < MAX_RINGS; i++) {
        Ring *r = &s_rings[i];
        if (r->alive && (r->life -= dt) <= 0) r->alive = 0;
    }
}

static Vector3 s_right, s_up;

static void Quad(Vector3 p, float s, Color c) {
    Vector3 r = Vector3Scale(s_right, s * 0.5f), u = Vector3Scale(s_up, s * 0.5f);
    rlColor4ub(c.r, c.g, c.b, c.a);
    rlTexCoord2f(0, 0); rlVertex3f(p.x - r.x - u.x, p.y - r.y - u.y, p.z - r.z - u.z);
    rlTexCoord2f(0, 1); rlVertex3f(p.x - r.x + u.x, p.y - r.y + u.y, p.z - r.z + u.z);
    rlTexCoord2f(1, 1); rlVertex3f(p.x + r.x + u.x, p.y + r.y + u.y, p.z + r.z + u.z);
    rlTexCoord2f(1, 0); rlVertex3f(p.x + r.x - u.x, p.y + r.y - u.y, p.z + r.z - u.z);
}

static Vector3 s_camPos;

void DrawBeam3D(Vector3 a, Vector3 b, float w, Color c) {
    Vector3 dir = Vector3Subtract(b, a);
    Vector3 mid = Vector3Lerp(a, b, 0.5f);
    Vector3 view = Vector3Subtract(s_camPos, mid);
    Vector3 side = Vector3CrossProduct(dir, view);
    float l = Vector3Length(side);
    if (l < 1e-5f) return;
    side = Vector3Scale(side, w * 0.5f / l);
    rlColor4ub(c.r, c.g, c.b, c.a);
    rlTexCoord2f(0, 0.5f); rlVertex3f(a.x - side.x, a.y - side.y, a.z - side.z);
    rlTexCoord2f(1, 0.5f); rlVertex3f(a.x + side.x, a.y + side.y, a.z + side.z);
    rlTexCoord2f(1, 0.5f); rlVertex3f(b.x + side.x, b.y + side.y, b.z + side.z);
    rlTexCoord2f(0, 0.5f); rlVertex3f(b.x - side.x, b.y - side.y, b.z - side.z);
}

void ModelsBeginFrame(Camera3D cam);

void FxDraw(Camera3D cam) {
    s_camPos = cam.position;
    Vector3 fwd = Vector3Normalize(Vector3Subtract(cam.target, cam.position));
    s_right = Vector3Normalize(Vector3CrossProduct(fwd, cam.up));
    s_up = Vector3CrossProduct(s_right, fwd);

    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    rlSetTexture(g_glowTex.id);

    BeginBlendMode(BLEND_ALPHA);
    rlBegin(RL_QUADS);
    for (int i = 0; i < MAX_PARTS; i++) {
        Particle *q = &s_parts[i];
        if (!q->alive || !q->smoke) continue;
        float t = q->life / q->max;
        Color c = q->c; c.a = (unsigned char)(c.a * fminf(1, t * 1.5f) * fminf(1, (1 - t) * 6 + 0.2f));
        Quad(q->p, q->size, c);
    }
    rlEnd();
    rlDrawRenderBatchActive();
    EndBlendMode();

    BeginBlendMode(BLEND_ADDITIVE);
    rlSetTexture(g_glowTex.id);
    rlBegin(RL_QUADS);
    for (int i = 0; i < MAX_PARTS; i++) {
        Particle *q = &s_parts[i];
        if (!q->alive || q->smoke) continue;
        float t = q->life / q->max;
        Color c = q->c;
        float a = fminf(1, t * 2);
        c.r = (unsigned char)(c.r * a); c.g = (unsigned char)(c.g * a); c.b = (unsigned char)(c.b * a);
        Quad(q->p, q->size, c);
    }
    for (int i = 0; i < MAX_BEAMS; i++) {
        Beam *b = &s_beams[i];
        if (!b->alive) continue;
        float t = b->life / b->max;
        Color c = b->c;
        c.r = (unsigned char)(c.r * t); c.g = (unsigned char)(c.g * t); c.b = (unsigned char)(c.b * t);
        DrawBeam3D(b->a, b->b, b->w * (0.6f + 0.4f * t), c);
        Color core = {(unsigned char)(255 * t), (unsigned char)(255 * t), (unsigned char)(255 * t), 255};
        DrawBeam3D(b->a, b->b, b->w * 0.35f, core);
    }
    for (int i = 0; i < MAX_RINGS; i++) {
        Ring *r = &s_rings[i];
        if (!r->alive) continue;
        float t = 1 - r->life / r->max;
        float rad = r->r * (0.15f + 0.85f * sqrtf(t));
        float a = 1 - t;
        Color c = r->c;
        c.r = (unsigned char)(c.r * a); c.g = (unsigned char)(c.g * a); c.b = (unsigned char)(c.b * a);
        int seg = 40;
        for (int s = 0; s < seg; s++) {
            float a0 = s * 2 * PI / seg, a1 = (s + 1) * 2 * PI / seg;
            Vector3 p0 = {r->p.x + cosf(a0) * rad, r->p.y + 0.25f, r->p.z + sinf(a0) * rad};
            Vector3 p1 = {r->p.x + cosf(a1) * rad, r->p.y + 0.25f, r->p.z + sinf(a1) * rad};
            DrawBeam3D(p0, p1, 0.5f + rad * 0.05f, c);
        }
    }
    rlEnd();
    rlDrawRenderBatchActive();
    rlSetTexture(0);
    EndBlendMode();
    rlEnableDepthMask();
    rlEnableBackfaceCulling();
}
