#include "gloam.h"

typedef struct {
    Mesh cube, sph, sphLo, hemi, torus, torusThin;
    Mesh cyl8, cyl12, cyl16, cyl6, cyl4, cyl5;
    bool ok;
} Kit;
static Kit K;

static Material *s_mat;
static Material *s_depthMat;
static Shader s_shader;
static int s_locEmis, s_locMode, s_locFlash, s_locBase, s_locTop, s_locFrac;
static bool s_depth;
static int s_mode;
static float s_flash;
static Color s_ghostCol;

static const Color C_HULL = {212, 218, 226, 255};
static const Color C_HULL2 = {168, 176, 188, 255};
static const Color C_DARK = {50, 56, 66, 255};
static const Color C_DARK2 = {80, 88, 100, 255};
static const Color C_CYAN = {80, 220, 255, 255};
static const Color C_AMBER = {255, 165, 60, 255};
static const Color C_GOLD = {255, 205, 110, 255};
static const Color C_MAG = {215, 110, 255, 255};
static const Color C_TEAL = {90, 255, 200, 255};
static const Color C_STONE = {128, 122, 114, 255};
static const Color C_STONE2 = {98, 94, 90, 255};
static const Color C_VOID = {34, 20, 46, 255};
static const Color C_VOID2 = {54, 32, 72, 255};

/* ---------- mesh generators ---------- */

static Mesh GenLathe(int sides, float rb, float rt, float h, bool smooth, bool caps) {
    int maxV = sides * 6 + (caps ? sides * 6 : 0);
    Mesh m = {0};
    m.vertices = MemAlloc(sizeof(float) * 3 * maxV);
    m.normals = MemAlloc(sizeof(float) * 3 * maxV);
    m.texcoords = MemAlloc(sizeof(float) * 2 * maxV);
    int v = 0;
#define PUT(px, py, pz, nx, ny, nz) do { m.vertices[v*3]=(px); m.vertices[v*3+1]=(py); m.vertices[v*3+2]=(pz); m.normals[v*3]=(nx); m.normals[v*3+1]=(ny); m.normals[v*3+2]=(nz); m.texcoords[v*2]=0; m.texcoords[v*2+1]=0; v++; } while (0)
    float slope = (rb - rt) / (h > 0 ? h : 1);
    for (int i = 0; i < sides; i++) {
        float a0 = (float)i / sides * 2 * PI, a1 = (float)(i + 1) / sides * 2 * PI;
        float c0 = cosf(a0), s0 = sinf(a0), c1 = cosf(a1), s1 = sinf(a1);
        Vector3 b0 = {c0 * rb, 0, s0 * rb}, b1 = {c1 * rb, 0, s1 * rb};
        Vector3 t0 = {c0 * rt, h, s0 * rt}, t1 = {c1 * rt, h, s1 * rt};
        Vector3 n0, n1;
        if (smooth) {
            n0 = Vector3Normalize((Vector3){c0, slope, s0});
            n1 = Vector3Normalize((Vector3){c1, slope, s1});
        } else {
            float am = (a0 + a1) * 0.5f;
            n0 = n1 = Vector3Normalize((Vector3){cosf(am), slope, sinf(am)});
        }
        PUT(b0.x, b0.y, b0.z, n0.x, n0.y, n0.z);
        PUT(t1.x, t1.y, t1.z, n1.x, n1.y, n1.z);
        PUT(b1.x, b1.y, b1.z, n1.x, n1.y, n1.z);
        PUT(b0.x, b0.y, b0.z, n0.x, n0.y, n0.z);
        PUT(t0.x, t0.y, t0.z, n0.x, n0.y, n0.z);
        PUT(t1.x, t1.y, t1.z, n1.x, n1.y, n1.z);
        if (caps) {
            if (rt > 0) { PUT(0, h, 0, 0, 1, 0); PUT(t1.x, t1.y, t1.z, 0, 1, 0); PUT(t0.x, t0.y, t0.z, 0, 1, 0); }
            if (rb > 0) { PUT(0, 0, 0, 0, -1, 0); PUT(b0.x, b0.y, b0.z, 0, -1, 0); PUT(b1.x, b1.y, b1.z, 0, -1, 0); }
        }
    }
#undef PUT
    m.vertexCount = v;
    m.triangleCount = v / 3;
    UploadMesh(&m, false);
    return m;
}

static Mesh GenTorusFlat(float R, float r, int seg, int sides) {
    int maxV = seg * sides * 6;
    Mesh m = {0};
    m.vertices = MemAlloc(sizeof(float) * 3 * maxV);
    m.normals = MemAlloc(sizeof(float) * 3 * maxV);
    m.texcoords = MemAlloc(sizeof(float) * 2 * maxV);
    int v = 0;
    for (int i = 0; i < seg; i++)
        for (int j = 0; j < sides; j++) {
            float u[2] = {(float)i / seg * 2 * PI, (float)(i + 1) / seg * 2 * PI};
            float w[2] = {(float)j / sides * 2 * PI, (float)(j + 1) / sides * 2 * PI};
            Vector3 P[2][2], N[2][2];
            for (int a = 0; a < 2; a++)
                for (int b = 0; b < 2; b++) {
                    Vector3 c = {cosf(u[a]) * R, 0, sinf(u[a]) * R};
                    Vector3 n = {cosf(u[a]) * cosf(w[b]), sinf(w[b]), sinf(u[a]) * cosf(w[b])};
                    N[a][b] = n;
                    P[a][b] = Vector3Add(c, Vector3Scale(n, r));
                }
            int ord[6][2] = {{0, 0}, {1, 1}, {1, 0}, {0, 0}, {0, 1}, {1, 1}};
            for (int k = 0; k < 6; k++) {
                Vector3 p = P[ord[k][0]][ord[k][1]], n = N[ord[k][0]][ord[k][1]];
                m.vertices[v * 3] = p.x; m.vertices[v * 3 + 1] = p.y; m.vertices[v * 3 + 2] = p.z;
                m.normals[v * 3] = n.x; m.normals[v * 3 + 1] = n.y; m.normals[v * 3 + 2] = n.z;
                m.texcoords[v * 2] = 0; m.texcoords[v * 2 + 1] = 0;
                v++;
            }
        }
    m.vertexCount = v;
    m.triangleCount = v / 3;
    UploadMesh(&m, false);
    return m;
}

void ModelsInit(void) {
    K.cube = GenMeshCube(1, 1, 1);
    K.sph = GenMeshSphere(1, 16, 20);
    K.sphLo = GenMeshSphere(1, 8, 10);
    K.hemi = GenMeshHemiSphere(1, 10, 20);
    K.torus = GenTorusFlat(1, 0.18f, 28, 10);
    K.torusThin = GenTorusFlat(1, 0.06f, 32, 6);
    K.cyl16 = GenLathe(16, 1, 1, 1, true, true);
    K.cyl12 = GenLathe(12, 1, 1, 1, true, true);
    K.cyl8 = GenLathe(8, 1, 1, 1, false, true);
    K.cyl6 = GenLathe(6, 1, 1, 1, false, true);
    K.cyl5 = GenLathe(5, 1, 1, 1, false, true);
    K.cyl4 = GenLathe(4, 1, 1, 1, false, true);
    K.ok = true;
}

/* custom tapered meshes cached by key */
typedef struct { int sides; float rb, rt; bool smooth, caps; Mesh m; } TaperCache;
static TaperCache s_tc[96];
static int s_tcN;
static Mesh Taper(int sides, float rb, float rt, bool smooth, bool caps) {
    for (int i = 0; i < s_tcN; i++) {
        TaperCache *t = &s_tc[i];
        if (t->sides == sides && fabsf(t->rb - rb) < 1e-4f && fabsf(t->rt - rt) < 1e-4f && t->smooth == smooth && t->caps == caps) return t->m;
    }
    Mesh m = GenLathe(sides, rb, rt, 1, smooth, caps);
    if (s_tcN < 96) s_tc[s_tcN++] = (TaperCache){sides, rb, rt, smooth, caps, m};
    return m;
}

