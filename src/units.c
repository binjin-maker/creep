#include "gloam.h"

const UnitDef UDEF[U_COUNT] = {
    [U_NONE]     = {0},
    [U_LANTERN]  = {.name = "Lantern", .desc = "Your flying city. Makes energy, sends packets and can relocate.", .size = 5, .hp = 500, .node = true, .range = 12, .cat = CAT_NET, .portH = 3.6f},
    [U_LINK]     = {.name = "Link", .desc = "Cheap relay. Carries packets across the network.", .size = 1, .hp = 20, .cost = 6, .node = true, .range = 9, .key = KEY_ONE, .cat = CAT_NET, .portH = 1.25f},
    [U_MAST]     = {.name = "Mast", .desc = "Long-range relay. Masts reach other Masts 30 cells away.", .size = 2, .hp = 45, .cost = 40, .node = true, .range = 9, .key = KEY_TWO, .cat = CAT_NET, .portH = 3.0f},
    [U_DYNAMO]   = {.name = "Dynamo", .desc = "Generates +0.8 energy per second while connected.", .size = 2, .hp = 40, .cost = 20, .key = KEY_THREE, .cat = CAT_POWER, .portH = 1.2f},
    [U_ACCUM]    = {.name = "Accumulator", .desc = "Stores +80 energy.", .size = 2, .hp = 40, .cost = 30, .key = KEY_FOUR, .cat = CAT_POWER, .portH = 1.1f},
    [U_DRILL]    = {.name = "Drill", .desc = "Mines ore. Must sit on an ore field.", .size = 2, .hp = 40, .cost = 30, .key = KEY_FIVE, .cat = CAT_POWER, .portH = 1.6f},
    [U_FORGE]    = {.name = "Forge", .desc = "Refines ore into lumen, the light that dissolves gloam.", .size = 3, .hp = 60, .cost = 50, .key = KEY_SIX, .cat = CAT_POWER, .portH = 1.7f},
    [U_LANCER]   = {.name = "Lancer", .desc = "Beam turret. Fast, short ranged, can't fire uphill. Reaches farther from high ground.", .size = 2, .hp = 40, .cost = 25, .movable = true, .ammoMax = 8, .ammoType = AM_ENERGY, .wRange = 9.5f, .reload = 0.5f, .key = KEY_Z, .cat = CAT_COMBAT, .portH = 1.0f},
    [U_LOBBER]   = {.name = "Lobber", .desc = "Artillery. Splash damage, fires over cliffs. High ground adds range.", .size = 2, .hp = 40, .cost = 40, .movable = true, .ammoMax = 6, .ammoType = AM_ENERGY, .wRange = 17, .reload = 2.4f, .key = KEY_X, .cat = CAT_COMBAT, .portH = 1.0f},
    [U_MISTER]   = {.name = "Mister", .desc = "Sprays lumen to dissolve gloam and leave a glowing barrier. High ground adds range.", .size = 2, .hp = 40, .cost = 30, .movable = true, .ammoMax = 10, .ammoType = AM_LUMEN, .wRange = 7.5f, .reload = 0.35f, .key = KEY_C, .cat = CAT_COMBAT, .portH = 1.0f},
    [U_SKEET]    = {.name = "Skeet", .desc = "Anti-air. Shoots spores out of the sky.", .size = 1, .hp = 30, .cost = 20, .movable = true, .ammoMax = 4, .ammoType = AM_ENERGY, .wRange = 16, .reload = 0.6f, .key = KEY_V, .cat = CAT_COMBAT, .portH = 1.6f},
    [U_BULWARK]  = {.name = "Bulwark", .desc = "Field generator. Pushes gloam out of its radius.", .size = 2, .hp = 60, .cost = 50, .movable = true, .ammoMax = 12, .ammoType = AM_ENERGY, .wRange = 6, .key = KEY_B, .cat = CAT_COMBAT, .portH = 1.1f},
    [U_SHAPER]   = {.name = "Shaper", .desc = "Terraformer. Raises or lowers cells you mark with T.", .size = 2, .hp = 40, .cost = 40, .movable = true, .ammoMax = 10, .ammoType = AM_ENERGY, .wRange = 9, .reload = 0.9f, .key = KEY_N, .cat = CAT_SPECIAL, .portH = 1.3f},
    [U_SEVERER]  = {.name = "Severer", .desc = "Build within 6 cells of a vent, spire or hive to destroy it.", .size = 2, .hp = 60, .cost = 120, .wRange = 6.5f, .key = KEY_F, .cat = CAT_SPECIAL, .portH = 1.5f},
    [U_COLOSSUS] = {.name = "Colossus", .desc = "Siege cannon with huge range and blast. Costs ore.", .size = 3, .hp = 120, .cost = 200, .oreCost = 40, .ammoMax = 20, .ammoType = AM_ENERGY, .wRange = 50, .reload = 8, .key = KEY_G, .cat = CAT_SPECIAL, .portH = 1.6f},
    [U_AERIE]    = {.name = "Aerie", .desc = "Hawk bomber pad. Select it, then right-click a strike target.", .size = 3, .hp = 80, .cost = 60, .ammoMax = 25, .ammoType = AM_ENERGY, .key = KEY_H, .cat = CAT_SPECIAL, .portH = 0.9f},
    [U_UPLINK]   = {.name = "Uplink", .desc = "Charges an orbital lance you can drop anywhere. Costs ore.", .size = 3, .hp = 100, .cost = 250, .oreCost = 50, .ammoMax = 120, .ammoType = AM_ENERGY, .key = KEY_J, .cat = CAT_SPECIAL, .portH = 1.9f},
    [U_BEACON]   = {.name = "Beacon", .desc = "Ancient light. Connect it and send energy to kindle it.", .size = 2, .hp = 9999, .cost = 40, .cat = CAT_NEUTRAL, .portH = 2.8f},
    [U_CACHE]    = {.name = "Cache", .desc = "Supply pod. Reach it with the network to collect it.", .size = 1, .hp = 9999, .cat = CAT_NEUTRAL, .portH = 0.6f},
};

#define PACKET_RATE 14.0f
#define PACKET_SPEED 9.0f

float UnitSize(const Unit *u) { return (float)UDEF[u->type].size; }

Vector2 UnitCenter(const Unit *u) {
    if (u->state != US_IDLE) return (Vector2){u->fx, u->fy};
    float s = UDEF[u->type].size * 0.5f;
    return (Vector2){u->x + s, u->y + s};
}

float UnitLevelY(const Unit *u) { return u->lvl * HU; }

