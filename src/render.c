#include "gloam.h"
#include "shaders.h"

typedef struct {
    int sunDir, sunCol, skyCol, gndCol, fogCol, camPos, fogDen, time, shadowOn, rings, ringCol, ringExt, ringN, lightVP;
} LitLocs;

typedef struct { Vector3 sun, sky, gnd, fog, tint, planet, planetDir; float fogDen; } Look;

typedef struct {
    Shader terrain, fluid, unit, depth, sky, blur, comp;
    LitLocs lt, lf, lu;
    int tGrid, tMap, tFp, tFpCol, tHU;
    int fChunk, fMapN, fSgn, fHU;
    int uEmis, uMode, uFlash, uBaseY, uTopY, uFrac;
    int dMvp;
    int skySun, skySunCol, skyTime, skyTint, skyPlanet, skyPlanetCol;
    int brThr, blDir, cRcp, cBloom, cFxaa, cTex1;
    Material terrainMat, fluidMat, unitMat, depthMat, skyMat;
    Mesh chunks[MAXCH][MAXCH];
    bool chunkOk[MAXCH][MAXCH], chunkDirty[MAXCH][MAXCH];
    Mesh fluidMesh, skyMesh;
    Texture2D hTex, fTex, markTex, whiteTex;
    float hBuf[MAXCELLS];
    uint8_t markBuf[MAXCELLS];
    bool hDirty, texOk;
    int texW, texH;
    RenderTexture2D scene, bright, blurA, blurB;
    RenderTexture2D shadow;
    bool shadowOk;
    int sw, sh;
    Matrix lightVP;
    Vector3 sunDir;
    Look look;
    float ringData[12 * 4], ringColData[12 * 4], ringExtData[12 * 4];
    int ringN;
    float fpRect[4], fpCol[4];
} RenderState;

RenderState R;
bool g_headless;
Shader g_brightShader;
Texture2D g_glowTex;
Texture2D g_minimap;
static Color s_miniPix[MAXCELLS];
static bool s_miniOk;

static const Look LOOKS[TH_COUNT] = {
    [TH_VERDANT] = {{1.10f, 1.00f, 0.86f}, {0.30f, 0.38f, 0.52f}, {0.15f, 0.14f, 0.12f}, {0.05f, 0.07f, 0.12f}, {0.8f, 1.0f, 1.1f}, {0.55f, 0.75f, 0.95f}, {-0.55f, 0.32f, -0.75f}, 0.0028f},
    [TH_DUST]    = {{1.20f, 1.00f, 0.80f}, {0.36f, 0.34f, 0.40f}, {0.18f, 0.13f, 0.10f}, {0.10f, 0.07f, 0.07f}, {1.2f, 0.8f, 0.7f}, {0.95f, 0.65f, 0.45f}, {0.60f, 0.30f, -0.70f}, 0.0030f},
    [TH_FROST]   = {{1.00f, 1.02f, 1.08f}, {0.34f, 0.42f, 0.58f}, {0.16f, 0.18f, 0.22f}, {0.06f, 0.09f, 0.15f}, {0.7f, 1.0f, 1.3f}, {0.70f, 0.85f, 1.00f}, {-0.70f, 0.28f, 0.60f}, 0.0030f},
    [TH_EMBER]   = {{1.15f, 0.85f, 0.65f}, {0.28f, 0.24f, 0.30f}, {0.20f, 0.10f, 0.06f}, {0.09f, 0.04f, 0.04f}, {1.4f, 0.6f, 0.5f}, {1.00f, 0.45f, 0.30f}, {0.40f, 0.36f, 0.80f}, 0.0032f},
    [TH_ABYSS]   = {{0.95f, 0.98f, 1.10f}, {0.26f, 0.34f, 0.48f}, {0.10f, 0.12f, 0.16f}, {0.03f, 0.05f, 0.10f}, {0.9f, 0.8f, 1.4f}, {0.50f, 0.95f, 0.85f}, {-0.35f, 0.40f, -0.85f}, 0.0026f},
};

static const float PAL[TH_COUNT][5][3] = {
    [TH_VERDANT] = {{0.15f, 0.21f, 0.23f}, {0.22f, 0.33f, 0.26f}, {0.42f, 0.46f, 0.29f}, {0.60f, 0.56f, 0.42f}, {0.80f, 0.78f, 0.70f}},
    [TH_DUST]    = {{0.28f, 0.19f, 0.15f}, {0.46f, 0.30f, 0.20f}, {0.64f, 0.45f, 0.28f}, {0.76f, 0.60f, 0.40f}, {0.90f, 0.80f, 0.62f}},
    [TH_FROST]   = {{0.15f, 0.21f, 0.31f}, {0.27f, 0.36f, 0.48f}, {0.45f, 0.55f, 0.66f}, {0.66f, 0.74f, 0.83f}, {0.90f, 0.93f, 0.97f}},
    [TH_EMBER]   = {{0.11f, 0.09f, 0.09f}, {0.20f, 0.15f, 0.14f}, {0.32f, 0.23f, 0.19f}, {0.46f, 0.34f, 0.27f}, {0.64f, 0.50f, 0.40f}},
    [TH_ABYSS]   = {{0.09f, 0.11f, 0.17f}, {0.16f, 0.22f, 0.30f}, {0.25f, 0.34f, 0.40f}, {0.38f, 0.48f, 0.50f}, {0.56f, 0.64f, 0.62f}},
};

static int CurTheme(void) { int t = G.md.theme; return (t < 0 || t >= TH_COUNT) ? 0 : t; }

Color ThemeColor(int lvl) {
    int th = CurTheme();
    int maxL = G.md.maxLevel > 0 ? G.md.maxLevel : 10;
    float t = Clampf((float)lvl / maxL, 0, 1) * 4.0f;
    int k = (int)t; if (k > 3) k = 3;
    float f = t - k;
    float r = PAL[th][k][0] + (PAL[th][k + 1][0] - PAL[th][k][0]) * f;
    float g = PAL[th][k][1] + (PAL[th][k + 1][1] - PAL[th][k][1]) * f;
    float b = PAL[th][k][2] + (PAL[th][k + 1][2] - PAL[th][k][2]) * f;
    float alt = (lvl & 1) ? 0.92f : 1.0f;
    return (Color){(unsigned char)Clampf(r * alt * 255, 0, 255), (unsigned char)Clampf(g * alt * 255, 0, 255), (unsigned char)Clampf(b * alt * 255, 0, 255), 255};
}

static void InitLit(Shader s, LitLocs *l) {
    l->sunDir = GetShaderLocation(s, "sunDir");
    l->sunCol = GetShaderLocation(s, "sunCol");
    l->skyCol = GetShaderLocation(s, "skyCol");
    l->gndCol = GetShaderLocation(s, "gndCol");
    l->fogCol = GetShaderLocation(s, "fogCol");
    l->camPos = GetShaderLocation(s, "camPos");
    l->fogDen = GetShaderLocation(s, "fogDen");
    l->time = GetShaderLocation(s, "time");
    l->shadowOn = GetShaderLocation(s, "shadowOn");
    l->rings = GetShaderLocation(s, "rings");
    l->ringCol = GetShaderLocation(s, "ringCol");
    l->ringExt = GetShaderLocation(s, "ringExt");
    l->ringN = GetShaderLocation(s, "ringN");
    l->lightVP = GetShaderLocation(s, "lightVP");
}