/* ---------- part drawing ---------- */

static void SetEmis(float r, float g, float b) {
    float e[3] = {r, g, b};
    SetShaderValue(s_shader, s_locEmis, e, SHADER_UNIFORM_VEC3);
}

static void Part(Mesh m, Matrix local, Matrix root, Color c, float emis) {
    Matrix w = MatrixMultiply(local, root);
    if (s_depth) { DrawMesh(m, *s_depthMat, w); return; }
    Material mat = *s_mat;
    if (s_mode == 2) mat.maps[MATERIAL_MAP_DIFFUSE].color = s_ghostCol;
    else mat.maps[MATERIAL_MAP_DIFFUSE].color = c;
    if (s_mode == 0) SetEmis(c.r / 255.0f * emis, c.g / 255.0f * emis, c.b / 255.0f * emis);
    DrawMesh(m, mat, w);
}

static Matrix TRS(float tx, float ty, float tz, float rx, float ry, float rz, float sx, float sy, float sz) {
    Matrix s = MatrixScale(sx, sy, sz);
    Matrix r = MatrixRotateXYZ((Vector3){rx, ry, rz});
    Matrix t = MatrixTranslate(tx, ty, tz);
    return MatrixMultiply(MatrixMultiply(s, r), t);
}
static Matrix T(float x, float y, float z) { return MatrixTranslate(x, y, z); }
static Matrix TS(float x, float y, float z, float sx, float sy, float sz) { return MatrixMultiply(MatrixScale(sx, sy, sz), MatrixTranslate(x, y, z)); }

static void Strut(Vector3 a, Vector3 b, float th, Matrix root, Color c) {
    Vector3 d = Vector3Subtract(b, a);
    float len = Vector3Length(d);
    if (len < 1e-4f) return;
    Vector3 dir = Vector3Scale(d, 1 / len);
    Vector3 up = {0, 1, 0};
    Vector3 axis = Vector3CrossProduct(up, dir);
    float al = Vector3Length(axis);
    Matrix rot = MatrixIdentity();
    if (al > 1e-5f) rot = MatrixRotate(Vector3Scale(axis, 1 / al), acosf(Clampf(Vector3DotProduct(up, dir), -1, 1)));
    else if (dir.y < 0) rot = MatrixRotateX(PI);
    Matrix m = MatrixMultiply(MatrixMultiply(MatrixScale(th, len, th), rot), MatrixTranslate(a.x, a.y, a.z));
    Part(K.cyl8, m, root, c, 0);
}

static void Plinth(float r, Matrix root) {
    Part(Taper(8, r, r * 0.9f, false, true), TS(0, 0, 0, 1, 0.2f, 1), root, C_DARK, 0);
    Part(Taper(8, r * 0.86f, r * 0.8f, false, true), TS(0, 0.2f, 0, 1, 0.06f, 1), root, C_DARK2, 0);
}

static void SquarePlate(float s, Matrix root) {
    Part(K.cube, TS(0, 0.1f, 0, s, 0.2f, s), root, C_DARK, 0);
    Part(K.cube, TS(0, 0.24f, 0, s * 0.9f, 0.08f, s * 0.9f), root, C_DARK2, 0);
}

static float Pulse(float t, float sp) { return 0.5f + 0.5f * sinf(t * sp); }

/* ---------- unit models ---------- */

static void ModelLantern(const Unit *u, Matrix root) {
    float a = u->anim;
    float lift = u->state != US_IDLE ? u->alt : 0;
    float legLen = fmaxf(0.25f, 1.05f - lift * 0.5f);
    float plat = 1.0f;
    for (int i = 0; i < 4; i++) {
        float ang = PI * 0.25f + i * PI * 0.5f;
        float lx = cosf(ang) * 1.75f, lz = sinf(ang) * 1.75f;
        Part(K.cyl12, TS(lx, plat - legLen, lz, 0.15f, legLen, 0.15f), root, C_DARK, 0);
        Part(Taper(8, 0.36f, 0.3f, false, true), TS(lx, plat - legLen, lz, 1, 0.12f, 1), root, C_DARK2, 0);
        Strut((Vector3){lx * 0.6f, plat, lz * 0.6f}, (Vector3){lx, plat - legLen * 0.55f, lz}, 0.07f, root, C_HULL2);
    }
    Part(Taper(6, 0.25f, 2.0f, false, true), TS(0, plat - 0.65f, 0, 1, 0.65f, 1), root, C_DARK, 0);
    float thr = u->state != US_IDLE ? 1.6f : 0.35f;
    for (int i = 0; i < 3; i++) {
        float ang = i * 2 * PI / 3 + 0.5f;
        Part(K.sphLo, TS(cosf(ang) * 0.95f, plat - 0.55f, sinf(ang) * 0.95f, 0.2f, 0.12f, 0.2f), root, C_CYAN, thr);
    }
    Part(Taper(6, 2.35f, 2.3f, false, true), TS(0, plat, 0, 1, 0.34f, 1), root, C_DARK2, 0);
    Part(Taper(6, 2.2f, 2.12f, false, true), TS(0, plat + 0.34f, 0, 1, 0.12f, 1), root, C_HULL, 0);
    Part(K.torusThin, TRS(0, plat + 0.46f, 0, 0, PI / 6, 0, 2.2f, 1.0f, 2.2f), root, C_CYAN, 0.9f);
    float ty = plat + 0.46f;
    Part(Taper(16, 0.95f, 0.75f, true, true), TS(0, ty, 0, 1, 1.4f, 1), root, C_HULL, 0);
    Part(K.torus, TS(0, ty + 0.8f, 0, 0.88f, 0.9f, 0.88f), root, C_DARK, 0);
    Part(Taper(16, 0.62f, 0.5f, true, true), TS(0, ty + 1.4f, 0, 1, 0.6f, 1), root, C_HULL2, 0);
    float cy = ty + 2.55f;
    float glow = 1.4f + 0.4f * Pulse(a, 2.2f);
    Part(K.sph, TS(0, cy, 0, 0.55f, 0.55f, 0.55f), root, C_GOLD, glow);
    for (int i = 0; i < 4; i++) {
        float ang = i * PI * 0.5f + a * 0.2f;
        Part(K.cube, TS(cosf(ang) * 0.66f, cy, sinf(ang) * 0.66f, 0.07f, 1.15f, 0.07f), root, C_DARK, 0);
    }
    Part(K.torus, TS(0, cy - 0.55f, 0, 0.68f, 0.6f, 0.68f), root, C_DARK, 0);
    Part(Taper(12, 0.6f, 0.06f, true, true), TS(0, cy + 0.55f, 0, 1, 0.4f, 1), root, C_HULL2, 0);
    Part(K.torusThin, TRS(0, cy, 0, 0.5f, a * 0.8f, 0.2f, 1.05f, 1.05f, 1.05f), root, C_CYAN, 1.0f);
    Part(K.torusThin, TRS(0, cy, 0, -0.7f, -a * 0.6f, 0.4f, 1.2f, 1.2f, 1.2f), root, C_CYAN, 0.8f);
    for (int i = 0; i < 3; i++) {
        float ang = PI / 6 + i * 2 * PI / 3;
        float x = cosf(ang) * 1.55f, z = sinf(ang) * 1.55f;
        Part(Taper(8, 0.32f, 0.25f, false, true), TS(x, ty, z, 1, 0.95f, 1), root, C_HULL, 0);
        Part(K.sphLo, TS(x, ty + 1.02f, z, 0.12f, 0.12f, 0.12f), root, C_CYAN, 1.2f);
        float ang2 = ang + PI / 3;
        float x2 = cosf(ang2) * 1.5f, z2 = sinf(ang2) * 1.5f;
        Part(K.cube, TRS(x2, ty + 0.17f, z2, 0, -ang2, 0, 0.55f, 0.34f, 0.7f), root, C_HULL2, 0);
        Part(K.cube, TRS(x2, ty + 0.2f, z2, 0, -ang2, 0, 0.57f, 0.06f, 0.5f), root, C_CYAN, 0.7f);
    }
}