Vector3 UnitWorld(const Unit *u) {
    Vector2 c = UnitCenter(u);
    float y = u->lvl * HU;
    if (u->state != US_IDLE) y = TerrainY(c.x, c.y) + u->alt;
    return (Vector3){c.x, y, c.y};
}

Vector3 UnitPort(const Unit *u) {
    Vector3 p = UnitWorld(u);
    p.y += UDEF[u->type].portH;
    return p;
}

static void Occupy(int x, int y, int sz, int val) {
    for (int yy = y; yy < y + sz; yy++)
        for (int xx = x; xx < x + sz; xx++)
            if (InMap(xx, yy)) G.occ[Idx(xx, yy)] = (int16_t)val;
}

int UnitCreate(int type, int x, int y, bool complete) {
    int slot = -1;
    for (int i = 0; i < MAX_UNITS; i++) if (!G.units[i].alive) { slot = i; break; }
    if (slot < 0) return -1;
    Unit *u = &G.units[slot];
    memset(u, 0, sizeof(*u));
    const UnitDef *d = &UDEF[type];
    u->type = (uint8_t)type;
    u->alive = 1;
    u->x = (int16_t)x; u->y = (int16_t)y;
    u->lvl = InMap(x, y) ? G.hgt[Idx(x, y)] : 0;
    u->hp = d->hp;
    u->enabled = 1;
    u->parent = -1;
    u->hawk = -1;
    u->ftx = u->fty = -1;
    u->hurtT = 99;
    u->complete = complete ? 1 : 0;
    if (complete) u->built = d->cost;
    u->yaw = 0;
    u->anim = (float)(slot % 17) * 0.37f;
    Occupy(x, y, d->size, slot);
    if (slot + 1 > G.unitHi) G.unitHi = slot + 1;
    G.netDirty = true;
    return slot;
}

static void CompleteUnit(int i) {
    Unit *u = &G.units[i];
    u->complete = 1;
    u->built = UDEF[u->type].cost;
    if (u->type == U_BEACON) {
        u->darkT = 0;
        Notify("Beacon kindled");
        Sfx(SFX_KINDLE, UnitWorld(u), 1.0f);
        FxRing(UnitWorld(u), (Color){255, 230, 160, 255}, 6, 1.2f);
    } else {
        G.built++;
        Sfx(SFX_COMPLETE, UnitWorld(u), 0.6f);
    }
    if (UDEF[u->type].node) G.netDirty = true;
}

void UnitKill(int i, bool explode) {
    Unit *u = &G.units[i];
    if (!u->alive) return;
    const UnitDef *d = &UDEF[u->type];
    Vector3 w = UnitWorld(u);
    if (explode) {
        FxExplosion(w, d->size * 0.6f + 0.4f);
        Sfx(SFX_DESTROY, w, 0.9f);
        if (u->type != U_BEACON && u->type != U_CACHE) G.lost++;
    }
    if (u->state == US_IDLE) Occupy(u->x, u->y, d->size, -1);
    else {
        for (int yy = u->dy; yy < u->dy + d->size; yy++)
            for (int xx = u->dx; xx < u->dx + d->size; xx++)
                if (InMap(xx, yy) && G.occ[Idx(xx, yy)] == i) G.occ[Idx(xx, yy)] = -1;
    }
    if (u->hawk >= 0 && u->hawk < MAX_HAWKS) G.hawks[u->hawk].alive = 0;
    u->alive = 0;
    u->sel = 0;
    G.netDirty = true;
    if (i == G.lantern && G.status == 0) {
        G.status = 2;
        G.statusT = 0;
    }
}

bool CanPlace(int type, int x, int y, int ignore, const char **why) {
    const UnitDef *d = &UDEF[type];
    int sz = d->size;
    const char *dummy;
    if (!why) why = &dummy;
    if (x < 1 || y < 1 || x + sz > G.w - 1 || y + sz > G.h - 1) { *why = "Out of bounds"; return false; }
    int lvl = G.hgt[Idx(x, y)];
    int oreCells = 0;
    for (int yy = y; yy < y + sz; yy++)
        for (int xx = x; xx < x + sz; xx++) {
            int i = Idx(xx, yy);
            if (G.hgt[i] != lvl) { *why = "Ground must be flat"; return false; }
            if (G.occ[i] != -1 && G.occ[i] != ignore) { *why = "Space is occupied"; return false; }
            if (G.fl[i] > WET_EPS) { *why = "Can't build on gloam"; return false; }
            if (G.ore[i]) oreCells++;
        }
    if (type == U_DRILL && oreCells < 2) { *why = "Drills need an ore field"; return false; }
    if (type == U_SEVERER) {
        bool near = false;
        for (int e = 0; e < G.enemyCount; e++) {
            Enemy *en = &G.enemies[e];
            if (!en->alive || en->sealed) continue;
            float dx = (en->x + 1.0f) - (x + 1.0f), dy = (en->y + 1.0f) - (y + 1.0f);
            if (dx * dx + dy * dy <= 6.0f * 6.0f) { near = true; break; }
        }
        if (!near) { *why = "Must be within 6 cells of an enemy structure"; return false; }
    }
    return true;
}

int CountUnits(int type, bool completeOnly) {
    int n = 0;
    for (int i = 0; i < G.unitHi; i++) {
        Unit *u = &G.units[i];
        if (u->alive && u->type == type && (!completeOnly || u->complete)) n++;
    }
    return n;
}