static void ApplyLit(Shader s, const LitLocs *l, Camera3D cam, bool rings) {
    Look *k = &R.look;
    SetShaderValue(s, l->sunDir, &R.sunDir, SHADER_UNIFORM_VEC3);
    SetShaderValue(s, l->sunCol, &k->sun, SHADER_UNIFORM_VEC3);
    SetShaderValue(s, l->skyCol, &k->sky, SHADER_UNIFORM_VEC3);
    SetShaderValue(s, l->gndCol, &k->gnd, SHADER_UNIFORM_VEC3);
    SetShaderValue(s, l->fogCol, &k->fog, SHADER_UNIFORM_VEC3);
    SetShaderValue(s, l->camPos, &cam.position, SHADER_UNIFORM_VEC3);
    SetShaderValue(s, l->fogDen, &k->fogDen, SHADER_UNIFORM_FLOAT);
    SetShaderValue(s, l->time, &g_wallTime, SHADER_UNIFORM_FLOAT);
    int so = (S.shadows && R.shadowOk) ? 1 : 0;
    SetShaderValue(s, l->shadowOn, &so, SHADER_UNIFORM_INT);
    SetShaderValueMatrix(s, l->lightVP, R.lightVP);
    int n = rings ? R.ringN : 0;
    SetShaderValue(s, l->ringN, &n, SHADER_UNIFORM_INT);
    if (n > 0) {
        SetShaderValueV(s, l->rings, R.ringData, SHADER_UNIFORM_VEC4, n);
        SetShaderValueV(s, l->ringCol, R.ringColData, SHADER_UNIFORM_VEC4, n);
        SetShaderValueV(s, l->ringExt, R.ringExtData, SHADER_UNIFORM_VEC4, n);
    }
}

static Texture2D MakeGlowTex(void) {
    int n = 64;
    Image img = GenImageColor(n, n, BLANK);
    Color *px = (Color *)img.data;
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            float dx = (x + 0.5f) / n * 2 - 1, dy = (y + 0.5f) / n * 2 - 1;
            float d = sqrtf(dx * dx + dy * dy);
            float a = Clampf(1 - d, 0, 1);
            a = a * a * (0.6f + 0.4f * a);
            unsigned char v = (unsigned char)(a * 255);
            px[y * n + x] = (Color){255, 255, 255, v};
        }
    Texture2D t = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(t, TEXTURE_FILTER_BILINEAR);
    return t;
}

static RenderTexture2D LoadShadowRT(int size) {
    RenderTexture2D t = {0};
    t.id = rlLoadFramebuffer();
    if (!t.id) return t;
    rlEnableFramebuffer(t.id);
    t.texture.id = rlLoadTexture(NULL, size, size, PIXELFORMAT_UNCOMPRESSED_GRAYSCALE, 1);
    t.texture.width = size; t.texture.height = size; t.texture.mipmaps = 1; t.texture.format = PIXELFORMAT_UNCOMPRESSED_GRAYSCALE;
    t.depth.id = rlLoadTextureDepth(size, size, false);
    t.depth.width = size; t.depth.height = size; t.depth.mipmaps = 1; t.depth.format = 19;
    rlFramebufferAttach(t.id, t.texture.id, RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_TEXTURE2D, 0);
    rlFramebufferAttach(t.id, t.depth.id, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_TEXTURE2D, 0);
    if (!rlFramebufferComplete(t.id)) { TraceLog(LOG_WARNING, "shadow fbo incomplete"); }
    rlDisableFramebuffer();
    return t;
}

static int s_res = 4;
static int s_fluidRes = 0;

static void BuildFluidMesh(void) {
    if (s_fluidRes == s_res) return;
    if (s_fluidRes) UnloadMesh(R.fluidMesh);
    int n = CHUNK * s_res + 1;
    int stripV = 4 * n * 2;
    int vc = n * n + stripV;
    int ic = (n - 1) * (n - 1) * 6 + 4 * (n - 1) * 6;
    Mesh m = {0};
    m.vertexCount = vc;
    m.triangleCount = ic / 3;
    m.vertices = (float *)MemAlloc(sizeof(float) * 3 * vc);
    m.indices = (unsigned short *)MemAlloc(sizeof(unsigned short) * ic);
    int k = 0;
    for (int j = 0; j < n; j++)
        for (int i = 0; i < n; i++) { m.vertices[k++] = (float)i; m.vertices[k++] = 0; m.vertices[k++] = (float)j; }
    int q = 0;
    for (int j = 0; j < n - 1; j++)
        for (int i = 0; i < n - 1; i++) {
            unsigned short v00 = (unsigned short)(j * n + i), v10 = (unsigned short)(j * n + i + 1), v01 = (unsigned short)((j + 1) * n + i), v11 = (unsigned short)((j + 1) * n + i + 1);
            m.indices[q++] = v00; m.indices[q++] = v01; m.indices[q++] = v11;
            m.indices[q++] = v00; m.indices[q++] = v11; m.indices[q++] = v10;
        }
    int base = n * n;
    for (int side = 0; side < 4; side++) {
        int sb = base + side * n * 2;
        for (int t = 0; t < n; t++) {
            int li = 0, lj = 0;
            if (side == 0) { li = t; lj = 0; }
            else if (side == 1) { li = n - 1; lj = t; }
            else if (side == 2) { li = t; lj = n - 1; }
            else { li = 0; lj = t; }
            int vt = (sb + t * 2) * 3, vb = (sb + t * 2 + 1) * 3;
            m.vertices[vt] = (float)li; m.vertices[vt + 1] = (float)(1 + side); m.vertices[vt + 2] = (float)lj;
            m.vertices[vb] = (float)li; m.vertices[vb + 1] = (float)(5 + side); m.vertices[vb + 2] = (float)lj;
        }
        for (int t = 0; t < n - 1; t++) {
            unsigned short a0 = (unsigned short)(sb + t * 2), a1 = (unsigned short)(sb + t * 2 + 1), b0 = (unsigned short)(sb + t * 2 + 2), b1 = (unsigned short)(sb + t * 2 + 3);
            m.indices[q++] = a0; m.indices[q++] = a1; m.indices[q++] = b1;
            m.indices[q++] = a0; m.indices[q++] = b1; m.indices[q++] = b0;
        }
    }
    UploadMesh(&m, false);
    R.fluidMesh = m;
    s_fluidRes = s_res;
}