static void ModelLink(const Unit *u, Matrix root) {
    Part(Taper(8, 0.36f, 0.30f, false, true), TS(0, 0, 0, 1, 0.14f, 1), root, C_DARK, 0);
    Part(Taper(10, 0.075f, 0.05f, true, true), TS(0, 0.14f, 0, 1, 1.0f, 1), root, C_HULL, 0);
    for (int i = 0; i < 3; i++) {
        float ang = i * 2 * PI / 3;
        Part(K.cube, TRS(cosf(ang) * 0.12f, 0.32f, sinf(ang) * 0.12f, 0, -ang, 0, 0.16f, 0.32f, 0.03f), root, C_HULL2, 0);
    }
    Part(K.torus, TS(0, 0.8f, 0, 0.11f, 0.15f, 0.11f), root, C_DARK2, 0);
    float on = u->connected ? 1.3f : 0.25f;
    Part(K.sphLo, TS(0, 1.25f, 0, 0.13f, 0.13f, 0.13f), root, C_CYAN, on);
}

static void ModelMast(const Unit *u, Matrix root) {
    Part(Taper(8, 0.85f, 0.75f, false, true), TS(0, 0, 0, 1, 0.2f, 1), root, C_DARK, 0);
    Part(Taper(6, 0.32f, 0.12f, false, true), TS(0, 0.2f, 0, 1, 2.55f, 1), root, C_HULL, 0);
    for (int i = 0; i < 3; i++) {
        float ang = i * 2 * PI / 3 + 0.3f;
        Strut((Vector3){cosf(ang) * 0.68f, 0.2f, sinf(ang) * 0.68f}, (Vector3){cosf(ang) * 0.2f, 1.6f, sinf(ang) * 0.2f}, 0.05f, root, C_HULL2);
    }
    Part(K.torus, TS(0, 1.6f, 0, 0.3f, 0.3f, 0.3f), root, C_DARK2, 0);
    Part(Taper(14, 0.08f, 0.45f, true, false), TS(0, 2.72f, 0, 1, 0.26f, 1), root, C_HULL2, 0);
    float on = u->connected ? 1.4f : 0.3f;
    Part(K.sphLo, TS(0, 3.02f, 0, 0.1f, 0.1f, 0.1f), root, C_CYAN, on);
}

static void ModelDynamo(const Unit *u, Matrix root) {
    float a = u->anim;
    Part(K.cube, TS(0, 0.09f, 0, 1.7f, 0.18f, 1.7f), root, C_DARK, 0);
    for (int i = 0; i < 4; i++) {
        float x = (i & 1) ? 0.62f : -0.62f, z = (i & 2) ? 0.62f : -0.62f;
        Part(K.cube, TS(x, 0.3f, z, 0.32f, 0.26f, 0.32f), root, C_DARK2, 0);
        Part(K.cube, TS(x, 0.3f, z, 0.34f, 0.05f, 0.34f), root, C_AMBER, 0.8f);
    }
    Part(Taper(16, 0.62f, 0.55f, true, true), TS(0, 0.18f, 0, 1, 0.62f, 1), root, C_HULL, 0);
    float on = (u->connected && u->enabled) ? 1.0f : 0.2f;
    Part(K.sph, TS(0, 0.95f, 0, 0.3f, 0.3f, 0.3f), root, C_AMBER, on * (1.2f + 0.5f * Pulse(a, 3)));
    float spin = on > 0.5f ? a * 3.0f : a * 0.3f;
    for (int i = 0; i < 3; i++)
        Part(K.cube, TRS(0, 1.05f, 0, 0, spin + i * 2 * PI / 3, 0.25f, 0.95f, 0.04f, 0.14f), root, C_HULL2, 0);
    Part(K.torus, TS(0, 1.05f, 0, 0.16f, 0.4f, 0.16f), root, C_DARK, 0);
}

static void ModelAccum(const Unit *u, Matrix root) {
    Part(K.cube, TS(0, 0.09f, 0, 1.7f, 0.18f, 1.7f), root, C_DARK, 0);
    float fill = G.energyMax > 0 ? G.energy / G.energyMax : 0;
    if (g_screen != SCR_GAME) fill = 0.7f;
    for (int i = 0; i < 4; i++) {
        float x = (i & 1) ? 0.42f : -0.42f, z = (i & 2) ? 0.42f : -0.42f;
        Part(K.cyl12, TS(x, 0.18f, z, 0.26f, 0.85f, 0.26f), root, C_HULL, 0);
        Part(K.cyl12, TS(x, 0.42f, z, 0.275f, 0.32f * fmaxf(0.1f, fill), 0.275f), root, C_AMBER, 0.4f + fill);
        Part(K.cyl8, TS(x, 1.03f, z, 0.2f, 0.08f, 0.2f), root, C_DARK2, 0);
    }
    Part(K.cube, TS(0, 0.45f, 0, 0.3f, 0.55f, 0.3f), root, C_DARK2, 0);
    (void)u;
}

static void ModelDrill(const Unit *u, Matrix root) {
    float a = u->anim;
    Part(K.cube, TS(0, 0.09f, 0, 1.75f, 0.18f, 1.75f), root, C_DARK, 0);
    Part(K.torus, TS(0, 0.2f, 0, 0.42f, 0.3f, 0.42f), root, C_AMBER, 0.9f);
    for (int i = 0; i < 4; i++) {
        float x = (i & 1) ? 0.72f : -0.72f, z = (i & 2) ? 0.72f : -0.72f;
        Strut((Vector3){x, 0.15f, z}, (Vector3){0, 1.6f, 0}, 0.055f, root, C_HULL2);
    }
    Part(K.cube, TS(0, 1.62f, 0, 0.36f, 0.3f, 0.36f), root, C_DARK, 0);
    bool on = u->connected && u->enabled;
    float bob = on ? sinf(a * 3) * 0.16f : 0;
    Part(K.cyl12, TS(0, 0.42f + bob, 0, 0.1f, 1.15f, 0.1f), root, C_HULL, 0);
    Part(Taper(10, 0.03f, 0.17f, false, true), TS(0, 0.22f + bob, 0, 1, 0.22f, 1), root, C_AMBER, on ? 1.2f : 0.3f);
    Part(K.cube, TS(0.62f, 0.45f, -0.55f, 0.38f, 0.5f, 0.34f), root, C_DARK2, 0);
}