void RebuildNetwork(void) {
    G.netDirty = false;
    for (int i = 0; i < G.unitHi; i++) {
        Unit *u = &G.units[i];
        u->nbrCount = 0; u->connected = 0; u->parent = -1; u->depth = 0;
    }
    for (int i = 0; i < G.unitHi; i++) {
        Unit *a = &G.units[i];
        if (!a->alive || a->state != US_IDLE || !UDEF[a->type].node) continue;
        const UnitDef *da = &UDEF[a->type];
        Vector2 ca = UnitCenter(a);
        for (int j = i + 1; j < G.unitHi; j++) {
            Unit *b = &G.units[j];
            if (!b->alive || b->state != US_IDLE || !UDEF[b->type].node) continue;
            const UnitDef *db = &UDEF[b->type];
            float R = fminf(da->range, db->range);
            if (a->type == U_MAST && b->type == U_MAST) R = 30;
            Vector2 cb = UnitCenter(b);
            float dx = ca.x - cb.x, dy = ca.y - cb.y;
            if (dx * dx + dy * dy > R * R) continue;
            if (a->nbrCount < MAX_NBR && b->nbrCount < MAX_NBR) {
                a->nbr[a->nbrCount++] = (int16_t)j;
                b->nbr[b->nbrCount++] = (int16_t)i;
            }
        }
    }
    int L = G.lantern;
    bool root = L >= 0 && G.units[L].alive && G.units[L].state == US_IDLE;
    if (root) {
        static int16_t q[MAX_UNITS];
        int qh = 0, qt = 0;
        q[qt++] = (int16_t)L;
        G.units[L].connected = 1;
        while (qh < qt) {
            int ui = q[qh++];
            Unit *u = &G.units[ui];
            if (ui != L && !u->complete) continue;
            for (int k = 0; k < u->nbrCount; k++) {
                int vi = u->nbr[k];
                Unit *v = &G.units[vi];
                if (v->connected) continue;
                v->connected = 1;
                v->parent = (int16_t)ui;
                v->depth = u->depth + 1;
                q[qt++] = (int16_t)vi;
            }
        }
    }
    /* every non-relay structure hooks onto exactly one relay: the nearest live one, else the nearest one */
    for (int i = 0; i < G.unitHi; i++) {
        Unit *a = &G.units[i];
        if (!a->alive || a->state != US_IDLE || UDEF[a->type].node) continue;
        Vector2 ca = UnitCenter(a);
        float extra = UDEF[a->type].size * 0.35f;
        int best = -1, any = -1; float bd = 1e9f, ad = 1e9f;
        for (int j = 0; j < G.unitHi; j++) {
            Unit *b = &G.units[j];
            if (!b->alive || b->state != US_IDLE || !UDEF[b->type].node) continue;
            Vector2 cb = UnitCenter(b);
            float R = UDEF[b->type].range + extra;
            float d2 = (ca.x - cb.x) * (ca.x - cb.x) + (ca.y - cb.y) * (ca.y - cb.y);
            if (d2 > R * R) continue;
            bool live = b->connected && (b->complete || j == L);
            if (live && d2 < bd) { bd = d2; best = j; }
            if (d2 < ad) { ad = d2; any = j; }
        }
        int pick = best >= 0 ? best : any;
        if (pick < 0) continue;
        a->nbr[0] = (int16_t)pick;
        a->nbrCount = 1;
        if (best >= 0) {
            a->connected = 1;
            a->parent = (int16_t)pick;
            a->depth = G.units[pick].depth + 1;
        }
    }
}

static bool DispatchOne(void) {
    int L = G.lantern;
    int n = G.unitHi;
    if (n <= 0) return false;
    for (int k = 0; k < n; k++) {
        int i = (G.rr + k) % n;
        Unit *u = &G.units[i];
        if (!u->alive || !u->connected || u->state != US_IDLE || i == L || !u->enabled) continue;
        const UnitDef *d = &UDEF[u->type];
        int pt = -1; float amt = 0;
        if (!u->complete) {
            if (u->type == U_CACHE) continue;
            float need = d->cost - u->built - u->buildIn;
            if (need > 0.01f) { pt = P_BUILD; amt = fminf(2.0f, need); }
        } else if (d->ammoType != AM_NONE) {
            float need = d->ammoMax - u->ammo - u->ammoIn;
            if (need >= 0.99f) { pt = d->ammoType == AM_LUMEN ? P_LUMEN : P_AMMO; amt = fminf(2.0f, need); }
        }
        if (pt < 0) continue;
        if (pt == P_LUMEN) { if (G.lumen < amt) continue; }
        else if (G.energy < amt) continue;
        int16_t path[MAX_PATH]; int len = 0; int c = i;
        while (c >= 0 && len < MAX_PATH) { path[len++] = (int16_t)c; if (c == L) break; c = G.units[c].parent; }
        if (len < 2 || path[len - 1] != L) continue;
        int slot = -1;
        for (int p = 0; p < MAX_PACKETS; p++) if (!G.packets[p].alive) { slot = p; break; }
        if (slot < 0) return false;
        Packet *pk = &G.packets[slot];
        pk->alive = 1; pk->type = (uint8_t)pt; pk->target = (int16_t)i; pk->amt = amt;
        pk->plen = (uint8_t)len; pk->seg = 0; pk->t = 0;
        for (int s = 0; s < len; s++) pk->path[s] = path[len - 1 - s];
        if (pt == P_LUMEN) G.lumen -= amt;
        else { G.energy -= amt; G.eOutAcc += amt; }
        if (pt == P_BUILD) u->buildIn += amt; else u->ammoIn += amt;
        G.rr = (i + 1) % n;
        return true;
    }
    return false;
}

static void LosePacket(Packet *pk) {
    Unit *t = &G.units[pk->target];
    if (t->alive) {
        if (pk->type == P_BUILD) t->buildIn = fmaxf(0, t->buildIn - pk->amt);
        else t->ammoIn = fmaxf(0, t->ammoIn - pk->amt);
    }
    pk->alive = 0;
}

void UpdatePackets(float dt) {
    for (int p = 0; p < MAX_PACKETS; p++) {
        Packet *pk = &G.packets[p];
        if (!pk->alive) continue;
        Unit *a = &G.units[pk->path[pk->seg]];
        Unit *b = &G.units[pk->path[pk->seg + 1]];
        if (!a->alive || !b->alive || a->state != US_IDLE || b->state != US_IDLE) { LosePacket(pk); continue; }
        Vector3 pa = UnitPort(a), pb = UnitPort(b);
        float len = Vector3Distance(pa, pb);
        if (len < 0.01f) len = 0.01f;
        pk->t += PACKET_SPEED * dt / len;
        while (pk->t >= 1.0f && pk->alive) {
            pk->t -= 1.0f;
            pk->seg++;
            if (pk->seg >= pk->plen - 1) {
                Unit *u = &G.units[pk->target];
                if (u->alive) {
                    if (pk->type == P_BUILD) {
                        u->buildIn = fmaxf(0, u->buildIn - pk->amt);
                        u->built += pk->amt;
                        if (!u->complete && u->built >= UDEF[u->type].cost - 0.001f) CompleteUnit(pk->target);
                    } else {
                        u->ammoIn = fmaxf(0, u->ammoIn - pk->amt);
                        u->ammo = fminf(UDEF[u->type].ammoMax, u->ammo + pk->amt);
                    }
                }
                pk->alive = 0;
                break;
            }
            Unit *na = &G.units[pk->path[pk->seg]], *nb = &G.units[pk->path[pk->seg + 1]];
            if (!na->alive || !nb->alive) { LosePacket(pk); break; }
            float nl = Vector3Distance(UnitPort(na), UnitPort(nb));
            pk->t = pk->t * len / fmaxf(nl, 0.01f);
            len = nl;
        }
    }
}