void RenderResize(void) {
    int w = GetRenderWidth(), h = GetRenderHeight();
    if (w < 64) w = 64;
    if (h < 64) h = 64;
    if (w == R.sw && h == R.sh && R.scene.id) return;
    if (R.scene.id) { UnloadRenderTexture(R.scene); UnloadRenderTexture(R.bright); UnloadRenderTexture(R.blurA); UnloadRenderTexture(R.blurB); }
    R.sw = w; R.sh = h;
    R.scene = LoadRenderTexture(w, h);
    R.bright = LoadRenderTexture(w / 2, h / 2);
    R.blurA = LoadRenderTexture(w / 4, h / 4);
    R.blurB = LoadRenderTexture(w / 4, h / 4);
    SetTextureFilter(R.scene.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureFilter(R.bright.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureFilter(R.blurA.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureFilter(R.blurB.texture, TEXTURE_FILTER_BILINEAR);
}

void RenderInit(void) {
    memset(&R, 0, sizeof(R));
    R.terrain = LoadShaderFromMemory(VS_TERRAIN, FS_TERRAIN);
    R.fluid = LoadShaderFromMemory(VS_FLUID, FS_FLUID);
    R.unit = LoadShaderFromMemory(VS_UNIT, FS_UNIT);
    R.depth = LoadShaderFromMemory(VS_DEPTH, FS_DEPTH);
    R.sky = LoadShaderFromMemory(VS_SKY, FS_SKY);
    Shader br = LoadShaderFromMemory(NULL, FS_BRIGHT);
    Shader bl = LoadShaderFromMemory(NULL, FS_BLUR);
    Shader cp = LoadShaderFromMemory(NULL, FS_COMPOSITE);
    R.blur = bl; R.comp = cp;
    R.brThr = GetShaderLocation(br, "threshold");
    R.blDir = GetShaderLocation(bl, "dir");
    R.cRcp = GetShaderLocation(cp, "rcp");
    R.cBloom = GetShaderLocation(cp, "bloomK");
    R.cFxaa = GetShaderLocation(cp, "useFxaa");
    R.cTex1 = GetShaderLocation(cp, "texture1");
    R.depth.locs[SHADER_LOC_MATRIX_MVP] = GetShaderLocation(R.depth, "mvp");
    g_brightShader = br;
    R.terrainMat = LoadMaterialDefault();
    R.fluidMat = LoadMaterialDefault();
    R.unitMat = LoadMaterialDefault();
    R.depthMat = LoadMaterialDefault();
    R.skyMat = LoadMaterialDefault();
    R.terrainMat.shader = R.terrain;
    R.fluidMat.shader = R.fluid;
    R.unitMat.shader = R.unit;
    R.depthMat.shader = R.depth;
    R.skyMat.shader = R.sky;
    InitLit(R.terrain, &R.lt);
    InitLit(R.fluid, &R.lf);
    InitLit(R.unit, &R.lu);
    R.tGrid = GetShaderLocation(R.terrain, "gridA");
    R.tMap = GetShaderLocation(R.terrain, "mapSize");
    R.tFp = GetShaderLocation(R.terrain, "fpRect");
    R.tFpCol = GetShaderLocation(R.terrain, "fpCol");
    R.tHU = GetShaderLocation(R.terrain, "HUv");
    R.fChunk = GetShaderLocation(R.fluid, "chunkOff");
    R.fMapN = GetShaderLocation(R.fluid, "mapN");
    R.fSgn = GetShaderLocation(R.fluid, "sgn");
    R.fHU = GetShaderLocation(R.fluid, "HUv");
    R.uEmis = GetShaderLocation(R.unit, "emis");
    R.uMode = GetShaderLocation(R.unit, "mode");
    R.uFlash = GetShaderLocation(R.unit, "flash");
    R.uBaseY = GetShaderLocation(R.unit, "baseY");
    R.uTopY = GetShaderLocation(R.unit, "topY");
    R.uFrac = GetShaderLocation(R.unit, "frac");
    R.skySun = GetShaderLocation(R.sky, "sunDir");
    R.skySunCol = GetShaderLocation(R.sky, "sunCol");
    R.skyTime = GetShaderLocation(R.sky, "time");
    R.skyTint = GetShaderLocation(R.sky, "tint");
    R.skyPlanet = GetShaderLocation(R.sky, "planetDir");
    R.skyPlanetCol = GetShaderLocation(R.sky, "planetCol");
    R.terrain.locs[SHADER_LOC_MAP_SPECULAR] = GetShaderLocation(R.terrain, "texture1");
    R.terrain.locs[SHADER_LOC_MAP_NORMAL] = GetShaderLocation(R.terrain, "texture2");
    R.fluid.locs[SHADER_LOC_MAP_DIFFUSE] = GetShaderLocation(R.fluid, "texture0");
    R.fluid.locs[SHADER_LOC_MAP_SPECULAR] = GetShaderLocation(R.fluid, "texture1");
    R.fluid.locs[SHADER_LOC_MAP_NORMAL] = GetShaderLocation(R.fluid, "texture2");
    R.fluid.locs[SHADER_LOC_MAP_ROUGHNESS] = GetShaderLocation(R.fluid, "texture3");
    R.unit.locs[SHADER_LOC_MAP_NORMAL] = GetShaderLocation(R.unit, "texture2");
    R.terrainMat.shader = R.terrain;
    R.fluidMat.shader = R.fluid;
    R.unitMat.shader = R.unit;

    Image wi = GenImageColor(4, 4, WHITE);
    R.whiteTex = LoadTextureFromImage(wi);
    UnloadImage(wi);
    g_glowTex = MakeGlowTex();
    R.sunDir = Vector3Normalize((Vector3){-0.62f, 0.56f, -0.40f});
    R.look = LOOKS[0];
    R.lightVP = MatrixIdentity();

    R.skyMesh = GenMeshSphere(1.0f, 24, 32);
    R.shadow = LoadShadowRT(2048);
    R.shadowOk = R.shadow.id != 0 && R.shadow.depth.id != 0;
    RenderResize();
}

/* ---------------- terrain meshes (smooth terraces) ---------------- */

#define TMAX (MAXW * 5 + 1)
static float s_T[TMAX * TMAX];
static int s_TW, s_TH;

typedef struct {
    float *v, *n, *t, *t2; unsigned char *c; unsigned short *idx;
    int vc, ic, vmax, imax;
} MB;

static void MBVert(MB *b, float x, float y, float z, float nx, float ny, float nz, float u, float v, float u2, Color c) {
    int i = b->vc++;
    b->v[i * 3] = x; b->v[i * 3 + 1] = y; b->v[i * 3 + 2] = z;
    b->n[i * 3] = nx; b->n[i * 3 + 1] = ny; b->n[i * 3 + 2] = nz;
    b->t[i * 2] = u; b->t[i * 2 + 1] = v;
    b->t2[i * 2] = u2; b->t2[i * 2 + 1] = 0;
    b->c[i * 4] = c.r; b->c[i * 4 + 1] = c.g; b->c[i * 4 + 2] = c.b; b->c[i * 4 + 3] = c.a;
}

static Color Shade(Color c, float f) {
    return (Color){(unsigned char)Clampf(c.r * f, 0, 255), (unsigned char)Clampf(c.g * f, 0, 255), (unsigned char)Clampf(c.b * f, 0, 255), c.a};
}

static Color MixC(Color a, Color b, float t) {
    return (Color){(unsigned char)(a.r + (b.r - a.r) * t), (unsigned char)(a.g + (b.g - a.g) * t), (unsigned char)(a.b + (b.b - a.b) * t), 255};
}

static float CellLv(int x, int y) {
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= G.w) x = G.w - 1;
    if (y >= G.h) y = G.h - 1;
    return (float)G.hgt[y * G.w + x];
}

static void BWeights(float f, float w[4]) {
    float f2 = f * f, f3 = f2 * f;
    w[0] = (1 - f) * (1 - f) * (1 - f) / 6.0f;
    w[1] = (3 * f3 - 6 * f2 + 4) / 6.0f;
    w[2] = (-3 * f3 + 3 * f2 + 3 * f + 1) / 6.0f;
    w[3] = f3 / 6.0f;
}

static float CalcT(int li, int lj) {
    float px = (float)li / s_res - 0.5f, pz = (float)lj / s_res - 0.5f;
    int x0 = (int)floorf(px), z0 = (int)floorf(pz);
    float wx[4], wz[4];
    BWeights(px - x0, wx);
    BWeights(pz - z0, wz);
    float w[16]; int h[16];
    int mn = 99, mx = -1;
    for (int j = 0; j < 4; j++)
        for (int i = 0; i < 4; i++) {
            int k = j * 4 + i;
            w[k] = wx[i] * wz[j];
            h[k] = (int)CellLv(x0 - 1 + i, z0 - 1 + j);
            if (w[k] > 1e-6f) { if (h[k] < mn) mn = h[k]; if (h[k] > mx) mx = h[k]; }
        }
    float t = (float)mn;
    const float k = 0.25f;
    for (int L = mn + 1; L <= mx; L++) {
        float m = 0;
        for (int q = 0; q < 16; q++) if (h[q] >= L) m += w[q];
        t += Smooth01(0.5f - k, 0.5f + k, m);
    }
    return t;
}

static inline float TAt(int li, int lj) {
    if (li < 0) li = 0;
    if (lj < 0) lj = 0;
    if (li >= s_TW) li = s_TW - 1;
    if (lj >= s_TH) lj = s_TH - 1;
    return s_T[lj * s_TW + li];
}

static void ComputeTRegion(int x0, int y0, int x1, int y1) {
    int li0 = x0 * s_res, lj0 = y0 * s_res, li1 = x1 * s_res, lj1 = y1 * s_res;
    if (li0 < 0) li0 = 0;
    if (lj0 < 0) lj0 = 0;
    if (li1 > s_TW - 1) li1 = s_TW - 1;
    if (lj1 > s_TH - 1) lj1 = s_TH - 1;
    for (int lj = lj0; lj <= lj1; lj++)
        for (int li = li0; li <= li1; li++) s_T[lj * s_TW + li] = CalcT(li, lj);
}

float RenderGroundY(float x, float z) {
    if (!s_TW) return TerrainY(x, z);
    float li = x * s_res, lj = z * s_res;
    int i0 = (int)floorf(li), j0 = (int)floorf(lj);
    float fx = li - i0, fz = lj - j0;
    float a = TAt(i0, j0), b = TAt(i0 + 1, j0), c = TAt(i0, j0 + 1), d = TAt(i0 + 1, j0 + 1);
    return ((a + (b - a) * fx) * (1 - fz) + (c + (d - c) * fx) * fz) * HU;
}

static void AddCrystal(MB *b, float cx, float cy, float cz, float r, float h, float tilt, float rot, Color col) {
    Vector3 up = {sinf(rot) * tilt, 1, cosf(rot) * tilt};
    up = Vector3Normalize(up);
    Vector3 side = Vector3Normalize(Vector3CrossProduct(up, (Vector3){0.3f, 0, 1}));
    Vector3 side2 = Vector3CrossProduct(up, side);
    Vector3 base = {cx, cy, cz};
    Vector3 top = Vector3Add(base, Vector3Scale(up, h));
    Vector3 bot = Vector3Add(base, Vector3Scale(up, -h * 0.15f));
    Vector3 mid = Vector3Add(base, Vector3Scale(up, h * 0.25f));
    Vector3 ring[4];
    for (int i = 0; i < 4; i++) {
        float a = i * PI * 0.5f + rot;
        ring[i] = Vector3Add(mid, Vector3Add(Vector3Scale(side, cosf(a) * r), Vector3Scale(side2, sinf(a) * r)));
    }
    for (int i = 0; i < 4; i++) {
        Vector3 a = ring[i], c2 = ring[(i + 1) % 4];
        Vector3 tri[2][3] = {{top, c2, a}, {bot, a, c2}};
        for (int t = 0; t < 2; t++) {
            Vector3 nrm = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(tri[t][1], tri[t][0]), Vector3Subtract(tri[t][2], tri[t][0])));
            int s = b->vc;
            Color cc = Shade(col, t == 0 ? 1.0f : 0.7f);
            for (int q = 0; q < 3; q++) MBVert(b, tri[t][q].x, tri[t][q].y, tri[t][q].z, nrm.x, nrm.y, nrm.z, 0, 0, 0, cc);
            b->idx[b->ic++] = (unsigned short)s;
            b->idx[b->ic++] = (unsigned short)(s + 1);
            b->idx[b->ic++] = (unsigned short)(s + 2);
        }
    }
}