static void ModelForge(const Unit *u, Matrix root) {
    float a = u->anim;
    SquarePlate(2.7f, root);
    for (int s = -1; s <= 1; s += 2) {
        Part(K.cyl16, TS(s * 0.7f, 0.3f, -0.45f, 0.5f, 1.15f, 0.5f), root, C_HULL, 0);
        Part(K.sph, TS(s * 0.7f, 1.45f, -0.45f, 0.5f, 0.25f, 0.5f), root, C_HULL2, 0);
        Part(K.torus, TS(s * 0.7f, 0.85f, -0.45f, 0.52f, 0.35f, 0.52f), root, C_DARK, 0);
        Strut((Vector3){s * 0.55f, 1.1f, -0.2f}, (Vector3){s * 0.2f, 0.95f, 0.45f}, 0.07f, root, C_DARK2);
    }
    float glow = 0.5f + u->charge * (1.0f + 0.4f * Pulse(a, 4));
    if (g_screen != SCR_GAME) glow = 1.3f;
    Part(K.sph, TS(0, 0.9f, 0.55f, 0.45f, 0.45f, 0.45f), root, C_GOLD, glow);
    Part(K.torus, TS(0, 0.9f, 0.55f, 0.52f, 0.4f, 0.52f), root, C_DARK, 0);
    Part(K.cyl8, TS(1.0f, 0.3f, 0.9f, 0.15f, 1.35f, 0.15f), root, C_DARK2, 0);
    Part(K.cyl8, TS(1.0f, 1.62f, 0.9f, 0.17f, 0.08f, 0.17f), root, C_AMBER, 0.6f + u->charge);
}

static Matrix TurretRoot(const Unit *u, Matrix root, float py) {
    return MatrixMultiply(MatrixMultiply(MatrixRotateY(u->yaw), MatrixTranslate(0, py, 0)), root);
}
static Matrix BarrelRoot(float pitch, Matrix turret, float py, float pz) {
    return MatrixMultiply(MatrixMultiply(MatrixRotateX(-pitch), MatrixTranslate(0, py, pz)), turret);
}

static void ModelLancer(const Unit *u, Matrix root) {
    Plinth(0.9f, root);
    Part(K.cyl16, TS(0, 0.26f, 0, 0.55f, 0.14f, 0.55f), root, C_DARK2, 0);
    Matrix tr = TurretRoot(u, root, 0.4f);
    Part(K.sph, TS(0, 0.22f, 0, 0.42f, 0.32f, 0.48f), tr, C_HULL, 0);
    Part(K.cube, TS(0.38f, 0.22f, -0.05f, 0.12f, 0.3f, 0.55f), tr, C_HULL2, 0);
    Part(K.cube, TS(-0.38f, 0.22f, -0.05f, 0.12f, 0.3f, 0.55f), tr, C_HULL2, 0);
    Part(K.sphLo, TS(0, 0.52f, -0.12f, 0.09f, 0.09f, 0.09f), tr, C_CYAN, 1.1f);
    float p = Clampf(u->pitch, -0.5f, 0.7f);
    Matrix br = BarrelRoot(p, tr, 0.25f, 0.15f);
    float rc = u->recoil * 0.12f;
    Part(K.cyl12, TRS(0, 0, 0.05f - rc, PI / 2, 0, 0, 0.085f, 0.85f, 0.085f), br, C_HULL2, 0);
    Part(K.torus, TRS(0, 0, 0.9f - rc, PI / 2, 0, 0, 0.1f, 0.25f, 0.1f), br, C_CYAN, 1.0f + u->recoil * 1.5f);
}

static void ModelLobber(const Unit *u, Matrix root) {
    Plinth(0.9f, root);
    Matrix tr = TurretRoot(u, root, 0.26f);
    Part(Taper(10, 0.56f, 0.46f, false, true), TS(0, 0, 0, 1, 0.42f, 1), tr, C_HULL, 0);
    Part(K.cube, TS(0, 0.25f, -0.4f, 0.5f, 0.3f, 0.25f), tr, C_DARK2, 0);
    float rc = u->recoil * 0.15f;
    Matrix br = BarrelRoot(0.95f, tr, 0.42f, 0.05f);
    Part(K.cyl16, TRS(0, 0, -0.1f - rc, PI / 2, 0, 0, 0.19f, 0.8f, 0.19f), br, C_HULL2, 0);
    Part(K.cyl16, TRS(0, 0, 0.35f - rc, PI / 2, 0, 0, 0.21f, 0.12f, 0.21f), br, C_AMBER, 0.6f + u->recoil * 1.5f);
    Part(K.cyl12, TRS(0, 0, 0.69f - rc, PI / 2, 0, 0, 0.12f, 0.02f, 0.12f), br, C_DARK, 0);
}

static void ModelMister(const Unit *u, Matrix root) {
    Plinth(0.9f, root);
    Part(K.sph, TS(0, 0.66f, 0, 0.42f, 0.42f, 0.42f), root, C_GOLD, 0.55f + 0.15f * Pulse(u->anim, 2));
    Part(K.torus, TS(0, 0.66f, 0, 0.45f, 0.35f, 0.45f), root, C_HULL, 0);
    Part(K.torus, TRS(0, 0.66f, 0, PI / 2, 0, 0, 0.45f, 0.35f, 0.45f), root, C_HULL, 0);
    Matrix tr = TurretRoot(u, root, 1.0f);
    Part(K.cyl8, TS(0, -0.05f, 0, 0.14f, 0.18f, 0.14f), tr, C_DARK2, 0);
    Matrix br = BarrelRoot(Clampf(u->pitch, -0.6f, 0.6f), tr, 0.05f, 0.05f);
    Part(K.cyl12, TRS(0, 0, 0, PI / 2, 0, 0, 0.07f, 0.6f, 0.07f), br, C_HULL2, 0);
    Part(Taper(10, 0.07f, 0.13f, true, true), TRS(0, 0, 0.6f, PI / 2, 0, 0, 1, 0.12f, 1), br, C_GOLD, 1.0f);
}

static void ModelSkeet(const Unit *u, Matrix root) {
    Part(Taper(8, 0.4f, 0.34f, false, true), TS(0, 0, 0, 1, 0.14f, 1), root, C_DARK, 0);
    Part(Taper(10, 0.13f, 0.1f, true, true), TS(0, 0.14f, 0, 1, 1.05f, 1), root, C_HULL, 0);
    Matrix tr = TurretRoot(u, root, 1.25f);
    Part(K.cube, TS(0, 0.05f, -0.02f, 0.34f, 0.18f, 0.32f), tr, C_HULL2, 0);
    Matrix br = BarrelRoot(Clampf(u->pitch, -0.2f, 1.3f), tr, 0.06f, 0.1f);
    for (int s = -1; s <= 1; s += 2)
        Part(K.cyl8, TRS(s * 0.08f, 0, 0, PI / 2, 0, 0, 0.03f, 0.52f, 0.03f), br, C_DARK, 0);
    Matrix dr = MatrixMultiply(MatrixMultiply(MatrixRotateY(u->anim * 2.5f), MatrixTranslate(0, 0.2f, -0.08f)), tr);
    Part(Taper(12, 0.03f, 0.18f, true, false), TRS(0, 0, 0, 0.5f, 0, 0, 1, 0.1f, 1), dr, C_HULL, 0);
    Part(K.sphLo, TS(0, 0.06f, 0, 0.04f, 0.04f, 0.04f), dr, C_CYAN, 1.2f);
}

static void ModelBulwark(const Unit *u, Matrix root) {
    Plinth(0.9f, root);
    Part(Taper(8, 0.36f, 0.26f, false, true), TS(0, 0.26f, 0, 1, 0.62f, 1), root, C_HULL, 0);
    for (int i = 0; i < 4; i++) {
        float ang = i * PI * 0.5f + PI / 4;
        Part(K.cube, TRS(cosf(ang) * 0.38f, 0.5f, sinf(ang) * 0.38f, 0, -ang, 0, 0.36f, 0.5f, 0.06f), root, C_HULL2, 0);
    }
    float ch = g_screen == SCR_GAME ? u->charge : 1.0f;
    Part(K.hemi, TS(0, 0.88f, 0, 0.4f, 0.4f, 0.4f), root, C_CYAN, 0.3f + ch * (0.9f + 0.3f * Pulse(u->anim, 3)));
}