/* ---------- targeting helpers ---------- */

#define HB_CAP 6

float HeightBonus(int type) {
    switch (type) {
    case U_LANCER: return 0.8f;
    case U_LOBBER: return 0.6f;
    case U_MISTER: return 0.6f;
    case U_COLOSSUS: return 0.5f;
    default: return 0;
    }
}

static float RangeTo(float base, float hb, int ownLvl, int tgtLvl) {
    int drop = ownLvl - tgtLvl;
    if (drop < 0) drop = 0;
    if (drop > HB_CAP) drop = HB_CAP;
    return base + hb * drop;
}

static int s_tLvl;
static float s_tHb;

static bool FindFluidTarget(float cx, float cy, float range, float minRange, int maxLvl, int mode, int *ox, int *oy) {
    float maxR = range + s_tHb * HB_CAP;
    int r = (int)ceilf(maxR);
    int bx = -1, by = -1; float best = -1e9f;
    int icx = (int)floorf(cx), icy = (int)floorf(cy);
    int step = range > 30 ? 2 : 1;
    for (int dy = -r; dy <= r; dy += step)
        for (int dx = -r; dx <= r; dx += step) {
            float d2 = (float)(dx * dx + dy * dy);
            if (d2 > maxR * maxR || d2 < minRange * minRange) continue;
            int x = icx + dx, y = icy + dy;
            if (!InMap(x, y)) continue;
            int i = Idx(x, y);
            float d = G.fl[i];
            if (d <= 0.05f) continue;
            if (G.hgt[i] > maxLvl) continue;
            float allow = RangeTo(range, s_tHb, s_tLvl, G.hgt[i]);
            if (d2 > allow * allow) continue;
            float dist = sqrtf(d2);
            float score;
            if (mode == 0) score = -dist + fminf(d, 3.0f) * 0.8f;
            else score = d * 2.0f - dist * 0.04f;
            if (score > best) { best = score; bx = x; by = y; }
        }
    if (bx < 0) return false;
    *ox = bx; *oy = by;
    return true;
}

static float AngleLerp(float a, float b, float t) {
    float d = fmodf(b - a + PI * 3, PI * 2) - PI;
    return a + d * Clampf(t, 0, 1);
}

static void AimAt(Unit *u, Vector3 from, Vector3 to, float dt) {
    float yaw = atan2f(to.x - from.x, to.z - from.z);
    u->yaw = AngleLerp(u->yaw, yaw, dt * 14);
    float hd = sqrtf((to.x - from.x) * (to.x - from.x) + (to.z - from.z) * (to.z - from.z));
    u->pitch = atan2f(to.y - from.y, hd);
    u->aimX = to.x; u->aimY = to.y; u->aimZ = to.z;
}

static Vector3 CellSurface(int x, int y) {
    float d = G.fl[Idx(x, y)];
    return (Vector3){x + 0.5f, (G.hgt[Idx(x, y)] + fmaxf(d, 0)) * HU, y + 0.5f};
}

static int SpawnShell(int type, Vector3 a, Vector3 b, float dur, float arc, float radius, float dmg) {
    for (int s = 0; s < MAX_SHELLS; s++) {
        Shell *sh = &G.shells[s];
        if (sh->alive) continue;
        sh->alive = 1; sh->type = (uint8_t)type;
        sh->a = a; sh->b = b; sh->p = a; sh->t = 0; sh->dur = dur; sh->arc = arc;
        sh->radius = radius; sh->dmg = dmg;
        return s;
    }
    return -1;
}

static void UpdateShells(float dt) {
    for (int s = 0; s < MAX_SHELLS; s++) {
        Shell *sh = &G.shells[s];
        if (!sh->alive) continue;
        sh->t += dt / sh->dur;
        float t = fminf(sh->t, 1.0f);
        Vector3 p = Vector3Lerp(sh->a, sh->b, t);
        p.y += sh->arc * 4 * t * (1 - t);
        sh->p = p;
        if (sh->type == SH_ORBITAL) {
            if (sh->t >= 1.0f) {
                SplashGloam(sh->b.x, sh->b.z, sh->radius, sh->dmg);
                KillCrawlersRadius(sh->b.x, sh->b.z, sh->radius);
                KillSporesRadius(sh->b, sh->radius + 4);
                DamageEnemyRadius(sh->b.x, sh->b.z, 5, 600, false);
                FxExplosion(sh->b, 4.0f);
                FxRing(sh->b, (Color){255, 240, 200, 255}, sh->radius * 1.4f, 1.4f);
                FxShake(1.2f);
                Sfx(SFX_ORBITAL, sh->b, 1.0f);
                sh->alive = 0;
            }
            continue;
        }
        if (sh->t >= 1.0f) {
            SplashGloam(sh->b.x, sh->b.z, sh->radius, sh->dmg);
            KillCrawlersRadius(sh->b.x, sh->b.z, sh->radius * 0.8f);
            float sc = sh->type == SH_COLOSSUS ? 2.2f : (sh->type == SH_BOMB ? 0.8f : 1.0f);
            FxExplosion(sh->b, sc);
            if (sh->type == SH_COLOSSUS) { FxShake(0.5f); Sfx(SFX_IMPACT, sh->b, 1.0f); }
            else Sfx(sh->type == SH_BOMB ? SFX_BOMB : SFX_IMPACT, sh->b, 0.55f);
            sh->alive = 0;
        }
    }
}

/* ---------- hawks ---------- */