static Color GroundColor(float t, float ny, float wx, float wz, float occl) {
    int lvl = (int)floorf(t + 0.001f);
    float f = t - lvl;
    Color c0 = ThemeColor(lvl), c1 = ThemeColor(lvl + 1);
    Color base = MixC(c0, c1, Smooth01(0.15f, 0.85f, f));
    uint32_t seed = (uint32_t)G.md.seed;
    float var = 0.93f + 0.10f * Fbm(wx * 0.11f, wz * 0.11f, 3, seed + 9) + 0.05f * Hash2((int)(wx * 2), (int)(wz * 2), seed + 5);
    base = Shade(base, var);
    float rock = Smooth01(0.96f, 0.55f, ny);
    Color rc = {(unsigned char)(base.r * 0.60f + 14), (unsigned char)(base.g * 0.60f + 14), (unsigned char)(base.b * 0.62f + 18), 255};
    base = MixC(base, rc, rock * 0.85f);
    return Shade(base, 1.0f - occl);
}

static void BuildChunk(int cx, int cy) {
    if (R.chunkOk[cy][cx]) { UnloadMesh(R.chunks[cy][cx]); R.chunkOk[cy][cx] = false; }
    int x0 = cx * CHUNK, y0 = cy * CHUNK;
    int x1 = x0 + CHUNK, y1 = y0 + CHUNK;
    if (x1 > G.w) x1 = G.w;
    if (y1 > G.h) y1 = G.h;
    if (x0 >= x1 || y0 >= y1) return;
    int li0 = x0 * s_res, lj0 = y0 * s_res, li1 = x1 * s_res, lj1 = y1 * s_res;
    int nx = li1 - li0 + 1, nz = lj1 - lj0 + 1;
    MB b = {0};
    b.vmax = nx * nz + 4 * (nx > nz ? nx : nz) * 2 + 24000;
    if (b.vmax > 65000) b.vmax = 65000;
    b.imax = (nx - 1) * (nz - 1) * 6 + 8 * (nx > nz ? nx : nz) * 6 + 40000;
    b.v = MemAlloc(sizeof(float) * 3 * b.vmax);
    b.n = MemAlloc(sizeof(float) * 3 * b.vmax);
    b.t = MemAlloc(sizeof(float) * 2 * b.vmax);
    b.t2 = MemAlloc(sizeof(float) * 2 * b.vmax);
    b.c = MemAlloc(4 * b.vmax);
    b.idx = MemAlloc(sizeof(unsigned short) * b.imax);
    float step = 1.0f / s_res;
    int ao = s_res >= 4 ? 3 : 2;
    for (int lj = lj0; lj <= lj1; lj++)
        for (int li = li0; li <= li1; li++) {
            float t = TAt(li, lj);
            float dx = ((TAt(li + 1, lj) - TAt(li - 1, lj)) * 0.6f + (TAt(li + 2, lj) - TAt(li - 2, lj)) * 0.2f) * HU / (2 * step);
            float dz = ((TAt(li, lj + 1) - TAt(li, lj - 1)) * 0.6f + (TAt(li, lj + 2) - TAt(li, lj - 2)) * 0.2f) * HU / (2 * step);
            Vector3 n = Vector3Normalize((Vector3){-dx, 1, -dz});
            float mx = t;
            for (int q = -ao; q <= ao; q += ao) for (int r = -ao; r <= ao; r += ao) { float v = TAt(li + q, lj + r); if (v > mx) mx = v; }
            float occl = Clampf((mx - t) * 0.22f, 0, 0.32f);
            float wx = li * step, wz = lj * step;
            MBVert(&b, wx, t * HU, wz, n.x, n.y, n.z, wx, wz, 0, GroundColor(t, n.y, wx, wz, occl));
        }
    for (int j = 0; j < nz - 1; j++)
        for (int i = 0; i < nx - 1; i++) {
            unsigned short v00 = (unsigned short)(j * nx + i), v10 = (unsigned short)(j * nx + i + 1), v01 = (unsigned short)((j + 1) * nx + i), v11 = (unsigned short)((j + 1) * nx + i + 1);
            b.idx[b.ic++] = v00; b.idx[b.ic++] = v01; b.idx[b.ic++] = v11;
            b.idx[b.ic++] = v00; b.idx[b.ic++] = v11; b.idx[b.ic++] = v10;
        }
    /* skirts along the outer map border */
    for (int side = 0; side < 4; side++) {
        bool edge = (side == 0 && y0 == 0) || (side == 1 && x1 == G.w) || (side == 2 && y1 == G.h) || (side == 3 && x0 == 0);
        if (!edge) continue;
        int cnt = (side == 0 || side == 2) ? nx : nz;
        float nrx = side == 1 ? 1.0f : (side == 3 ? -1.0f : 0.0f), nrz = side == 2 ? 1.0f : (side == 0 ? -1.0f : 0.0f);
        int sb = b.vc;
        for (int k = 0; k < cnt; k++) {
            int li = (side == 0 || side == 2) ? li0 + k : (side == 1 ? li1 : li0);
            int lj = (side == 1 || side == 3) ? lj0 + k : (side == 2 ? lj1 : lj0);
            float t = TAt(li, lj);
            Color wc = Shade(ThemeColor((int)t), 0.55f);
            MBVert(&b, li * step, t * HU, lj * step, nrx, 0, nrz, 0, 1, 0, wc);
            MBVert(&b, li * step, -3.0f, lj * step, nrx, 0, nrz, 0, 0, 0, Shade(wc, 0.4f));
        }
        for (int k = 0; k < cnt - 1; k++) {
            unsigned short a0 = (unsigned short)(sb + k * 2), a1 = (unsigned short)(sb + k * 2 + 1), b0 = (unsigned short)(sb + k * 2 + 2), b1 = (unsigned short)(sb + k * 2 + 3);
            bool flip = side == 0 || side == 3;
            if (flip) { b.idx[b.ic++] = a0; b.idx[b.ic++] = b0; b.idx[b.ic++] = b1; b.idx[b.ic++] = a0; b.idx[b.ic++] = b1; b.idx[b.ic++] = a1; }
            else { b.idx[b.ic++] = a0; b.idx[b.ic++] = b1; b.idx[b.ic++] = b0; b.idx[b.ic++] = a0; b.idx[b.ic++] = a1; b.idx[b.ic++] = b1; }
        }
    }
    uint32_t seed = (uint32_t)G.md.seed;
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++) {
            if (!G.ore[Idx(x, y)] || b.vc > b.vmax - 120 || b.ic > b.imax - 120) continue;
            float Y = G.hgt[Idx(x, y)] * HU;
            uint32_t r = (uint32_t)(x * 7919 + y * 104729) ^ seed;
            int n = 2 + RngI(&r, 2);
            for (int k = 0; k < n; k++) {
                float px = x + 0.25f + RngF(&r) * 0.5f, pz = y + 0.25f + RngF(&r) * 0.5f;
                float sz = 0.08f + RngF(&r) * 0.07f, hh = 0.28f + RngF(&r) * 0.38f;
                Color oc = {(unsigned char)(230 + RngI(&r, 25)), (unsigned char)(140 + RngI(&r, 40)), (unsigned char)(40 + RngI(&r, 30)), 120};
                float gy = RenderGroundY(px, pz);
                AddCrystal(&b, px, fminf(Y, gy) - 0.02f, pz, sz, hh, 0.25f + RngF(&r) * 0.3f, RngF(&r) * 6.28f, oc);
            }
        }
    Mesh m = {0};
    m.vertexCount = b.vc;
    m.triangleCount = b.ic / 3;
    m.vertices = MemAlloc(sizeof(float) * 3 * b.vc); memcpy(m.vertices, b.v, sizeof(float) * 3 * b.vc);
    m.normals = MemAlloc(sizeof(float) * 3 * b.vc); memcpy(m.normals, b.n, sizeof(float) * 3 * b.vc);
    m.texcoords = MemAlloc(sizeof(float) * 2 * b.vc); memcpy(m.texcoords, b.t, sizeof(float) * 2 * b.vc);
    m.texcoords2 = MemAlloc(sizeof(float) * 2 * b.vc); memcpy(m.texcoords2, b.t2, sizeof(float) * 2 * b.vc);
    m.colors = MemAlloc(4 * b.vc); memcpy(m.colors, b.c, 4 * b.vc);
    m.indices = MemAlloc(sizeof(unsigned short) * b.ic); memcpy(m.indices, b.idx, sizeof(unsigned short) * b.ic);
    MemFree(b.v); MemFree(b.n); MemFree(b.t); MemFree(b.t2); MemFree(b.c); MemFree(b.idx);
    UploadMesh(&m, false);
    R.chunks[cy][cx] = m;
    R.chunkOk[cy][cx] = true;
    R.chunkDirty[cy][cx] = false;
}