static void ModelShaper(const Unit *u, Matrix root) {
    Plinth(0.9f, root);
    Part(Taper(8, 0.2f, 0.14f, false, true), TS(0, 0.26f, 0, 1, 0.66f, 1), root, C_HULL2, 0);
    Part(K.torusThin, TS(0, 0.95f, 0, 0.42f, 1, 0.42f), root, C_TEAL, 0.9f);
    float bob = sinf(u->anim * 2) * 0.08f;
    Matrix cr = MatrixMultiply(MatrixMultiply(MatrixRotateY(u->anim * 1.4f), MatrixTranslate(0, 1.32f + bob, 0)), root);
    Part(Taper(4, 0.26f, 0.0f, false, false), TS(0, 0, 0, 1, 0.34f, 1), cr, C_TEAL, 1.1f);
    Part(Taper(4, 0.26f, 0.0f, false, false), TRS(0, 0, 0, PI, 0, 0, 1, 0.3f, 1), cr, C_TEAL, 0.8f);
}

static void ModelSeverer(const Unit *u, Matrix root) {
    Plinth(0.9f, root);
    for (int i = 0; i < 3; i++) {
        float ang = i * 2 * PI / 3;
        float x = cosf(ang) * 0.55f, z = sinf(ang) * 0.55f;
        Matrix m = MatrixMultiply(MatrixMultiply(MatrixMultiply(MatrixScale(0.18f, 1.45f, 0.18f), MatrixRotateZ(0.32f)), MatrixRotateY(-ang)), MatrixTranslate(x, 0.24f, z));
        Part(Taper(6, 1, 0.15f, false, true), m, root, C_HULL2, 0);
    }
    float ch = u->complete ? 0.6f + u->charge * 1.2f : 0.4f;
    Part(K.sph, TS(0, 1.35f, 0, 0.26f, 0.26f, 0.26f), root, C_MAG, ch + 0.3f * Pulse(u->anim, 6));
    Part(K.torusThin, TRS(0, 1.35f, 0, 0.6f, u->anim * 3, 0, 0.45f, 0.45f, 0.45f), root, C_MAG, ch);
}

static void ModelColossus(const Unit *u, Matrix root) {
    SquarePlate(2.8f, root);
    Part(K.cyl16, TS(0, 0.28f, 0, 1.15f, 0.25f, 1.15f), root, C_DARK2, 0);
    Matrix tr = TurretRoot(u, root, 0.53f);
    Part(K.cube, TS(0, 0.4f, -0.2f, 1.4f, 0.8f, 1.7f), tr, C_HULL, 0);
    Part(K.cube, TS(0.82f, 0.38f, -0.2f, 0.22f, 0.6f, 1.4f), tr, C_HULL2, 0);
    Part(K.cube, TS(-0.82f, 0.38f, -0.2f, 0.22f, 0.6f, 1.4f), tr, C_HULL2, 0);
    Part(K.cube, TS(0, 0.5f, -1.2f, 1.0f, 0.55f, 0.45f), tr, C_DARK, 0);
    Part(K.cube, TS(0, 0.83f, -0.4f, 0.8f, 0.06f, 0.5f), tr, C_CYAN, 0.7f);
    float p = Clampf(u->pitch, 0.0f, 1.0f);
    float rc = u->recoil * 0.4f;
    Matrix br = BarrelRoot(p, tr, 0.5f, 0.55f);
    Part(Taper(16, 0.24f, 0.19f, true, true), TRS(0, 0, -0.1f - rc, PI / 2, 0, 0, 1, 2.8f, 1), br, C_HULL2, 0);
    for (int i = 0; i < 3; i++)
        Part(K.torus, TRS(0, 0, 0.5f + i * 0.55f - rc, PI / 2, 0, 0, 0.26f, 0.5f, 0.26f), br, C_CYAN, 0.8f + u->recoil * 2);
    Part(K.cube, TS(0, 0, 2.75f - rc, 0.42f, 0.42f, 0.25f), br, C_DARK, 0);
}

static void ModelAerie(const Unit *u, Matrix root) {
    Part(Taper(8, 1.42f, 1.36f, false, true), TS(0, 0, 0, 1, 0.18f, 1), root, C_DARK, 0);
    Part(Taper(8, 1.3f, 1.28f, false, true), TS(0, 0.18f, 0, 1, 0.05f, 1), root, C_DARK2, 0);
    Part(K.torusThin, TS(0, 0.24f, 0, 0.95f, 0.5f, 0.95f), root, C_TEAL, 0.9f);
    Part(K.cube, TS(0, 0.235f, 0, 1.2f, 0.01f, 0.08f), root, C_TEAL, 0.6f);
    Part(K.cube, TS(0, 0.235f, 0, 0.08f, 0.01f, 1.2f), root, C_TEAL, 0.6f);
    Part(K.cube, TS(1.05f, 0.62f, -1.05f, 0.4f, 0.9f, 0.4f), root, C_HULL, 0);
    Part(K.cube, TS(1.05f, 0.95f, -1.05f, 0.42f, 0.12f, 0.42f), root, C_CYAN, 0.9f);
    float arm = u->ammo / UDEF[U_AERIE].ammoMax;
    if (g_screen != SCR_GAME) arm = 1;
    for (int i = 0; i < 4; i++) {
        float ang = i * PI * 0.5f;
        Part(K.sphLo, TS(cosf(ang) * 1.25f, 0.26f, sinf(ang) * 1.25f, 0.07f, 0.07f, 0.07f), root, arm >= 0.99f ? C_TEAL : C_AMBER, 1.2f);
    }
}

static void ModelUplink(const Unit *u, Matrix root) {
    SquarePlate(2.8f, root);
    Part(Taper(12, 0.7f, 0.45f, true, true), TS(0, 0.28f, 0, 1, 0.55f, 1), root, C_HULL, 0);
    rlDisableBackfaceCulling();
    Part(Taper(20, 0.15f, 1.25f, true, false), TS(0, 0.75f, 0, 1, 0.55f, 1), root, C_HULL2, 0);
    rlEnableBackfaceCulling();
    Part(Taper(8, 0.1f, 0.02f, false, true), TS(0, 0.8f, 0, 1, 1.35f, 1), root, C_HULL, 0);
    float ch = g_screen == SCR_GAME ? u->charge : 1.0f;
    for (int i = 0; i < 3; i++)
        Part(K.torusThin, TRS(0, 1.15f + i * 0.28f, 0, 0, u->anim * (1 + i), 0, 0.22f - i * 0.04f, 1, 0.22f - i * 0.04f), root, C_CYAN, 0.3f + ch * 0.9f);
    Part(K.sph, TS(0, 2.18f, 0, 0.15f, 0.15f, 0.15f), root, C_GOLD, 0.3f + ch * 1.6f);
}

static void ModelBeacon(const Unit *u, Matrix root) {
    Part(K.cube, TS(0, 0.12f, 0, 1.8f, 0.25f, 1.8f), root, C_STONE, 0);
    Part(K.cube, TS(0, 0.34f, 0, 1.4f, 0.2f, 1.4f), root, C_STONE2, 0);
    Part(Taper(4, 0.42f, 0.25f, false, true), TRS(0, 0.44f, 0, 0, PI / 4, 0, 1, 2.4f, 1), root, C_STONE2, 0);
    Part(Taper(4, 0.27f, 0.0f, false, true), TRS(0, 2.84f, 0, 0, PI / 4, 0, 1, 0.4f, 1), root, C_STONE, 0);
    float f = u->complete ? 1.0f : Clampf(u->built / UDEF[U_BEACON].cost, 0, 1) * 0.6f;
    for (int i = 0; i < 3; i++) {
        float y = 0.9f + i * 0.6f;
        float r = 0.42f - (y - 0.44f) / 2.4f * 0.17f + 0.015f;
        Part(Taper(4, r, r, false, false), TRS(0, y, 0, 0, PI / 4, 0, 1, 0.07f, 1), root, f > 0.05f ? C_GOLD : C_DARK, f * (1.2f + 0.3f * Pulse(u->anim, 2 + i)));
    }
}