static void UpdateHawks(float dt) {
    for (int h = 0; h < MAX_HAWKS; h++) {
        Hawk *k = &G.hawks[h];
        if (!k->alive) continue;
        Unit *a = &G.units[k->aerie];
        if (!a->alive) { k->alive = 0; continue; }
        Vector2 home = UnitCenter(a);
        float cruise = 7.5f;
        switch (k->state) {
        case HK_DOCKED:
            k->x = home.x; k->y = home.y; k->alt = 0.35f;
            if (a->ftx >= 0 && a->complete && a->enabled && a->ammo >= UDEF[U_AERIE].ammoMax - 0.01f) {
                a->ammo = 0;
                k->state = HK_OUT; k->tx = a->ftx + 0.5f; k->ty = a->fty + 0.5f;
                k->bombs = 6;
                Sfx(SFX_ENGINE, UnitWorld(a), 0.5f);
            }
            break;
        case HK_OUT:
        case HK_BACK: {
            float tx = k->state == HK_OUT ? k->tx : home.x, ty = k->state == HK_OUT ? k->ty : home.y;
            float dx = tx - k->x, dy = ty - k->y;
            float dist = sqrtf(dx * dx + dy * dy);
            float want = atan2f(dx, dy);
            k->yaw = AngleLerp(k->yaw, want, dt * 3.5f);
            float sp = 9.0f;
            k->x += sinf(k->yaw) * sp * dt;
            k->y += cosf(k->yaw) * sp * dt;
            float targetAlt = cruise;
            if (k->state == HK_BACK && dist < 4) targetAlt = 0.35f + dist * 1.6f;
            k->alt += (targetAlt - k->alt) * Clampf(dt * 2.5f, 0, 1);
            if (k->state == HK_OUT && dist < 2.5f) { k->state = HK_BOMB; k->bombT = 0; }
            if (k->state == HK_BACK && dist < 0.6f) {
                k->state = HK_DOCKED;
                float sum = 0;
                for (int yy = (int)k->ty - 4; yy <= (int)k->ty + 4; yy++)
                    for (int xx = (int)k->tx - 4; xx <= (int)k->tx + 4; xx++)
                        if (InMap(xx, yy) && G.fl[Idx(xx, yy)] > 0) sum += G.fl[Idx(xx, yy)];
                if (sum < 1.0f) { a->ftx = -1; a->fty = -1; }
            }
        } break;
        case HK_BOMB:
            k->x += sinf(k->yaw) * 8.0f * dt;
            k->y += cosf(k->yaw) * 8.0f * dt;
            k->bombT -= dt;
            if (k->bombT <= 0 && k->bombs > 0) {
                k->bombs--;
                k->bombT = 0.14f;
                float gx = k->x, gy = k->y;
                Vector3 from = {gx, TerrainY(gx, gy) + k->alt, gy};
                int ix = (int)gx, iy = (int)gy;
                Vector3 to = InMap(ix, iy) ? CellSurface(ix, iy) : (Vector3){gx, 0, gy};
                SpawnShell(SH_BOMB, from, to, 0.55f, 0.0f, 2.3f, 5.0f);
            }
            if (k->bombs <= 0) k->state = HK_BACK;
            break;
        }
    }
}

/* ---------- orders ---------- */

bool UnitOrderMove(int i, int x, int y) {
    Unit *u = &G.units[i];
    if (!u->alive || !UDEF[u->type].movable || u->state != US_IDLE) return false;
    if (!CanPlace(u->type, x, y, i, NULL)) return false;
    int sz = UDEF[u->type].size;
    Vector2 c = UnitCenter(u);
    Occupy(u->x, u->y, sz, -1);
    Occupy(x, y, sz, i);
    u->fx = c.x; u->fy = c.y; u->alt = 0;
    u->dx = (int16_t)x; u->dy = (int16_t)y;
    u->state = US_LIFT;
    u->workT = 0;
    G.netDirty = true;
    return true;
}

bool LanternOrderMove(int x, int y) {
    int i = G.lantern;
    Unit *u = &G.units[i];
    if (!u->alive || u->state != US_IDLE) return false;
    if (!CanPlace(U_LANTERN, x, y, i, NULL)) return false;
    Vector2 c = UnitCenter(u);
    Occupy(u->x, u->y, 5, -1);
    Occupy(x, y, 5, i);
    u->fx = c.x; u->fy = c.y; u->alt = 0;
    u->dx = (int16_t)x; u->dy = (int16_t)y;
    u->state = US_LIFT;
    u->workT = 0;
    G.netDirty = true;
    Sfx(SFX_ENGINE, UnitWorld(u), 1.0f);
    return true;
}

void UplinkFire(int i, int x, int y) {
    Unit *u = &G.units[i];
    if (!u->alive || u->type != U_UPLINK || !u->complete || u->ammo < UDEF[U_UPLINK].ammoMax - 0.01f) return;
    u->ammo = 0;
    Vector3 to = {x + 0.5f, G.hgt[Idx(x, y)] * HU, y + 0.5f};
    Vector3 from = {to.x, to.y + 60, to.z};
    SpawnShell(SH_ORBITAL, from, to, 1.3f, 0, 9.0f, 45.0f);
    FxBeam((Vector3){to.x, to.y + 120, to.z}, to, (Color){255, 230, 170, 255}, 1.6f, 1.6f);
    Notify("Orbital lance inbound");
    Sfx(SFX_ORBITAL, to, 0.6f);
}

void SetForceTarget(int i, int x, int y) {
    Unit *u = &G.units[i];
    u->ftx = (int16_t)x; u->fty = (int16_t)y;
}

void DamageUnitsRadius(float cx, float cy, float r, float dmg) {
    for (int i = 0; i < G.unitHi; i++) {
        Unit *u = &G.units[i];
        if (!u->alive || u->state != US_IDLE || UDEF[u->type].cat == CAT_NEUTRAL) continue;
        Vector2 c = UnitCenter(u);
        float rr = r + UDEF[u->type].size * 0.5f;
        float dx = c.x - cx, dy = c.y - cy;
        if (dx * dx + dy * dy > rr * rr) continue;
        if (!g_god) u->hp -= dmg;
        u->hurtT = 0;
        if (u->hp <= 0) UnitKill(i, true);
    }
}

/* ---------- bulwark offsets ---------- */
typedef struct { int8_t dx, dy; float d; } Off;
static Off s_bulOff[256];
static int s_bulN;
static int OffCmp(const void *a, const void *b) {
    float da = ((const Off *)a)->d, db = ((const Off *)b)->d;
    return da < db ? 1 : (da > db ? -1 : 0);
}
static void InitBulwarkOffsets(void) {
    if (s_bulN) return;
    int r = 6;
    for (int dy = -r; dy <= r; dy++)
        for (int dx = -r; dx <= r; dx++) {
            float d = sqrtf((float)(dx * dx + dy * dy));
            if (d <= r + 0.01f && s_bulN < 256) s_bulOff[s_bulN++] = (Off){(int8_t)dx, (int8_t)dy, d};
        }
    qsort(s_bulOff, s_bulN, sizeof(Off), OffCmp);
}

/* ---------- main unit update ---------- */