static int s_tdx0 = 1 << 30, s_tdy0 = 1 << 30, s_tdx1 = -1, s_tdy1 = -1;

void RenderMarkTerrainDirty(int x, int y) {
    for (int dy = -2; dy <= 2; dy++)
        for (int dx = -2; dx <= 2; dx++) {
            int xx = x + dx, yy = y + dy;
            if (!InMap(xx, yy)) continue;
            R.chunkDirty[yy / CHUNK][xx / CHUNK] = true;
        }
    if (x - 2 < s_tdx0) s_tdx0 = x - 2;
    if (y - 2 < s_tdy0) s_tdy0 = y - 2;
    if (x + 3 > s_tdx1) s_tdx1 = x + 3;
    if (y + 3 > s_tdy1) s_tdy1 = y + 3;
    R.hDirty = true;
}

static Texture2D s_tTex;
static bool s_tTexOk;

void RenderReloadMap(void) {
    if (g_headless) return;
    R.look = LOOKS[CurTheme()];
    int mx = G.w > G.h ? G.w : G.h;
    s_res = mx <= 128 ? 5 : (mx <= 176 ? 4 : 3);
    s_TW = G.w * s_res + 1;
    s_TH = G.h * s_res + 1;
    ComputeTRegion(0, 0, G.w, G.h);
    BuildFluidMesh();
    for (int cy = 0; cy < MAXCH; cy++)
        for (int cx = 0; cx < MAXCH; cx++) {
            if (R.chunkOk[cy][cx]) { UnloadMesh(R.chunks[cy][cx]); R.chunkOk[cy][cx] = false; }
            R.chunkDirty[cy][cx] = true;
        }
    if (R.texOk) { UnloadTexture(R.hTex); UnloadTexture(R.fTex); UnloadTexture(R.markTex); UnloadTexture(g_minimap); }
    if (s_tTexOk) UnloadTexture(s_tTex);
    R.texW = G.w; R.texH = G.h;
    for (int i = 0; i < G.w * G.h; i++) { R.hBuf[i] = (float)G.hgt[i]; R.markBuf[i] = 0; }
    Image hi = {.data = R.hBuf, .width = G.w, .height = G.h, .mipmaps = 1, .format = PIXELFORMAT_UNCOMPRESSED_R32};
    R.hTex = LoadTextureFromImage(hi);
    Image fi = {.data = G.fl, .width = G.w, .height = G.h, .mipmaps = 1, .format = PIXELFORMAT_UNCOMPRESSED_R32};
    R.fTex = LoadTextureFromImage(fi);
    Image ti = {.data = s_T, .width = s_TW, .height = s_TH, .mipmaps = 1, .format = PIXELFORMAT_UNCOMPRESSED_R32};
    s_tTex = LoadTextureFromImage(ti);
    s_tTexOk = true;
    Image mi = {.data = R.markBuf, .width = G.w, .height = G.h, .mipmaps = 1, .format = PIXELFORMAT_UNCOMPRESSED_GRAYSCALE};
    R.markTex = LoadTextureFromImage(mi);
    Image mm = GenImageColor(G.w, G.h, BLACK);
    g_minimap = LoadTextureFromImage(mm);
    UnloadImage(mm);
    SetTextureFilter(g_minimap, TEXTURE_FILTER_BILINEAR);
    s_miniOk = true;
    R.texOk = true;
    R.hDirty = false;
    s_tdx0 = s_tdy0 = 1 << 30; s_tdx1 = s_tdy1 = -1;
    UpdateMinimap();
}

static void UpdateMapTextures(void) {
    if (!R.texOk) return;
    if (R.hDirty) {
        for (int i = 0; i < G.w * G.h; i++) R.hBuf[i] = (float)G.hgt[i];
        UpdateTexture(R.hTex, R.hBuf);
        if (s_tdx1 >= 0) {
            ComputeTRegion(s_tdx0, s_tdy0, s_tdx1, s_tdy1);
            UpdateTexture(s_tTex, s_T);
            s_tdx0 = s_tdy0 = 1 << 30; s_tdx1 = s_tdy1 = -1;
        }
        R.hDirty = false;
    }
    UpdateTexture(R.fTex, G.fl);
    for (int i = 0; i < G.w * G.h; i++) R.markBuf[i] = G.mark[i] >= 0 ? (uint8_t)(G.mark[i] + 1) : 0;
    UpdateTexture(R.markTex, R.markBuf);
    int rebuilt = 0;
    for (int cy = 0; cy < MAXCH; cy++)
        for (int cx = 0; cx < MAXCH; cx++)
            if (R.chunkDirty[cy][cx] && cx * CHUNK < G.w && cy * CHUNK < G.h) {
                if (rebuilt < 8) { BuildChunk(cx, cy); rebuilt++; }
            }
}