static void ModelCache(const Unit *u, Matrix root) {
    Color c = u->kind == CACHE_ORE ? C_AMBER : (u->kind == CACHE_LUMEN ? C_GOLD : C_CYAN);
    Part(K.cube, TS(0, 0.2f, 0, 0.62f, 0.38f, 0.62f), root, C_DARK2, 0);
    Part(K.cube, TS(0, 0.42f, 0, 0.66f, 0.08f, 0.66f), root, C_HULL, 0);
    Part(K.cube, TS(0, 0.22f, 0, 0.64f, 0.06f, 0.64f), root, c, 1.0f);
    Part(K.sphLo, TS(0, 0.52f, 0, 0.07f, 0.07f, 0.07f), root, c, 0.5f + 1.2f * Pulse(u->anim, 4));
}

void DrawUnitModel(const Unit *u, Vector3 pos, float alpha, int mode) {
    (void)alpha;
    extern Material *RenderUnitMaterial(void);
    extern Material *RenderDepthMaterial(void);
    extern Shader RenderUnitShader(void);
    s_mat = RenderUnitMaterial();
    s_depthMat = RenderDepthMaterial();
    s_shader = RenderUnitShader();
    s_depth = mode == 3;
    s_mode = mode == 3 ? 0 : mode;
    if (!s_depth) {
        s_locEmis = GetShaderLocation(s_shader, "emis");
        s_locMode = GetShaderLocation(s_shader, "mode");
        s_locFlash = GetShaderLocation(s_shader, "flash");
        int m = s_mode;
        SetShaderValue(s_shader, s_locMode, &m, SHADER_UNIFORM_INT);
        float fl = (mode == 0 && u->hurtT < 0.12f) ? 1.0f : 0.0f;
        SetShaderValue(s_shader, s_locFlash, &fl, SHADER_UNIFORM_FLOAT);
        SetEmis(0, 0, 0);
    }
    Matrix root = MatrixTranslate(pos.x, pos.y + 0.01f, pos.z);
    if (u->type != U_LANTERN && (u->state == US_IDLE || s_mode != 0)) {
        float fs = UDEF[u->type].size * 0.86f;
        Part(K.cube, TS(0, -0.33f, 0, fs, 0.6f, fs), root, C_DARK, 0);
    }
    switch (u->type) {
    case U_LANTERN: ModelLantern(u, root); break;
    case U_LINK: ModelLink(u, root); break;
    case U_MAST: ModelMast(u, root); break;
    case U_DYNAMO: ModelDynamo(u, root); break;
    case U_ACCUM: ModelAccum(u, root); break;
    case U_DRILL: ModelDrill(u, root); break;
    case U_FORGE: ModelForge(u, root); break;
    case U_LANCER: ModelLancer(u, root); break;
    case U_LOBBER: ModelLobber(u, root); break;
    case U_MISTER: ModelMister(u, root); break;
    case U_SKEET: ModelSkeet(u, root); break;
    case U_BULWARK: ModelBulwark(u, root); break;
    case U_SHAPER: ModelShaper(u, root); break;
    case U_SEVERER: ModelSeverer(u, root); break;
    case U_COLOSSUS: ModelColossus(u, root); break;
    case U_AERIE: ModelAerie(u, root); break;
    case U_UPLINK: ModelUplink(u, root); break;
    case U_BEACON: ModelBeacon(u, root); break;
    case U_CACHE: ModelCache(u, root); break;
    default: break;
    }
    if (!s_depth && s_mode != 0) { int z = 0; SetShaderValue(s_shader, s_locMode, &z, SHADER_UNIFORM_INT); }
}

void DrawUnitGhost(int type, Vector3 pos, bool ok) {
    Unit u = {0};
    u.type = (uint8_t)type; u.alive = 1; u.complete = 1; u.anim = g_wallTime; u.hurtT = 9;
    s_ghostCol = ok ? (Color){90, 255, 160, 255} : (Color){255, 90, 80, 255};
    DrawUnitModel(&u, pos, 0.5f, 2);
}

/* ---------- enemies ---------- */

void DrawEnemyModel(const Enemy *e) {
    extern Material *RenderUnitMaterial(void);
    extern Shader RenderUnitShader(void);
    float y = G.hgt[Idx(e->x, e->y)] * HU;
    Matrix root = MatrixTranslate(e->x + 1.0f, y + 0.01f, e->y + 1.0f);
    float t = g_wallTime + e->x * 0.37f;
    Part(K.cube, TS(0, -0.33f, 0, 1.7f, 0.6f, 1.7f), root, C_VOID, 0);
    if (e->type == E_VENT) {
        Part(K.torus, TS(0, 0.06f, 0, 0.95f, 0.7f, 0.95f), root, C_VOID, 0);
        for (int i = 0; i < 7; i++) {
            float ang = i * 2 * PI / 7 + e->y;
            float h = 1.1f + 1.1f * Hash2(e->x + i, e->y, 3);
            Matrix m = MatrixMultiply(MatrixMultiply(MatrixMultiply(MatrixScale(0.26f, h, 0.26f), MatrixRotateZ(-0.28f)), MatrixRotateY(-ang)), MatrixTranslate(cosf(ang) * 0.95f, 0, sinf(ang) * 0.95f));
            Part(Taper(5, 1, 0.1f, false, true), m, root, C_VOID2, e->sealed ? 0.0f : 0.12f);
        }
        if (e->sealed) {
            Part(Taper(8, 0.8f, 0.7f, false, true), TS(0, 0, 0, 1, 0.22f, 1), root, C_HULL2, 0);
            Part(K.cube, TS(0, 0.23f, 0, 1.2f, 0.02f, 0.06f), root, C_DARK, 0);
        } else {
            float g = 0.7f + e->pulse * 1.6f + 0.25f * Pulse(t, 2.5f);
            Part(K.sph, TS(0, 0.12f, 0, 0.5f, 0.35f + e->pulse * 0.12f, 0.5f), root, C_MAG, g);
            for (int i = 0; i < 3; i++) {
                float ang = i * 2.1f + t * 0.3f;
                Part(K.sphLo, TS(cosf(ang) * 0.75f, 1.2f + 0.3f * sinf(t * 1.3f + i), sinf(ang) * 0.75f, 0.09f, 0.09f, 0.09f), root, C_MAG, 1.4f);
            }
        }
    } else if (e->type == E_SPIRE) {
        Part(Taper(7, 0.9f, 0.6f, false, true), TS(0, 0, 0, 1, 0.4f, 1), root, C_VOID, 0);
        Part(Taper(5, 0.56f, 0.38f, false, true), TRS(0, 0.4f, 0, 0, 0.3f, 0, 1, 1.0f, 1), root, C_VOID2, 0);
        Part(Taper(5, 0.38f, 0.24f, false, true), TRS(0, 1.4f, 0, 0, 0.9f, 0, 1, 1.0f, 1), root, C_VOID, 0);
        Part(Taper(5, 0.24f, 0.04f, false, true), TRS(0, 2.4f, 0, 0, 1.5f, 0, 1, 1.0f, 1), root, C_VOID2, 0);
        for (int i = 0; i < 6; i++) {
            float ang = i * 1.7f, h = 0.6f + i * 0.4f, r = 0.5f - i * 0.06f;
            Part(K.sphLo, TS(cosf(ang) * r, h, sinf(ang) * r, 0.08f, 0.08f, 0.08f), root, C_MAG, 0.6f + 0.8f * Pulse(t + i, 3));
        }
        Part(K.sph, TS(0, 3.4f, 0, 0.2f + e->pulse * 0.08f, 0.2f + e->pulse * 0.08f, 0.2f + e->pulse * 0.08f), root, C_MAG, 1.0f + e->pulse * 2);
    } else {
        Part(K.sph, TS(0, 0.2f, 0, 0.95f, 0.62f, 0.95f), root, C_VOID2, 0);
        for (int i = 0; i < 5; i++) {
            float ang = i * 2 * PI / 5;
            Part(K.sphLo, TS(cosf(ang) * 0.62f, 0.55f, sinf(ang) * 0.62f, 0.15f, 0.12f, 0.15f), root, C_MAG, 0.7f + e->pulse * 1.5f + 0.3f * Pulse(t + i, 2));
            Matrix m = MatrixMultiply(MatrixMultiply(MatrixMultiply(MatrixScale(0.12f, 0.5f, 0.12f), MatrixRotateZ(-0.6f)), MatrixRotateY(-ang - 0.6f)), MatrixTranslate(cosf(ang + 0.6f) * 0.8f, 0.3f, sinf(ang + 0.6f) * 0.8f));
            Part(Taper(5, 1, 0.05f, false, true), m, root, C_VOID, 0);
        }
    }
}