static void UpdateFlight(int i, Unit *u, float dt) {
    bool lantern = u->type == U_LANTERN;
    float liftT = lantern ? 2.5f : 0.8f;
    float cruise = lantern ? 4.0f : 2.6f;
    float speed = lantern ? 2.6f : 4.5f;
    int sz = UDEF[u->type].size;
    float tx = u->dx + sz * 0.5f, ty = u->dy + sz * 0.5f;
    u->workT += dt;
    if (u->state == US_LIFT) {
        u->alt = cruise * Smooth01(0, 1, u->workT / liftT);
        if (u->workT >= liftT) { u->state = US_FLY; u->workT = 0; }
    } else if (u->state == US_FLY) {
        float dx = tx - u->fx, dy = ty - u->fy;
        float d = sqrtf(dx * dx + dy * dy);
        if (d < speed * dt || d < 0.02f) { u->fx = tx; u->fy = ty; u->state = US_LAND; u->workT = 0; u->charge = u->alt; }
        else { u->fx += dx / d * speed * dt; u->fy += dy / d * speed * dt; }
        if (lantern && fmodf(u->workT, 0.6f) < dt) FxSmoke((Vector3){u->fx, TerrainY(u->fx, u->fy) + u->alt - 0.4f, u->fy}, 2);
    } else if (u->state == US_LAND) {
        u->alt = u->charge * (1.0f - Smooth01(0, 1, u->workT / liftT));
        if (u->workT >= liftT) {
            u->state = US_IDLE; u->alt = 0;
            u->x = u->dx; u->y = u->dy;
            u->lvl = G.hgt[Idx(u->x, u->y)];
            G.netDirty = true;
            FxRing(UnitWorld(u), (Color){150, 220, 255, 255}, sz * 0.9f, 0.6f);
        }
    }
    (void)i;
}