void UpdateMinimap(void) {
    if (!s_miniOk) return;
    for (int y = 0; y < G.h; y++)
        for (int x = 0; x < G.w; x++) {
            int i = Idx(x, y);
            Color c = ThemeColor(G.hgt[i]);
            float d = G.fl[i];
            if (d > WET_EPS) {
                float t = Clampf(0.45f + d * 0.25f, 0, 0.92f);
                c = (Color){(unsigned char)(c.r * (1 - t) + 120 * t), (unsigned char)(c.g * (1 - t) + 40 * t), (unsigned char)(c.b * (1 - t) + 210 * t), 255};
            } else if (d < -WET_EPS) {
                float t = Clampf(0.5f - d * 0.2f, 0, 0.9f);
                c = (Color){(unsigned char)(c.r * (1 - t) + 255 * t), (unsigned char)(c.g * (1 - t) + 210 * t), (unsigned char)(c.b * (1 - t) + 120 * t), 255};
            } else if (G.ore[i]) c = (Color){220, 150, 60, 255};
            s_miniPix[i] = c;
        }
    UpdateTexture(g_minimap, s_miniPix);
}

/* ---------------- decals ---------------- */

static float s_ringLvl, s_ringHb;

static void AddRing(float x, float z, float r, int filled, Color c) {
    if (R.ringN >= 12) { s_ringLvl = 0; s_ringHb = 0; return; }
    int i = R.ringN++;
    R.ringExtData[i * 4] = s_ringLvl; R.ringExtData[i * 4 + 1] = s_ringHb; R.ringExtData[i * 4 + 2] = 0; R.ringExtData[i * 4 + 3] = 0;
    s_ringLvl = 0; s_ringHb = 0;
    R.ringData[i * 4] = x; R.ringData[i * 4 + 1] = z; R.ringData[i * 4 + 2] = r; R.ringData[i * 4 + 3] = (float)filled;
    R.ringColData[i * 4] = c.r / 255.0f; R.ringColData[i * 4 + 1] = c.g / 255.0f; R.ringColData[i * 4 + 2] = c.b / 255.0f; R.ringColData[i * 4 + 3] = c.a / 255.0f;
}

void SetDecalRings(void) {
    R.ringN = 0;
    R.fpRect[0] = R.fpRect[1] = R.fpRect[2] = R.fpRect[3] = 0;
    if (g_screen != SCR_GAME) return;
    if (g_tool == TOOL_PLACE && g_placeType > 0 && g_hoverValid) {
        const UnitDef *d = &UDEF[g_placeType];
        float cx = g_placeX + d->size * 0.5f, cz = g_placeY + d->size * 0.5f;
        Color ok = g_placeOk ? (Color){90, 255, 160, 255} : (Color){255, 90, 80, 255};
        R.fpRect[0] = g_placeX; R.fpRect[1] = g_placeY; R.fpRect[2] = g_placeX + d->size; R.fpRect[3] = g_placeY + d->size;
        R.fpCol[0] = ok.r / 255.0f; R.fpCol[1] = ok.g / 255.0f; R.fpCol[2] = ok.b / 255.0f; R.fpCol[3] = 1;
        if (d->wRange > 0) { s_ringLvl = G.hgt[Idx(g_placeX, g_placeY)]; s_ringHb = HeightBonus(g_placeType); AddRing(cx, cz, d->wRange, 1, (Color){255, 200, 120, 200}); }
        if (d->node) AddRing(cx, cz, d->range, 0, (Color){110, 210, 255, 170});
        if (g_placeType == U_MAST) AddRing(cx, cz, 30, 0, (Color){110, 210, 255, 90});
        if (g_placeType == U_SEVERER) {
            for (int e = 0; e < G.enemyCount && R.ringN < 12; e++) {
                Enemy *en = &G.enemies[e];
                if (!en->alive || en->sealed) continue;
                AddRing(en->x + 1.0f, en->y + 1.0f, 6.0f, 1, (Color){220, 140, 255, 160});
            }
        }
    }
    if (g_tool == TOOL_LANTERN && g_hoverValid) {
        R.fpRect[0] = g_placeX; R.fpRect[1] = g_placeY; R.fpRect[2] = g_placeX + 5; R.fpRect[3] = g_placeY + 5;
        Color ok = g_placeOk ? (Color){90, 255, 160, 255} : (Color){255, 90, 80, 255};
        R.fpCol[0] = ok.r / 255.0f; R.fpCol[1] = ok.g / 255.0f; R.fpCol[2] = ok.b / 255.0f; R.fpCol[3] = 1;
    }
    if (g_tool == TOOL_MOVE && g_hoverValid && g_selected >= 0 && G.units[g_selected].alive) {
        int sz = UDEF[G.units[g_selected].type].size;
        R.fpRect[0] = g_placeX; R.fpRect[1] = g_placeY; R.fpRect[2] = g_placeX + sz; R.fpRect[3] = g_placeY + sz;
        Color ok = g_placeOk ? (Color){90, 255, 160, 255} : (Color){255, 90, 80, 255};
        R.fpCol[0] = ok.r / 255.0f; R.fpCol[1] = ok.g / 255.0f; R.fpCol[2] = ok.b / 255.0f; R.fpCol[3] = 1;
        const UnitDef *d = &UDEF[G.units[g_selected].type];
        if (d->wRange > 0) { s_ringLvl = G.hgt[Idx(g_placeX, g_placeY)]; s_ringHb = HeightBonus(G.units[g_selected].type); AddRing(g_placeX + sz * 0.5f, g_placeY + sz * 0.5f, d->wRange, 1, (Color){255, 200, 120, 160}); }
    }
    if (g_tool == TOOL_TARGET && g_hoverValid) {
        float r = 2.5f;
        if (g_selected >= 0 && G.units[g_selected].type == U_UPLINK) r = 9;
        if (g_selected >= 0 && G.units[g_selected].type == U_COLOSSUS) r = 5.5f;
        AddRing(g_hoverX + 0.5f, g_hoverY + 0.5f, r, 1, (Color){255, 120, 90, 230});
    }
    for (int i = 0; i < G.unitHi && R.ringN < 12; i++) {
        Unit *u = &G.units[i];
        if (!u->alive || !u->sel) continue;
        const UnitDef *d = &UDEF[u->type];
        Vector2 c = UnitCenter(u);
        AddRing(c.x, c.y, d->size * 0.72f + 0.2f, 0, (Color){120, 255, 200, 255});
        if (d->wRange > 0 && u->type != U_SEVERER) { s_ringLvl = u->lvl; s_ringHb = HeightBonus(u->type); AddRing(c.x, c.y, d->wRange, 1, (Color){255, 210, 130, 170}); }
        if (d->node && u->type != U_LANTERN) AddRing(c.x, c.y, d->range, 0, (Color){110, 210, 255, 130});
        if ((u->type == U_AERIE || u->type == U_COLOSSUS) && u->ftx >= 0) AddRing(u->ftx + 0.5f, u->fty + 0.5f, 3, 0, (Color){255, 120, 90, 220});
    }
}

/* ---------------- picking ---------------- */

Ray GetPickRay(Vector2 mouse, Camera3D cam) {
    return GetScreenToWorldRayEx(mouse, cam, GetScreenWidth(), GetScreenHeight());
}