void DrawHawkModel(const Hawk *h) {
    float y = TerrainY(h->x, h->y) + h->alt;
    if (h->state == HK_DOCKED) y = G.units[h->aerie].lvl * HU + 0.32f;
    float bank = 0;
    Matrix root = MatrixMultiply(MatrixMultiply(MatrixRotateZ(bank), MatrixRotateY(h->yaw)), MatrixTranslate(h->x, y, h->y));
    Part(Taper(8, 0.15f, 0.1f, true, true), TRS(0, 0, -0.55f, PI / 2, 0, 0, 1, 1.0f, 1), root, C_HULL, 0);
    Part(Taper(8, 0.1f, 0.0f, true, false), TRS(0, 0, 0.45f, PI / 2, 0, 0, 1, 0.35f, 1), root, C_HULL2, 0);
    Part(K.cube, TRS(0.42f, 0, -0.25f, 0, 0.5f, 0, 0.75f, 0.04f, 0.42f), root, C_HULL2, 0);
    Part(K.cube, TRS(-0.42f, 0, -0.25f, 0, -0.5f, 0, 0.75f, 0.04f, 0.42f), root, C_HULL2, 0);
    Part(K.cube, TS(0, 0.16f, -0.5f, 0.03f, 0.28f, 0.22f), root, C_DARK2, 0);
    float eg = h->state == HK_DOCKED ? 0.3f : 1.6f;
    Part(K.sphLo, TS(0, 0, -0.6f, 0.09f, 0.09f, 0.09f), root, C_CYAN, eg);
}

void DrawSporeModel(const Spore *s) {
    Matrix root = MatrixMultiply(MatrixRotateXYZ((Vector3){g_wallTime * 2, g_wallTime * 3, 0}), MatrixTranslate(s->p.x, s->p.y, s->p.z));
    Part(K.sphLo, TS(0, 0, 0, 0.26f, 0.26f, 0.26f), root, C_VOID2, 0);
    Part(K.sphLo, TS(0, 0, 0, 0.17f, 0.17f, 0.17f), root, C_MAG, 1.4f);
    for (int i = 0; i < 6; i++) {
        Vector3 d = {(i == 0) - (i == 1), (i == 2) - (i == 3), (i == 4) - (i == 5)};
        Strut(Vector3Scale(d, 0.15f), Vector3Scale(d, 0.45f), 0.04f, root, C_VOID);
    }
}

void DrawCrawlerModel(const Crawler *c) {
    float y = TerrainY(c->x, c->y);
    int ix = (int)c->x, iy = (int)c->y;
    if (InMap(ix, iy) && G.fl[Idx(ix, iy)] > 0) y += fminf(G.fl[Idx(ix, iy)], 2.0f) * HU * 0.7f;
    Matrix root = MatrixMultiply(MatrixRotateY(c->yaw), MatrixTranslate(c->x, y + 0.12f, c->y));
    Part(K.sphLo, TS(0, 0.1f, 0, 0.22f, 0.13f, 0.3f), root, C_VOID2, 0);
    for (int i = 0; i < 6; i++) {
        float side = (i & 1) ? 1.0f : -1.0f;
        float z = -0.15f + (i / 2) * 0.15f;
        float ph = sinf(c->anim * 14 + i * 1.7f) * 0.06f;
        Strut((Vector3){side * 0.12f, 0.1f, z}, (Vector3){side * 0.32f, -0.08f, z + ph}, 0.025f, root, C_VOID);
    }
    Part(K.sphLo, TS(0.07f, 0.16f, 0.26f, 0.04f, 0.04f, 0.04f), root, C_MAG, 2.0f);
    Part(K.sphLo, TS(-0.07f, 0.16f, 0.26f, 0.04f, 0.04f, 0.04f), root, C_MAG, 2.0f);
}

/* ---------- world passes ---------- */

void DrawWorldUnits(Camera3D cam, bool depthOnly) {
    (void)cam;
    for (int i = 0; i < G.unitHi; i++) {
        Unit *u = &G.units[i];
        if (!u->alive) continue;
        if (!u->complete && u->type != U_BEACON) continue;
        if (u->type == U_CACHE && u->kind == 99) continue;
        DrawUnitModel(u, UnitWorld(u), 1, depthOnly ? 3 : 0);
    }
    s_depth = depthOnly;
    s_mode = 0;
    if (!depthOnly) { int z = 0; SetShaderValue(s_shader, s_locMode, &z, SHADER_UNIFORM_INT); float f = 0; SetShaderValue(s_shader, s_locFlash, &f, SHADER_UNIFORM_FLOAT); }
    for (int e = 0; e < G.enemyCount; e++) if (G.enemies[e].alive) DrawEnemyModel(&G.enemies[e]);
    for (int h = 0; h < MAX_HAWKS; h++) if (G.hawks[h].alive) DrawHawkModel(&G.hawks[h]);
    if (!depthOnly) {
        for (int k = 0; k < MAX_CRAWLERS; k++) if (G.crawlers[k].alive) DrawCrawlerModel(&G.crawlers[k]);
        for (int k = 0; k < MAX_SPORES; k++) if (G.spores[k].alive) DrawSporeModel(&G.spores[k]);
    }
    s_depth = false;
}

static float ModelHeight(int type) {
    switch (type) {
    case U_LINK: return 1.4f;
    case U_MAST: return 3.1f;
    case U_SKEET: return 1.6f;
    case U_SEVERER: return 1.7f;
    case U_UPLINK: return 2.3f;
    case U_COLOSSUS: return 1.6f;
    case U_FORGE: return 1.8f;
    case U_DRILL: return 1.8f;
    default: return 1.3f;
    }
}

