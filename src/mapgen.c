#include "gloam.h"

static float StyleField(const MissionDef *m, float u, float v, uint32_t seed) {
    float r = m->rough > 0 ? m->rough : 1.0f;
    float wu = u + 0.07f * (Fbm(u * 3.1f, v * 3.1f, 3, seed + 11) - 0.5f) * 2;
    float wv = v + 0.07f * (Fbm(u * 3.1f + 7.7f, v * 3.1f + 2.2f, 3, seed + 17) - 0.5f) * 2;
    float h = 0;
    switch (m->style) {
    default:
    case ST_HIGHLANDS: {
        float n = Fbm(wu * 4.2f * r, wv * 4.2f * r, 5, seed);
        h = Clampf((n - 0.22f) / 0.56f, 0, 1);
        h = h * h * (3 - 2 * h) * 0.85f + h * 0.15f;
    } break;
    case ST_CANYON: {
        float rr = Ridged(wu * 2.6f * r, wv * 2.6f * r, 4, seed);
        float depth = Smooth01(0.50f, 0.90f, rr);
        h = 0.80f - depth * 0.68f + 0.16f * (Fbm(wu * 7, wv * 7, 3, seed + 3) - 0.5f);
    } break;
    case ST_ISLANDS: {
        float n = Fbm(wu * 3.8f * r, wv * 3.8f * r, 5, seed);
        if (n > 0.53f) h = 0.30f + (n - 0.53f) * 2.1f;
        else h = 0.02f + Smooth01(0.25f, 0.53f, n) * 0.12f;
    } break;
    case ST_MESA: {
        float plains = 0.10f + 0.20f * Fbm(wu * 6 * r, wv * 6 * r, 4, seed + 1);
        float mm = Fbm(wu * 3.2f * r, wv * 3.2f * r, 4, seed + 5);
        float mesa = Smooth01(0.54f, 0.66f, mm);
        h = plains + mesa * (0.45f + 0.25f * Fbm(wu * 2, wv * 2, 2, seed + 9));
    } break;
    case ST_VALLEY: {
        float ph = Hash2(1, 2, seed) * 6.28f;
        float cy = 0.5f + 0.22f * sinf(u * 6.2831f * 1.1f + ph) + 0.12f * (Fbm(u * 3, 0.5f, 3, seed + 21) - 0.5f);
        float dist = fabsf(v - cy);
        float val = Smooth01(0.03f, 0.26f, dist);
        h = 0.08f + val * 0.62f + 0.22f * (Fbm(wu * 5 * r, wv * 5 * r, 4, seed + 4) - 0.3f) * val;
    } break;
    case ST_CRATER: {
        float dx = wu - 0.5f, dy = wv - 0.5f;
        float d = sqrtf(dx * dx + dy * dy);
        float bowl = Smooth01(0.08f, 0.36f, d);
        float rim = expf(-((d - 0.40f) / 0.07f) * ((d - 0.40f) / 0.07f));
        h = 0.08f + bowl * 0.30f + rim * 0.42f + 0.16f * (Fbm(wu * 6 * r, wv * 6 * r, 4, seed + 2) - 0.4f);
        if (d > 0.47f) h = 0.30f + 0.25f * Fbm(wu * 5, wv * 5, 3, seed + 6);
    } break;
    }
    return Clampf(h, 0, 1);
}

void FlattenArea(int x0, int y0, int sz, int lvl) {
    for (int y = y0; y < y0 + sz; y++)
        for (int x = x0; x < x0 + sz; x++)
            if (InMap(x, y)) G.hgt[Idx(x, y)] = (uint8_t)lvl;
}

static int MedianLevel(int x0, int y0, int sz) {
    int hist[32] = {0}, n = 0;
    for (int y = y0; y < y0 + sz; y++)
        for (int x = x0; x < x0 + sz; x++)
            if (InMap(x, y)) { hist[G.hgt[Idx(x, y)] & 31]++; n++; }
    int acc = 0;
    for (int i = 0; i < 32; i++) { acc += hist[i]; if (acc * 2 >= n) return i; }
    return 0;
}