bool PickTerrain(Ray r, Vector3 *hit, int *cx, int *cy) {
    Vector3 p = r.position, d = r.direction;
    float topY = 16 * HU;
    float t = 0;
    if (p.y > topY && d.y < 0) t = (p.y - topY) / -d.y;
    float step = 0.12f;
    Vector3 prev = Vector3Add(p, Vector3Scale(d, t));
    for (int i = 0; i < 9000; i++) {
        t += step;
        Vector3 q = Vector3Add(p, Vector3Scale(d, t));
        if (q.y < -3) return false;
        int x = (int)floorf(q.x), y = (int)floorf(q.z);
        if (InMap(x, y)) {
            float th = G.hgt[Idx(x, y)] * HU;
            if (q.y <= th) {
                int px = (int)floorf(prev.x), py = (int)floorf(prev.z);
                if (InMap(px, py) && prev.y > th && (px != x || py != y)) {
                    float ph = G.hgt[Idx(px, py)] * HU;
                    if (prev.y <= ph + 0.01f) { x = px; y = py; th = ph; }
                }
                *cx = x; *cy = y;
                hit->x = q.x; hit->y = th; hit->z = q.z;
                return true;
            }
        }
        prev = q;
        if (t > 1500) break;
    }
    return false;
}

/* ---------------- world render ---------------- */

extern void DrawWorldUnits(Camera3D cam, bool depthOnly);

static void DrawTerrainChunks(Material *mat) {
    for (int cy = 0; cy < MAXCH; cy++)
        for (int cx = 0; cx < MAXCH; cx++)
            if (R.chunkOk[cy][cx]) DrawMesh(R.chunks[cy][cx], *mat, MatrixIdentity());
}

static void ShadowPass(void) {
    if (!S.shadows || !R.shadowOk) return;
    float cx = G.w * 0.5f, cz = G.h * 0.5f;
    float ext = (G.w > G.h ? G.w : G.h) * 0.78f + 6;
    Camera3D lc = {0};
    lc.position = Vector3Add((Vector3){cx, 4, cz}, Vector3Scale(R.sunDir, 400));
    lc.target = (Vector3){cx, 4, cz};
    lc.up = (Vector3){0, 1, 0};
    lc.fovy = ext * 2;
    lc.projection = CAMERA_ORTHOGRAPHIC;
    BeginTextureMode(R.shadow);
    ClearBackground(WHITE);
    rlSetClipPlanes(100.0, 800.0);
    BeginMode3D(lc);
    R.lightVP = MatrixMultiply(rlGetMatrixModelview(), rlGetMatrixProjection());
    DrawTerrainChunks(&R.depthMat);
    DrawWorldUnits(lc, true);
    EndMode3D();
    EndTextureMode();
    rlSetClipPlanes(0.5, 1600.0);
}

static void DrawSky(Camera3D cam) {
    Vector3 tint = R.look.tint, pc = R.look.planet, pd = Vector3Normalize(R.look.planetDir);
    SetShaderValue(R.sky, R.skySun, &R.sunDir, SHADER_UNIFORM_VEC3);
    SetShaderValue(R.sky, R.skySunCol, &R.look.sun, SHADER_UNIFORM_VEC3);
    SetShaderValue(R.sky, R.skyTime, &g_wallTime, SHADER_UNIFORM_FLOAT);
    SetShaderValue(R.sky, R.skyTint, &tint, SHADER_UNIFORM_VEC3);
    SetShaderValue(R.sky, R.skyPlanet, &pd, SHADER_UNIFORM_VEC3);
    SetShaderValue(R.sky, R.skyPlanetCol, &pc, SHADER_UNIFORM_VEC3);
    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    Matrix m = MatrixMultiply(MatrixScale(1200, 1200, 1200), MatrixTranslate(cam.position.x, cam.position.y, cam.position.z));
    DrawMesh(R.skyMesh, R.skyMat, m);
    rlEnableBackfaceCulling();
    rlEnableDepthMask();
}

static void DrawFluid(void) {
    Vector2 mapN = {(float)G.w, (float)G.h};
    float hu = HU, res = (float)s_res;
    SetShaderValue(R.fluid, R.fMapN, &mapN, SHADER_UNIFORM_VEC2);
    SetShaderValue(R.fluid, R.fHU, &hu, SHADER_UNIFORM_FLOAT);
    SetShaderValue(R.fluid, GetShaderLocation(R.fluid, "RES"), &res, SHADER_UNIFORM_FLOAT);
    R.fluidMat.maps[MATERIAL_MAP_DIFFUSE].texture = R.hTex;
    R.fluidMat.maps[MATERIAL_MAP_SPECULAR].texture = R.fTex;
    R.fluidMat.maps[MATERIAL_MAP_NORMAL].texture = (S.shadows && R.shadowOk) ? R.shadow.depth : R.whiteTex;
    R.fluidMat.maps[MATERIAL_MAP_ROUGHNESS].texture = s_tTex;
    rlDisableBackfaceCulling();
    for (int pass = 0; pass < 2; pass++) {
        float sg = pass == 0 ? 1.0f : -1.0f;
        SetShaderValue(R.fluid, R.fSgn, &sg, SHADER_UNIFORM_FLOAT);
        for (int cy = 0; cy < MAXCH; cy++)
            for (int cx = 0; cx < MAXCH; cx++) {
                if (!(g_wetChunk[cy][cx] & (pass == 0 ? 1 : 2))) continue;
                Vector2 off = {(float)(cx * CHUNK), (float)(cy * CHUNK)};
                SetShaderValue(R.fluid, R.fChunk, &off, SHADER_UNIFORM_VEC2);
                DrawMesh(R.fluidMesh, R.fluidMat, MatrixIdentity());
            }
    }
    rlEnableBackfaceCulling();
}

static void DrawNetwork(Camera3D cam) {
    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    BeginBlendMode(BLEND_ADDITIVE);
    rlSetTexture(g_glowTex.id);
    rlBegin(RL_QUADS);
    float pulse = 0.75f + 0.25f * sinf(g_wallTime * 3);
    for (int i = 0; i < G.unitHi; i++) {
        Unit *a = &G.units[i];
        if (!a->alive || a->state != US_IDLE) continue;
        bool an = UDEF[a->type].node;
        for (int k = 0; k < a->nbrCount; k++) {
            int j = a->nbr[k];
            if (an && j < i) continue;
            Unit *b = &G.units[j];
            bool live = a->connected && b->connected;
            Color c = live ? (Color){(unsigned char)(60 * pulse), (unsigned char)(150 * pulse), (unsigned char)(220 * pulse), 255} : (Color){40, 50, 70, 255};
            DrawBeam3D(UnitPort(a), UnitPort(b), live ? 0.16f : 0.10f, c);
        }
    }
    for (int p = 0; p < MAX_PACKETS; p++) {
        Packet *pk = &G.packets[p];
        if (!pk->alive) continue;
        Unit *a = &G.units[pk->path[pk->seg]], *b = &G.units[pk->path[pk->seg + 1]];
        Vector3 pos = Vector3Lerp(UnitPort(a), UnitPort(b), Clampf(pk->t, 0, 1));
        Color c = pk->type == P_BUILD ? (Color){255, 245, 200, 255} : (pk->type == P_LUMEN ? (Color){255, 190, 80, 255} : (Color){120, 220, 255, 255});
        Vector3 fwd = Vector3Normalize(Vector3Subtract(cam.target, cam.position));
        Vector3 right = Vector3Normalize(Vector3CrossProduct(fwd, cam.up));
        Vector3 up = Vector3CrossProduct(right, fwd);
        float s = 0.42f;
        Vector3 r = Vector3Scale(right, s * 0.5f), u = Vector3Scale(up, s * 0.5f);
        rlColor4ub(c.r, c.g, c.b, 255);
        rlTexCoord2f(0, 0); rlVertex3f(pos.x - r.x - u.x, pos.y - r.y - u.y, pos.z - r.z - u.z);
        rlTexCoord2f(0, 1); rlVertex3f(pos.x - r.x + u.x, pos.y - r.y + u.y, pos.z - r.z + u.z);
        rlTexCoord2f(1, 1); rlVertex3f(pos.x + r.x + u.x, pos.y + r.y + u.y, pos.z + r.z + u.z);
        rlTexCoord2f(1, 0); rlVertex3f(pos.x + r.x - u.x, pos.y + r.y - u.y, pos.z + r.z - u.z);
    }
    rlEnd();
    rlDrawRenderBatchActive();
    rlSetTexture(0);
    EndBlendMode();
    rlEnableDepthMask();
    rlEnableBackfaceCulling();
}