void DrawWorldOverlays(Camera3D cam) {
    extern Shader RenderUnitShader(void);
    Shader sh = RenderUnitShader();
    int lb = GetShaderLocation(sh, "baseY"), lt = GetShaderLocation(sh, "topY"), lf = GetShaderLocation(sh, "frac");
    rlDisableDepthMask();
    BeginBlendMode(BLEND_ADDITIVE);
    for (int i = 0; i < G.unitHi; i++) {
        Unit *u = &G.units[i];
        if (!u->alive || u->complete || u->type == U_BEACON || u->type == U_CACHE) continue;
        Vector3 p = UnitWorld(u);
        float f = Clampf(u->built / fmaxf(1, UDEF[u->type].cost), 0, 1);
        float by = p.y, ty = p.y + ModelHeight(u->type);
        SetShaderValue(sh, lb, &by, SHADER_UNIFORM_FLOAT);
        SetShaderValue(sh, lt, &ty, SHADER_UNIFORM_FLOAT);
        SetShaderValue(sh, lf, &f, SHADER_UNIFORM_FLOAT);
        DrawUnitModel(u, p, 1, 1);
    }
    for (int i = 0; i < G.unitHi; i++) {
        Unit *u = &G.units[i];
        if (!u->alive || u->type != U_BULWARK || !u->complete || u->state != US_IDLE || u->charge < 0.02f) continue;
        Vector3 p = UnitWorld(u);
        s_ghostCol = (Color){(unsigned char)(40 * u->charge), (unsigned char)(120 * u->charge), (unsigned char)(160 * u->charge), 255};
        s_mode = 2;
        int m2 = 2; SetShaderValue(sh, GetShaderLocation(sh, "mode"), &m2, SHADER_UNIFORM_INT);
        Part(K.hemi, TS(0, 0, 0, 6.2f, 4.0f, 6.2f), MatrixTranslate(p.x, p.y, p.z), C_CYAN, 0);
        int m0 = 0; SetShaderValue(sh, GetShaderLocation(sh, "mode"), &m0, SHADER_UNIFORM_INT);
        s_mode = 0;
    }
    EndBlendMode();

    BeginBlendMode(BLEND_ADDITIVE);
    rlDisableBackfaceCulling();
    rlSetTexture(g_glowTex.id);
    rlBegin(RL_QUADS);
    for (int i = 0; i < G.unitHi; i++) {
        Unit *u = &G.units[i];
        if (!u->alive || u->type != U_BEACON || !u->complete) continue;
        Vector3 p = UnitWorld(u);
        float fl = 0.75f + 0.25f * sinf(g_wallTime * 2 + i);
        DrawBeam3D((Vector3){p.x, p.y + 2.9f, p.z}, (Vector3){p.x, p.y + 40, p.z}, 1.2f, (Color){(unsigned char)(120 * fl), (unsigned char)(95 * fl), (unsigned char)(50 * fl), 255});
        DrawBeam3D((Vector3){p.x, p.y + 2.9f, p.z}, (Vector3){p.x, p.y + 25, p.z}, 0.4f, (Color){(unsigned char)(200 * fl), (unsigned char)(170 * fl), (unsigned char)(110 * fl), 255});
    }
    for (int e = 0; e < G.enemyCount; e++) {
        Enemy *en = &G.enemies[e];
        if (!en->alive || en->sealed || en->type != E_VENT) continue;
        float y0 = G.hgt[Idx(en->x, en->y)] * HU;
        float fl = 0.5f + en->pulse * 0.9f + 0.15f * sinf(g_wallTime * 2.5f + e);
        DrawBeam3D((Vector3){en->x + 1.0f, y0, en->y + 1.0f}, (Vector3){en->x + 1.0f, y0 + 7.0f + en->pulse * 3, en->y + 1.0f}, 1.6f, (Color){(unsigned char)(90 * fl), (unsigned char)(30 * fl), (unsigned char)(140 * fl), 255});
    }
    for (int s = 0; s < MAX_SHELLS; s++) {
        Shell *sh2 = &G.shells[s];
        if (!sh2->alive || sh2->type == SH_ORBITAL) continue;
        float t = fminf(sh2->t, 1);
        float t0 = fmaxf(0, t - 0.08f);
        Vector3 back = Vector3Lerp(sh2->a, sh2->b, t0);
        back.y += sh2->arc * 4 * t0 * (1 - t0);
        Color c = sh2->type == SH_COLOSSUS ? (Color){255, 200, 120, 255} : (sh2->type == SH_BOMB ? (Color){255, 160, 90, 255} : (Color){255, 190, 110, 255});
        float w = sh2->type == SH_COLOSSUS ? 0.7f : 0.35f;
        DrawBeam3D(back, sh2->p, w, (Color){(unsigned char)(c.r / 3), (unsigned char)(c.g / 3), (unsigned char)(c.b / 3), 255});
        Vector3 fwd = Vector3Normalize(Vector3Subtract(cam.target, cam.position));
        Vector3 right = Vector3Normalize(Vector3CrossProduct(fwd, cam.up));
        Vector3 up = Vector3CrossProduct(right, fwd);
        float sz = sh2->type == SH_COLOSSUS ? 1.1f : 0.6f;
        Vector3 r = Vector3Scale(right, sz * 0.5f), uu = Vector3Scale(up, sz * 0.5f), p = sh2->p;
        rlColor4ub(c.r, c.g, c.b, 255);
        rlTexCoord2f(0, 0); rlVertex3f(p.x - r.x - uu.x, p.y - r.y - uu.y, p.z - r.z - uu.z);
        rlTexCoord2f(0, 1); rlVertex3f(p.x - r.x + uu.x, p.y - r.y + uu.y, p.z - r.z + uu.z);
        rlTexCoord2f(1, 1); rlVertex3f(p.x + r.x + uu.x, p.y + r.y + uu.y, p.z + r.z + uu.z);
        rlTexCoord2f(1, 0); rlVertex3f(p.x + r.x - uu.x, p.y + r.y - uu.y, p.z + r.z - uu.z);
    }
    for (int k = 0; k < MAX_SPORES; k++) {
        Spore *s = &G.spores[k];
        if (!s->alive) continue;
        float t0 = fmaxf(0, s->t - 0.05f);
        Vector3 back = Vector3Lerp(s->a, s->b, t0);
        back.y += s->arc * 4 * t0 * (1 - t0);
        DrawBeam3D(back, s->p, 0.5f, (Color){90, 30, 120, 255});
    }
    rlEnd();
    rlDrawRenderBatchActive();
    rlSetTexture(0);
    rlEnableBackfaceCulling();
    EndBlendMode();

    if (g_screen == SCR_GAME) {
        BeginBlendMode(BLEND_ADDITIVE);
        if (g_tool == TOOL_PLACE && g_placeType > 0 && g_hoverValid) {
            float s = UDEF[g_placeType].size * 0.5f;
            int lvl = G.hgt[Idx(g_placeX, g_placeY)];
            DrawUnitGhost(g_placeType, (Vector3){g_placeX + s, lvl * HU, g_placeY + s}, g_placeOk);
        }
        if (g_tool == TOOL_MOVE && g_hoverValid && g_selected >= 0 && G.units[g_selected].alive) {
            int t = G.units[g_selected].type;
            float s = UDEF[t].size * 0.5f;
            int lvl = G.hgt[Idx(g_placeX, g_placeY)];
            DrawUnitGhost(t, (Vector3){g_placeX + s, lvl * HU, g_placeY + s}, g_placeOk);
        }
        if (g_tool == TOOL_LANTERN && g_hoverValid) {
            int lvl = G.hgt[Idx(g_placeX, g_placeY)];
            DrawUnitGhost(U_LANTERN, (Vector3){g_placeX + 2.5f, lvl * HU, g_placeY + 2.5f}, g_placeOk);
        }
        for (int i = 0; i < G.unitHi; i++) {
            Unit *u = &G.units[i];
            if (!u->alive || u->state == US_IDLE) continue;
            int sz = UDEF[u->type].size;
            int lvl = G.hgt[Idx(u->dx, u->dy)];
            DrawUnitGhost(u->type, (Vector3){u->dx + sz * 0.5f, lvl * HU, u->dy + sz * 0.5f}, true);
        }
        EndBlendMode();
    }
    rlEnableDepthMask();
}