static void Despeckle(void) {
    static uint8_t tmp[MAXCELLS];
    memcpy(tmp, G.hgt, G.w * G.h);
    for (int y = 0; y < G.h; y++)
        for (int x = 0; x < G.w; x++) {
            int me = G.hgt[Idx(x, y)], same = 0;
            int cnt[32] = {0};
            for (int dy = -1; dy <= 1; dy++)
                for (int dx = -1; dx <= 1; dx++) {
                    if (!dx && !dy) continue;
                    int nx = x + dx, ny = y + dy;
                    if (!InMap(nx, ny)) { same++; continue; }
                    int l = G.hgt[Idx(nx, ny)];
                    if (l == me) same++;
                    cnt[l & 31]++;
                }
            if (same <= 2) {
                int best = me, bc = -1;
                for (int l = 0; l < 32; l++) if (cnt[l] > bc) { bc = cnt[l]; best = l; }
                tmp[Idx(x, y)] = (uint8_t)best;
            }
        }
    memcpy(G.hgt, tmp, G.w * G.h);
}

static void Majority(void) {
    static uint8_t tmp[MAXCELLS];
    memcpy(tmp, G.hgt, G.w * G.h);
    for (int y = 1; y < G.h - 1; y++)
        for (int x = 1; x < G.w - 1; x++) {
            int cnt[32] = {0};
            for (int dy = -1; dy <= 1; dy++)
                for (int dx = -1; dx <= 1; dx++)
                    if (dx || dy) cnt[G.hgt[Idx(x + dx, y + dy)] & 31]++;
            int best = -1, bc = 0;
            for (int l = 0; l < 32; l++) if (cnt[l] > bc) { bc = cnt[l]; best = l; }
            if (bc >= 5 && best != G.hgt[Idx(x, y)]) tmp[Idx(x, y)] = (uint8_t)best;
        }
    memcpy(G.hgt, tmp, G.w * G.h);
}

static float DistStart(int x, int y, int sx, int sy) {
    float dx = (float)(x - sx), dy = (float)(y - sy);
    return sqrtf(dx * dx + dy * dy);
}

typedef struct { int x, y; } P2;
static P2 placed[256];
static int placedN;

static bool FarFromPlaced(int x, int y, float minD) {
    for (int i = 0; i < placedN; i++) {
        float dx = (float)(placed[i].x - x), dy = (float)(placed[i].y - y);
        if (dx * dx + dy * dy < minD * minD) return false;
    }
    return true;
}

static bool FindSpot(uint32_t *rng, int sx, int sy, float dmin, float dmax, float spacing, int sz, P2 *out, bool preferFar) {
    float bestScore = -1e9f; P2 best = {-1, -1};
    for (int t = 0; t < 900; t++) {
        int x = 7 + RngI(rng, G.w - 14 - sz), y = 7 + RngI(rng, G.h - 14 - sz);
        float d = DistStart(x, y, sx, sy);
        if (d < dmin || d > dmax) continue;
        if (!FarFromPlaced(x, y, spacing)) continue;
        bool clear = true;
        for (int yy = y - 1; yy <= y + sz && clear; yy++)
            for (int xx = x - 1; xx <= x + sz; xx++)
                if (InMap(xx, yy) && G.occ[Idx(xx, yy)] != -1) { clear = false; break; }
        if (!clear) continue;
        float score = preferFar ? d + RngF(rng) * 10 : RngF(rng);
        if (score > bestScore) { bestScore = score; best.x = x; best.y = y; }
        if (!preferFar && t > 40 && bestScore > -1e8f) break;
    }
    if (best.x < 0) return false;
    *out = best;
    return true;
}

static void PlaceOre(uint32_t *rng, int cx, int cy, float rad) {
    for (int y = (int)(cy - rad - 1); y <= cy + rad + 1; y++)
        for (int x = (int)(cx - rad - 1); x <= cx + rad + 1; x++) {
            if (!InMap(x, y)) continue;
            float dx = x - cx, dy = y - cy;
            float d = sqrtf(dx * dx + dy * dy) + (Hash2(x, y, 99) - 0.5f) * 1.2f;
            if (d <= rad) G.ore[Idx(x, y)] = 1;
        }
    (void)rng;
}