void RenderBeginScene(void) {}
Material *RenderUnitMaterial(void) { return &R.unitMat; }
Material *RenderDepthMaterial(void) { return &R.depthMat; }
Shader RenderUnitShader(void) { return R.unit; }

void RenderWorld(Camera3D cam, bool forTitle) {
    RenderResize();
    UpdateMapTextures();
    SetDecalRings();
    ShadowPass();

    BeginTextureMode(R.scene);
    ClearBackground((Color){2, 3, 8, 255});
    rlSetClipPlanes(0.5, 1600.0);
    BeginMode3D(cam);
    DrawSky(cam);

    ApplyLit(R.terrain, &R.lt, cam, true);
    float grid = forTitle ? 0.0f : ((g_tool == TOOL_PLACE || g_tool == TOOL_LANTERN || g_tool == TOOL_MOVE || g_tool == TOOL_TERRA) ? 0.55f : (S.grid ? 0.18f : 0.0f));
    SetShaderValue(R.terrain, R.tGrid, &grid, SHADER_UNIFORM_FLOAT);
    Vector2 ms = {(float)G.w, (float)G.h};
    SetShaderValue(R.terrain, R.tMap, &ms, SHADER_UNIFORM_VEC2);
    SetShaderValue(R.terrain, R.tFp, R.fpRect, SHADER_UNIFORM_VEC4);
    SetShaderValue(R.terrain, R.tFpCol, R.fpCol, SHADER_UNIFORM_VEC4);
    float hu = HU;
    SetShaderValue(R.terrain, R.tHU, &hu, SHADER_UNIFORM_FLOAT);
    int dbg = getenv("GLOAM_DBG") ? atoi(getenv("GLOAM_DBG")) : 0;
    SetShaderValue(R.terrain, GetShaderLocation(R.terrain, "dbg"), &dbg, SHADER_UNIFORM_INT);
    R.terrainMat.maps[MATERIAL_MAP_DIFFUSE].texture = R.whiteTex;
    R.terrainMat.maps[MATERIAL_MAP_SPECULAR].texture = R.markTex;
    R.terrainMat.maps[MATERIAL_MAP_NORMAL].texture = (S.shadows && R.shadowOk) ? R.shadow.depth : R.whiteTex;
    DrawTerrainChunks(&R.terrainMat);

    ApplyLit(R.unit, &R.lu, cam, false);
    R.unitMat.maps[MATERIAL_MAP_NORMAL].texture = (S.shadows && R.shadowOk) ? R.shadow.depth : R.whiteTex;
    DrawWorldUnits(cam, false);

    ApplyLit(R.fluid, &R.lf, cam, true);
    DrawFluid();

    DrawNetwork(cam);
    extern void DrawWorldOverlays(Camera3D cam);
    DrawWorldOverlays(cam);
    FxDraw(cam);
    EndMode3D();
    EndTextureMode();
}

void RenderPostAndPresent(void) {
    int w = R.sw, h = R.sh;
    Rectangle src = {0, 0, (float)w, -(float)h};
    if (S.bloom) {
        float thr = 0.72f;
        SetShaderValue(g_brightShader, R.brThr, &thr, SHADER_UNIFORM_FLOAT);
        BeginTextureMode(R.bright);
        ClearBackground(BLACK);
        BeginShaderMode(g_brightShader);
        DrawTexturePro(R.scene.texture, src, (Rectangle){0, 0, (float)R.bright.texture.width, (float)R.bright.texture.height}, (Vector2){0, 0}, 0, WHITE);
        EndShaderMode();
        EndTextureMode();
        RenderTexture2D *bsrc = &R.bright;
        for (int it = 0; it < 2; it++) {
            float bw = (float)R.blurA.texture.width, bh = (float)R.blurA.texture.height;
            Vector2 dh = {(1.0f + it) / bw, 0}, dv = {0, (1.0f + it) / bh};
            SetShaderValue(R.blur, R.blDir, &dh, SHADER_UNIFORM_VEC2);
            BeginTextureMode(R.blurA);
            ClearBackground(BLACK);
            BeginShaderMode(R.blur);
            DrawTexturePro(bsrc->texture, (Rectangle){0, 0, (float)bsrc->texture.width, -(float)bsrc->texture.height}, (Rectangle){0, 0, bw, bh}, (Vector2){0, 0}, 0, WHITE);
            EndShaderMode();
            EndTextureMode();
            SetShaderValue(R.blur, R.blDir, &dv, SHADER_UNIFORM_VEC2);
            BeginTextureMode(R.blurB);
            ClearBackground(BLACK);
            BeginShaderMode(R.blur);
            DrawTexturePro(R.blurA.texture, (Rectangle){0, 0, bw, -bh}, (Rectangle){0, 0, bw, bh}, (Vector2){0, 0}, 0, WHITE);
            EndShaderMode();
            EndTextureMode();
            bsrc = &R.blurB;
        }
    }
    Vector2 rcp = {1.0f / w, 1.0f / h};
    float bk = S.bloom ? 0.6f : 0.0f;
    int fx = 1;
    SetShaderValue(R.comp, R.cRcp, &rcp, SHADER_UNIFORM_VEC2);
    SetShaderValue(R.comp, R.cBloom, &bk, SHADER_UNIFORM_FLOAT);
    SetShaderValue(R.comp, R.cFxaa, &fx, SHADER_UNIFORM_INT);
    BeginShaderMode(R.comp);
    SetShaderValueTexture(R.comp, R.cTex1, S.bloom ? R.blurB.texture : R.whiteTex);
    float sx = (float)GetScreenWidth(), sy = (float)GetScreenHeight();
    DrawTexturePro(R.scene.texture, src, (Rectangle){0, 0, sx, sy}, (Vector2){0, 0}, 0, WHITE);
    EndShaderMode();
}

/* ---------------- unit icons ---------------- */

Texture2D RenderUnitIcon(int type) {
    int sz = 96;
    RenderTexture2D rt = LoadRenderTexture(sz, sz);
    const UnitDef *d = &UDEF[type];
    float s = (float)d->size;
    Camera3D cam = {0};
    float dist = 2.6f + s * 1.25f;
    cam.target = (Vector3){0, 0.35f + s * 0.18f, 0};
    cam.position = (Vector3){dist * 0.75f, dist * 0.72f + 0.6f, dist * 0.85f};
    cam.up = (Vector3){0, 1, 0};
    cam.fovy = 30;
    cam.projection = CAMERA_PERSPECTIVE;
    Unit u = {0};
    u.type = (uint8_t)type; u.alive = 1; u.complete = 1; u.enabled = 1; u.yaw = -0.6f; u.pitch = 0.3f; u.anim = 1.3f; u.hp = d->hp;
    u.x = 0; u.y = 0; u.charge = 1; u.ammo = d->ammoMax; u.hurtT = 99; u.connected = 1;
    BeginTextureMode(rt);
    ClearBackground(BLANK);
    rlSetClipPlanes(0.1, 100.0);
    BeginMode3D(cam);
    Look save = R.look;
    R.look.fogDen = 0;
    int so = S.shadows; S.shadows = false;
    ApplyLit(R.unit, &R.lu, cam, false);
    DrawUnitModel(&u, (Vector3){0, 0, 0}, 1, 0);
    S.shadows = so;
    R.look = save;
    EndMode3D();
    EndTextureMode();
    rlSetClipPlanes(0.5, 1600.0);
    Image img = LoadImageFromTexture(rt.texture);
    ImageFlipVertical(&img);
    Texture2D t = LoadTextureFromImage(img);
    SetTextureFilter(t, TEXTURE_FILTER_BILINEAR);
    UnloadImage(img);
    UnloadRenderTexture(rt);
    return t;
}