void UpdateUnits(float dt) {
    if (G.netDirty) RebuildNetwork();
    InitBulwarkOffsets();

    int accum = 0, forges = 0;
    float produced = 0;
    for (int i = 0; i < G.unitHi; i++) {
        Unit *u = &G.units[i];
        if (!u->alive || !u->complete) continue;
        if (u->type == U_ACCUM) accum++;
        if (u->type == U_FORGE) forges++;
    }
    G.energyMax = 60 + accum * 80.0f;
    G.oreMax = 200;
    G.lumenMax = 150 + forges * 50.0f;

    Unit *L = &G.units[G.lantern];
    if (L->alive) produced += (L->state == US_IDLE ? 2.0f : 1.0f) * dt;

    for (int i = 0; i < G.unitHi; i++) {
        Unit *u = &G.units[i];
        if (!u->alive || !u->complete || u->state != US_IDLE) continue;
        if (u->type == U_DYNAMO && u->connected && u->enabled) produced += 0.8f * dt;
        else if (u->type == U_DRILL && u->connected && u->enabled) {
            int oc = 0;
            for (int yy = u->y; yy < u->y + 2; yy++)
                for (int xx = u->x; xx < u->x + 2; xx++) oc += G.ore[Idx(xx, yy)] ? 1 : 0;
            G.ore_ = fminf(G.oreMax, G.ore_ + 0.3f * oc * dt);
        } else if (u->type == U_FORGE && u->connected && u->enabled) {
            float r = 1.0f * dt;
            if (G.ore_ >= r && G.lumen < G.lumenMax && G.energy >= 0.4f * dt) {
                G.ore_ -= r;
                G.lumen = fminf(G.lumenMax, G.lumen + 2.0f * r);
                G.energy -= 0.4f * dt;
                G.eOutAcc += 0.4f * dt;
                u->charge = fminf(1, u->charge + dt * 2);
            } else u->charge = fmaxf(0, u->charge - dt);
        }
    }
    G.energy = fminf(G.energyMax, G.energy + produced);
    G.eInAcc += produced;
    G.rateT += dt;
    if (G.rateT >= 1.0f) {
        G.eIn = G.eIn * 0.5f + (G.eInAcc / G.rateT) * 0.5f;
        G.eOut = G.eOut * 0.5f + (G.eOutAcc / G.rateT) * 0.5f;
        G.eInAcc = G.eOutAcc = 0; G.rateT = 0;
    }
    if (g_devMode && g_instant) { G.energy = G.energyMax; G.ore_ = G.oreMax; G.lumen = G.lumenMax; }

    if (L->alive && L->state == US_IDLE) {
        G.packetAcc += PACKET_RATE * dt;
        if (G.packetAcc > 4) G.packetAcc = 4;
        while (G.packetAcc >= 1.0f) {
            if (!DispatchOne()) { G.packetAcc = fminf(G.packetAcc, 1.0f); break; }
            G.packetAcc -= 1.0f;
        }
    }

    for (int i = 0; i < G.unitHi; i++) {
        Unit *u = &G.units[i];
        if (!u->alive) continue;
        const UnitDef *d = &UDEF[u->type];
        u->anim += dt;
        u->hurtT += dt;
        u->fireT += dt;
        u->recoil = fmaxf(0, u->recoil - dt * 4);

        if (u->state != US_IDLE) { UpdateFlight(i, u, dt); continue; }

        /* gloam damage */
        float m = MaxGloamOver(u->x, u->y, d->size);
        if (u->type == U_BEACON) {
            if (u->complete && m > 0.12f) {
                u->darkT += dt;
                if (u->darkT > 4.0f) { u->complete = 0; u->built = 0; u->darkT = 0; Notify("A beacon went dark!"); Sfx(SFX_ALERT, UnitWorld(u), 0.8f); }
            } else u->darkT = 0;
            continue;
        }
        if (u->type == U_CACHE) {
            if (u->connected) {
                const char *what = u->kind == CACHE_ORE ? "ore" : (u->kind == CACHE_LUMEN ? "lumen" : "energy");
                if (u->kind == CACHE_ORE) G.ore_ = fminf(G.oreMax + u->value, G.ore_ + u->value);
                else if (u->kind == CACHE_LUMEN) G.lumen = fminf(G.lumenMax + u->value, G.lumen + u->value);
                else G.energy = fminf(G.energyMax + u->value, G.energy + u->value);
                Notify("Cache recovered: +%d %s", (int)u->value, what);
                Sfx(SFX_COLLECT, UnitWorld(u), 0.8f);
                FxRing(UnitWorld(u), (Color){255, 220, 120, 255}, 2.5f, 0.8f);
                u->kind = 99;
                UnitKill(i, false);
            }
            continue;
        }
        if (m > WET_EPS) {
            if (!g_god) u->hp -= (6.0f * m + 2.5f) * dt * (u->complete ? 1.0f : 1.5f);
            u->hurtT = 0;
            if (u->hp <= 0) { UnitKill(i, true); continue; }
        } else if (u->hurtT > 3.0f && u->hp < d->hp) {
            u->hp = fminf(d->hp, u->hp + d->hp * 0.03f * dt);
        }

        if (!u->complete || !u->enabled) continue;

        Vector2 c = UnitCenter(u);
        Vector3 w = UnitWorld(u);
        Vector3 muzzle = {w.x, w.y + 1.0f, w.z};
        u->reload -= dt;
        s_tLvl = u->lvl;
        s_tHb = HeightBonus(u->type);

        switch (u->type) {
        case U_LANCER: {
            if (u->reload > 0 || u->ammo < 0.4f) break;
            int best = -1; float bd = 1e9f;
            for (int k = 0; k < MAX_CRAWLERS; k++) {
                Crawler *cr = &G.crawlers[k];
                if (!cr->alive) continue;
                int cxl = (int)cr->x, cyl = (int)cr->y;
                if (!InMap(cxl, cyl) || G.hgt[Idx(cxl, cyl)] > u->lvl) continue;
                float allow = RangeTo(d->wRange, s_tHb, u->lvl, G.hgt[Idx(cxl, cyl)]);
                float dx = cr->x - c.x, dy = cr->y - c.y, dd = dx * dx + dy * dy;
                if (dd <= allow * allow && dd < bd) { bd = dd; best = k; }
            }
            Vector3 tgt;
            if (best >= 0) {
                Crawler *cr = &G.crawlers[best];
                tgt = (Vector3){cr->x, TerrainY(cr->x, cr->y) + 0.3f, cr->y};
                cr->hp -= 3;
            } else {
                int tx, ty;
                if (!FindFluidTarget(c.x, c.y, d->wRange, 0, u->lvl, 0, &tx, &ty)) break;
                tgt = CellSurface(tx, ty);
                RemoveGloam(tx, ty, 1.6f);
                RemoveGloam(tx + 1, ty, 0.4f); RemoveGloam(tx - 1, ty, 0.4f);
                RemoveGloam(tx, ty + 1, 0.4f); RemoveGloam(tx, ty - 1, 0.4f);
            }
            AimAt(u, muzzle, tgt, 1.0f);
            Vector3 dir = Vector3Normalize(Vector3Subtract(tgt, muzzle));
            Vector3 mz = Vector3Add(muzzle, Vector3Scale(dir, 0.75f));
            mz.y += 0.08f;
            FxBeam(mz, tgt, (Color){120, 230, 255, 255}, 0.16f, 0.14f);
            FxBurst(tgt, (Color){170, 120, 255, 255}, 3, 1.5f, 0.25f, 0.35f);
            u->ammo -= 0.4f; u->reload = d->reload; u->fireT = 0; u->recoil = 1;
            Sfx(SFX_LANCER, w, 0.22f);
        } break;
        case U_LOBBER: {
            if (u->reload > 0 || u->ammo < 1.5f) break;
            int tx, ty;
            if (!FindFluidTarget(c.x, c.y, d->wRange, 3, 99, 1, &tx, &ty)) break;
            Vector3 tgt = CellSurface(tx, ty);
            AimAt(u, muzzle, tgt, 1.0f);
            u->pitch = 0.9f;
            float dist = Vector3Distance(muzzle, tgt);
            Vector3 dir = {sinf(u->yaw), 0, cosf(u->yaw)};
            Vector3 mz = {muzzle.x + dir.x * 0.5f, muzzle.y + 0.35f, muzzle.z + dir.z * 0.5f};
            SpawnShell(SH_LOBBER, mz, tgt, 0.8f + dist * 0.055f, 2.5f + dist * 0.25f, 2.6f, 4.6f);
            FxBurst(mz, (Color){255, 200, 120, 255}, 6, 2.0f, 0.3f, 0.3f);
            u->ammo -= 1.5f; u->reload = d->reload; u->fireT = 0; u->recoil = 1;
            Sfx(SFX_LOBBER, w, 0.5f);
        } break;
        case U_MISTER: {
            if (u->reload > 0 || u->ammo < 1.0f) break;
            int tx, ty;
            if (!FindFluidTarget(c.x, c.y, d->wRange, 0, u->lvl + 2, 0, &tx, &ty)) break;
            Vector3 tgt = CellSurface(tx, ty);
            AimAt(u, muzzle, tgt, 1.0f);
            AddLumen(tx, ty, 1.4f);
            AddLumen(tx + 1, ty, 0.3f); AddLumen(tx - 1, ty, 0.3f);
            AddLumen(tx, ty + 1, 0.3f); AddLumen(tx, ty - 1, 0.3f);
            Vector3 dir = Vector3Normalize(Vector3Subtract(tgt, muzzle));
            FxSpray(Vector3Add(muzzle, Vector3Scale(dir, 0.6f)), tgt, (Color){255, 220, 140, 255}, 5);
            u->ammo -= 1.0f; u->reload = d->reload; u->fireT = 0;
            if (fmodf(u->anim, 0.7f) < d->reload) Sfx(SFX_MISTER, w, 0.18f);
        } break;
        case U_SKEET: {
            if (u->reload > 0 || u->ammo < 0.4f) break;
            int best = -1; float bd = d->wRange * d->wRange;
            for (int k = 0; k < MAX_SPORES; k++) {
                Spore *s = &G.spores[k];
                if (!s->alive) continue;
                float dx = s->p.x - c.x, dy = s->p.z - c.y, dd = dx * dx + dy * dy;
                if (dd < bd) { bd = dd; best = k; }
            }
            if (best < 0) break;
            Spore *s = &G.spores[best];
            Vector3 top = {w.x, w.y + 1.5f, w.z};
            AimAt(u, top, s->p, 1.0f);
            FxBeam(top, s->p, (Color){255, 120, 160, 255}, 0.12f, 0.15f);
            s->hp -= 1;
            if (s->hp <= 0) { s->alive = 0; FxBurst(s->p, (Color){200, 90, 255, 255}, 10, 3, 0.35f, 0.5f); }
            u->ammo -= 0.4f; u->reload = d->reload; u->fireT = 0;
            Sfx(SFX_SKEET, w, 0.35f);
        } break;
        case U_BULWARK: {
            if (u->ammo <= 0.05f) { u->charge = fmaxf(0, u->charge - dt); break; }
            float moved = 0;
            int icx = u->x + 1, icy = u->y + 1;
            for (int k = 0; k < s_bulN; k++) {
                int x = icx + s_bulOff[k].dx, y = icy + s_bulOff[k].dy;
                if (!InMap(x, y)) continue;
                int ii = Idx(x, y);
                float dd = G.fl[ii];
                if (dd <= 0.001f) continue;
                int ox = s_bulOff[k].dx, oy = s_bulOff[k].dy;
                int nx = x, ny = y;
                if (ox == 0 && oy == 0) nx += (G.tick & 1) ? 1 : -1;
                else if (abs(ox) >= abs(oy)) nx += ox > 0 ? 1 : -1;
                else ny += oy > 0 ? 1 : -1;
                if (!InMap(nx, ny)) continue;
                float a = dd * 0.35f;
                G.fl[ii] -= a;
                G.fl[Idx(nx, ny)] += a;
                moved += a;
            }
            float cost = (moved > 0.01f ? 0.7f : 0.08f) * dt;
            u->ammo = fmaxf(0, u->ammo - cost);
            u->charge = fminf(1, u->charge + dt * 2);
        } break;
        case U_SHAPER: {
            u->workT += dt;
            if (u->workT < d->reload || u->ammo < 2.0f) break;
            int r = (int)d->wRange, bx = -1, by = -1; float bd = 1e9f;
            int icx = u->x + 1, icy = u->y + 1;
            for (int dy = -r; dy <= r; dy++)
                for (int dx = -r; dx <= r; dx++) {
                    int x = icx + dx, y = icy + dy;
                    if (!InMap(x, y)) continue;
                    int ii = Idx(x, y);
                    if (G.mark[ii] < 0) continue;
                    if (G.mark[ii] == G.hgt[ii]) { G.mark[ii] = -1; continue; }
                    if (G.occ[ii] != -1 || fabsf(G.fl[ii]) > 1.0f) continue;
                    float dd = (float)(dx * dx + dy * dy);
                    if (dd > d->wRange * d->wRange) continue;
                    if (dd < bd) { bd = dd; bx = x; by = y; }
                }
            if (bx < 0) { u->workT = d->reload; break; }
            int ii = Idx(bx, by);
            G.hgt[ii] += G.mark[ii] > G.hgt[ii] ? 1 : -1;
            if (G.hgt[ii] == G.mark[ii]) G.mark[ii] = -1;
            RenderMarkTerrainDirty(bx, by);
            u->ammo -= 2.0f; u->workT = 0; u->fireT = 0;
            Vector3 tgt = {bx + 0.5f, G.hgt[ii] * HU, by + 0.5f};
            Vector3 top = {w.x, w.y + 1.6f, w.z};
            u->aimX = tgt.x; u->aimY = tgt.y; u->aimZ = tgt.z;
            FxBeam(top, tgt, (Color){140, 255, 200, 255}, 0.18f, 0.5f);
            FxBurst(tgt, (Color){160, 255, 210, 255}, 6, 1.2f, 0.3f, 0.6f);
            Sfx(SFX_SHAPE, tgt, 0.3f);
        } break;
        case U_SEVERER: {
            u->charge += dt;
            for (int e = 0; e < G.enemyCount; e++) {
                Enemy *en = &G.enemies[e];
                if (!en->alive || en->sealed) continue;
                float dx = en->x + 1.0f - c.x, dy = en->y + 1.0f - c.y;
                if (dx * dx + dy * dy > d->wRange * d->wRange) continue;
                if (fmodf(u->anim, 0.12f) < dt) {
                    Vector3 ep = {en->x + 1.0f, G.hgt[Idx(en->x, en->y)] * HU + 0.8f, en->y + 1.0f};
                    FxBeam((Vector3){w.x, w.y + 1.7f, w.z}, ep, (Color){230, 140, 255, 255}, 0.12f + u->charge * 0.08f, 0.1f);
                }
            }
            if (u->charge >= 2.5f) {
                int hit = 0;
                for (int e = 0; e < G.enemyCount; e++) {
                    Enemy *en = &G.enemies[e];
                    if (!en->alive || en->sealed) continue;
                    float dx = en->x + 1.0f - c.x, dy = en->y + 1.0f - c.y;
                    if (dx * dx + dy * dy > d->wRange * d->wRange) continue;
                    SeverEnemy(e);
                    hit++;
                }
                FxRing(w, (Color){230, 160, 255, 255}, 8, 1.0f);
                FxExplosion((Vector3){w.x, w.y + 1, w.z}, 1.6f);
                Sfx(SFX_SEVER, w, 1.0f);
                UnitKill(i, false);
                (void)hit;
            }
        } break;
        case U_COLOSSUS: {
            if (u->reload > 0 || u->ammo < 20) break;
            int tx, ty;
            bool ok;
            if (u->ftx >= 0) { tx = u->ftx; ty = u->fty; ok = true; }
            else ok = FindFluidTarget(c.x, c.y, d->wRange, 6, 99, 1, &tx, &ty);
            if (!ok) break;
            Vector3 tgt = CellSurface(tx, ty);
            AimAt(u, muzzle, tgt, 1.0f);
            float dist = Vector3Distance(muzzle, tgt);
            u->pitch = 0.5f + dist * 0.004f;
            Vector3 dir = {sinf(u->yaw), 0, cosf(u->yaw)};
            Vector3 mz = {muzzle.x + dir.x * 2.4f, muzzle.y + 0.9f, muzzle.z + dir.z * 2.4f};
            SpawnShell(SH_COLOSSUS, mz, tgt, 1.6f + dist * 0.035f, 6 + dist * 0.3f, 5.5f, 14.0f);
            FxBurst(mz, (Color){255, 210, 140, 255}, 18, 4.0f, 0.5f, 0.5f);
            FxSmoke(mz, 6);
            FxShake(0.25f);
            u->ammo -= 20; u->reload = d->reload; u->fireT = 0; u->recoil = 1;
            Sfx(SFX_COLOSSUS, w, 1.0f);
        } break;
        case U_AERIE: {
            if (u->hawk < 0) {
                for (int h = 0; h < MAX_HAWKS; h++) if (!G.hawks[h].alive) {
                    Hawk *k = &G.hawks[h];
                    memset(k, 0, sizeof(*k));
                    k->alive = 1; k->aerie = (int16_t)i; k->state = HK_DOCKED;
                    k->x = c.x; k->y = c.y; k->alt = 0.35f; k->yaw = 0;
                    u->hawk = (int16_t)h;
                    break;
                }
            }
        } break;
        case U_UPLINK:
            u->charge = u->ammo / d->ammoMax;
            break;
        default: break;
        }
    }

    UpdateShells(dt);
    UpdateHawks(dt);
}
