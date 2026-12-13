#include "gloam.h"

#define FLOW_K 0.22f
#define FL_MAX 60.0f

uint8_t g_wetChunk[MAXCH][MAXCH];
int g_wetCells, g_lumenCells;
static float s_delta[MAXCELLS];

void SimFluid(void) {
    const int w = G.w, h = G.h;
    memset(s_delta, 0, sizeof(float) * w * h);
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            int i = y * w + x;
            float d = G.fl[i];
            if (d == 0) continue;
            float ad = fabsf(d);
            float s = G.hgt[i] + ad;
            int ni[4]; float f[4]; int n = 0; float sum = 0;
#define TRYN(cond, j) if (cond) { int jj = (j); float sn = G.hgt[jj] + fabsf(G.fl[jj]); float df = s - sn; if (df > 0.0005f) { ni[n] = jj; f[n] = df; sum += df; n++; } }
            TRYN(x > 0, i - 1)
            TRYN(x < w - 1, i + 1)
            TRYN(y > 0, i - w)
            TRYN(y < h - 1, i + w)
#undef TRYN
            if (!n) continue;
            float k = FLOW_K;
            if (sum * k > ad * 0.92f) k = ad * 0.92f / sum;
            float sg = d > 0 ? 1.0f : -1.0f;
            for (int q = 0; q < n; q++) {
                float a = f[q] * k * sg;
                s_delta[i] -= a;
                s_delta[ni[q]] += a;
            }
        }
    }
    memset(g_wetChunk, 0, sizeof(g_wetChunk));
    int wet = 0, lum = 0;
    for (int y = 0; y < h; y++) {
        uint8_t *row = g_wetChunk[y / CHUNK];
        for (int x = 0; x < w; x++) {
            int i = y * w + x;
            float d = G.fl[i] + s_delta[i];
            if (d > -0.0015f && d < 0.0015f) d = 0;
            if (d > FL_MAX) d = FL_MAX;
            if (d < -FL_MAX) d = -FL_MAX;
            G.fl[i] = d;
            if (d > WET_EPS || d < -WET_EPS) {
                uint8_t bit = d > 0 ? 1 : 2;
                row[x / CHUNK] |= bit;
                if (d > 0) wet++; else lum++;
                int lx = x % CHUNK, ly = y % CHUNK;
                if (lx == 0 && x > 0) g_wetChunk[y / CHUNK][x / CHUNK - 1] |= bit;
                if (lx == CHUNK - 1 && x + 1 < w) g_wetChunk[y / CHUNK][x / CHUNK + 1] |= bit;
                if (ly == 0 && y > 0) {
                    g_wetChunk[y / CHUNK - 1][x / CHUNK] |= bit;
                    if (lx == 0 && x > 0) g_wetChunk[y / CHUNK - 1][x / CHUNK - 1] |= bit;
                    if (lx == CHUNK - 1 && x + 1 < w) g_wetChunk[y / CHUNK - 1][x / CHUNK + 1] |= bit;
                }
                if (ly == CHUNK - 1 && y + 1 < h) {
                    g_wetChunk[y / CHUNK + 1][x / CHUNK] |= bit;
                    if (lx == 0 && x > 0) g_wetChunk[y / CHUNK + 1][x / CHUNK - 1] |= bit;
                    if (lx == CHUNK - 1 && x + 1 < w) g_wetChunk[y / CHUNK + 1][x / CHUNK + 1] |= bit;
                }
            }
        }
    }
    g_wetCells = wet;
    g_lumenCells = lum;
}

float RemoveGloam(int x, int y, float amt) {
    if (!InMap(x, y)) return 0;
    int i = Idx(x, y);
    float d = G.fl[i];
    if (d <= 0) return 0;
    float r = d < amt ? d : amt;
    G.fl[i] = d - r;
    G.gloamKilled += r;
    return r;
}

void AddGloam(int x, int y, float amt) {
    if (!InMap(x, y)) return;
    G.fl[Idx(x, y)] += amt;
}

void AddLumen(int x, int y, float amt) {
    if (!InMap(x, y)) return;
    int i = Idx(x, y);
    float d = G.fl[i];
    if (d > 0) G.gloamKilled += d < amt ? d : amt;
    G.fl[i] = d - amt;
    if (G.fl[i] < -FL_MAX) G.fl[i] = -FL_MAX;
}

float MaxGloamOver(int x, int y, int sz) {
    float m = 0;
    for (int yy = y; yy < y + sz; yy++)
        for (int xx = x; xx < x + sz; xx++)
            if (InMap(xx, yy)) { float d = G.fl[Idx(xx, yy)]; if (d > m) m = d; }
    return m;
}

void SplashGloam(float cx, float cy, float radius, float dmg) {
    int r = (int)ceilf(radius);
    for (int y = (int)cy - r; y <= (int)cy + r; y++)
        for (int x = (int)cx - r; x <= (int)cx + r; x++) {
            if (!InMap(x, y)) continue;
            float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
            float d = sqrtf(dx * dx + dy * dy);
            if (d > radius) continue;
            float f = 1.0f - 0.6f * (d / radius);
            RemoveGloam(x, y, dmg * f);
        }
}

void RecountWet(void) {
    memset(g_wetChunk, 0, sizeof(g_wetChunk));
    int wet = 0, lum = 0;
    for (int y = 0; y < G.h; y++)
        for (int x = 0; x < G.w; x++) {
            float d = G.fl[Idx(x, y)];
            if (d > WET_EPS || d < -WET_EPS) {
                uint8_t bit = d > 0 ? 1 : 2;
                if (d > 0) wet++; else lum++;
                for (int yy = (y > 0 ? y - 1 : 0) / CHUNK; yy <= (y + 1 < G.h ? y + 1 : y) / CHUNK; yy++)
                    for (int xx = (x > 0 ? x - 1 : 0) / CHUNK; xx <= (x + 1 < G.w ? x + 1 : x) / CHUNK; xx++) g_wetChunk[yy][xx] |= bit;
            }
        }
    g_wetCells = wet;
    g_lumenCells = lum;
}
