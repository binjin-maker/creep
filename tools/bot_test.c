/* headless gameplay test: a scripted player tries to win a mission */
#include "../src/gloam.h"
#include <unistd.h>
#include "../src/util.c"
#include "../src/mapgen.c"
#include "../src/sim.c"
#include "../src/units.c"
#include "../src/enemy.c"
#include "../src/fx.c"
#include "../src/render.c"
#include "../src/models.c"
#include "../src/missions.c"
#include "../src/ui.c"
#include "../src/audio.c"
#include "../src/save.c"
#include "../src/assets_embed.c"
#include "../src/updater.c"

Game G; Settings S; Progress PR;
char g_dataDir[512] = "/tmp"; char g_exePath[1024];
bool g_devMode, g_god, g_instant; Font g_font, g_fontBig; float g_wallTime; int g_shotMode; bool g_quit;
void TitleEnter(void) {}

static uint32_t br = 5;
static bool PlaceNear(int type, float tx, float ty, float rad, float maxFrom, float fx, float fy) {
    for (int k = 0; k < 400; k++) {
        float a = RngF(&br) * 6.283f, r = RngF(&br) * rad;
        int x = (int)(tx + cosf(a) * r) - UDEF[type].size / 2, y = (int)(ty + sinf(a) * r) - UDEF[type].size / 2;
        if (maxFrom > 0) { float dx = x + UDEF[type].size * 0.5f - fx, dy = y + UDEF[type].size * 0.5f - fy; if (dx * dx + dy * dy > maxFrom * maxFrom) continue; }
        if (!CanPlace(type, x, y, -1, NULL)) continue;
        if (G.ore_ < UDEF[type].oreCost) return false;
        G.ore_ -= UDEF[type].oreCost;
        return UnitCreate(type, x, y, false) >= 0;
    }
    return false;
}

static int Pending(void) { int n = 0; for (int i = 0; i < G.unitHi; i++) { Unit *u = &G.units[i]; if (u->alive && !u->complete && UDEF[u->type].cat != CAT_NEUTRAL) n++; } return n; }

int main(int argc, char **argv) {
    int mission = argc > 1 ? atoi(argv[1]) : 0;
    float limit = argc > 2 ? (float)atof(argv[2]) : 1800;
    S.difficulty = argc > 3 ? atoi(argv[3]) : 1;
    g_headless = true;
    StartMission(mission);
    float nextAct = 0, nextLog = 0;
    int target = -1;
    while (G.time < limit && G.status == 0) {
        GameUpdate(0.1f);
        if (G.time >= nextLog) {
            int lanc = CountUnits(U_LANCER, true), dyn = CountUnits(U_DYNAMO, true), links = CountUnits(U_LINK, true);
            int sealed = 0, vents = 0;
            for (int e = 0; e < G.enemyCount; e++) if (G.enemies[e].type == E_VENT) { vents++; sealed += G.enemies[e].sealed; }
            printf("t=%4.0f E=%5.1f/%3.0f in=%.1f out=%.1f wet=%5d links=%d dyn=%d lancers=%d lob=%d pend=%d lost=%d sealed=%d/%d\n",
                   G.time, G.energy, G.energyMax, G.eIn, G.eOut, g_wetCells, links, dyn, lanc, CountUnits(U_LOBBER, true), Pending(), G.lost, sealed, vents);
            nextLog += 60;
        }
        if (G.time < nextAct) continue;
        nextAct = G.time + 1.5f;
        if (Pending() > 3) continue;
        target = -1;
        float bestD = 1e9f;
        Vector2 Lc = UnitCenter(&G.units[G.lantern]);
        for (int e = 0; e < G.enemyCount; e++) {
            Enemy *en = &G.enemies[e];
            if (!en->alive || en->sealed) continue;
            float dx = en->x - Lc.x, dy = en->y - Lc.y, d = dx * dx + dy * dy;
            if (d < bestD) { bestD = d; target = e; }
        }
        if (target < 0) continue;
        float tx = G.enemies[target].x + 1.0f, ty = G.enemies[target].y + 1.0f;
        if (CountUnits(U_DYNAMO, false) < 3 + (int)(G.time / 90) && CountUnits(U_DYNAMO, false) < 10 && G.energy > 15) {
            if (PlaceNear(U_DYNAMO, Lc.x, Lc.y, 9, 0, 0, 0)) continue;
        }
        int front = G.lantern; float fd = 1e9f;
        for (int i = 0; i < G.unitHi; i++) {
            Unit *u = &G.units[i];
            if (!u->alive || !u->connected || !u->complete || !UDEF[u->type].node) continue;
            Vector2 c = UnitCenter(u);
            float d = (c.x - tx) * (c.x - tx) + (c.y - ty) * (c.y - ty);
            if (d < fd) { fd = d; front = i; }
        }
        Vector2 fc = UnitCenter(&G.units[front]);
        float dist = sqrtf(fd);
        int ix = (int)fc.x, iy = (int)fc.y;
        float localGloam = 0;
        for (int dy = -10; dy <= 10; dy++) for (int dx = -10; dx <= 10; dx++) if (InMap(ix + dx, iy + dy) && G.fl[Idx(ix + dx, iy + dy)] > 0) localGloam += G.fl[Idx(ix + dx, iy + dy)];
        int nearL = 0;
        for (int i = 0; i < G.unitHi; i++) { Unit *u = &G.units[i]; if (u->alive && u->type == U_LANCER) { Vector2 c = UnitCenter(u); if ((c.x - fc.x) * (c.x - fc.x) + (c.y - fc.y) * (c.y - fc.y) < 144) nearL++; } }
        if (localGloam > 2 && nearL < 4 && G.energy > 20) {
            float ax = fc.x + (tx - fc.x) / dist * 3, ay = fc.y + (ty - fc.y) / dist * 3;
            if (PlaceNear(U_LANCER, ax, ay, 4, 8.5f, fc.x, fc.y)) continue;
            if ((G.md.unlock >> U_LOBBER) & 1) if (PlaceNear(U_LOBBER, fc.x, fc.y, 4, 8.5f, fc.x, fc.y)) continue;
        }
        if (dist < 7.5f && G.energy > 40) {
            if (CountUnits(U_SEVERER, false) == 0 && PlaceNear(U_SEVERER, tx, ty, 5, 8.5f, fc.x, fc.y)) { printf("t=%.0f severer placed\n", G.time); continue; }
        }
        if (dist > 6 && G.energy > 8) {
            float sx = fc.x + (tx - fc.x) / dist * 7.5f, sy = fc.y + (ty - fc.y) / dist * 7.5f;
            PlaceNear(U_LINK, sx, sy, 3, 8.5f, fc.x, fc.y);
        }
    }
    int sealed = 0; for (int e = 0; e < G.enemyCount; e++) sealed += G.enemies[e].sealed;
    printf("END mission %d status %d time %.0f sealed %d built %d lost %d gloamKilled %.0f\n", mission, G.status, G.time, sealed, G.built, G.lost, G.gloamKilled);
    return 0;
}