void GenerateMap(const MissionDef *m) {
    G.w = m->w; G.h = m->h;
    if (G.w > MAXW) G.w = MAXW;
    if (G.h > MAXH) G.h = MAXH;
    uint32_t seed = m->seed ? m->seed : 1234;
    uint32_t rng = seed * 2654435761u + 7;
    int maxL = m->maxLevel > 0 ? m->maxLevel : 10;
    if (maxL > 15) maxL = 15;

    for (int y = 0; y < G.h; y++)
        for (int x = 0; x < G.w; x++) {
            float u = (x + 0.5f) / G.w, v = (y + 0.5f) / G.h;
            float h = StyleField(m, u, v, seed);
            int l = (int)floorf(h * maxL + 0.5f);
            if (l < 0) l = 0;
            if (l > maxL) l = maxL;
            int i = Idx(x, y);
            G.hgt[i] = (uint8_t)l;
            G.fl[i] = 0;
            G.ore[i] = 0;
            G.mark[i] = -1;
            G.occ[i] = -1;
        }
    Despeckle();
    for (int k = 0; k < 3; k++) Majority();
    Despeckle();

    int sx = (int)(m->sx * G.w), sy = (int)(m->sy * G.h);
    if (sx < 8) sx = 8;
    if (sy < 8) sy = 8;
    if (sx > G.w - 9) sx = G.w - 9;
    if (sy > G.h - 9) sy = G.h - 9;
    int sl = MedianLevel(sx - 4, sy - 4, 9);
    if (sl < 2 && maxL >= 4) sl = 2;
    for (int y = sy - 7; y <= sy + 7; y++)
        for (int x = sx - 7; x <= sx + 7; x++) {
            if (!InMap(x, y)) continue;
            float dx = x + 0.5f - sx, dy = y + 0.5f - sy;
            float d = sqrtf(dx * dx + dy * dy) + (Hash2(x, y, seed + 31) - 0.5f) * 1.4f;
            if (d <= 5.6f || (abs(x - sx) <= 3 && abs(y - sy) <= 3)) G.hgt[Idx(x, y)] = (uint8_t)sl;
        }

    float diag = sqrtf((float)(G.w * G.w + G.h * G.h));
    placedN = 0;
    placed[placedN++] = (P2){sx, sy};

    /* lantern first so occupancy blocks the start */
    G.lantern = UnitCreate(U_LANTERN, sx - 2, sy - 2, true);

    /* ore near start then elsewhere */
    for (int k = 0; k < m->ore; k++) {
        P2 p;
        float dmin = k == 0 ? 9 : diag * 0.12f, dmax = k == 0 ? 16 : diag * 0.7f;
        if (FindSpot(&rng, sx, sy, dmin, dmax, 10, 2, &p, false)) {
            PlaceOre(&rng, p.x, p.y, 2.2f + RngF(&rng) * 1.6f);
            placed[placedN++] = p;
        }
    }

    static const float vAmt[4] = {6, 16, 40, 90};
    static const float vInt[4] = {2.0f, 2.5f, 3.5f, 4.5f};
    for (int s = 3; s >= 0; s--)
        for (int k = 0; k < m->vents[s]; k++) {
            P2 p;
            float dmin = diag * (s >= 2 ? 0.42f : 0.30f);
            if (!FindSpot(&rng, sx, sy, dmin, diag, 14, 2, &p, true) &&
                !FindSpot(&rng, sx, sy, diag * 0.2f, diag, 8, 2, &p, true)) continue;
            int l = G.hgt[Idx(p.x, p.y)];
            FlattenArea(p.x, p.y, 2, l);
            int e = EnemyCreate(E_VENT, p.x, p.y, vAmt[s], vInt[s]);
            if (e >= 0) G.enemies[e].delay = m->ventDelay + RngF(&rng) * 6;
            placed[placedN++] = p;
        }

    for (int k = 0; k < m->spires + m->hives; k++) {
        bool spire = k < m->spires;
        P2 p;
        float dmin = diag * 0.28f;
        if (!FindSpot(&rng, sx, sy, dmin, diag, 12, 2, &p, true)) continue;
        FlattenArea(p.x, p.y, 2, G.hgt[Idx(p.x, p.y)]);
        int e = EnemyCreate(spire ? E_SPIRE : E_HIVE, p.x, p.y, 0, 0);
        if (e >= 0) G.enemies[e].delay = m->spireDelay > 0 ? m->spireDelay : 60;
        placed[placedN++] = p;
    }

    for (int k = 0; k < m->beacons; k++) {
        P2 p;
        if (!FindSpot(&rng, sx, sy, diag * 0.18f, diag * 0.75f, 18, 2, &p, false)) continue;
        FlattenArea(p.x - 1, p.y - 1, 4, G.hgt[Idx(p.x, p.y)]);
        UnitCreate(U_BEACON, p.x, p.y, false);
        placed[placedN++] = p;
    }

    for (int k = 0; k < m->caches; k++) {
        P2 p;
        if (!FindSpot(&rng, sx, sy, 12, diag * 0.85f, 9, 1, &p, false)) continue;
        int u = UnitCreate(U_CACHE, p.x, p.y, true);
        if (u >= 0) {
            G.units[u].kind = (uint8_t)RngI(&rng, 3);
            G.units[u].value = 40 + RngI(&rng, 4) * 10;
        }
        placed[placedN++] = p;
    }
}
