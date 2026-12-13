#include "gloam.h"

#define UB(t) (1u << (t))
#define UNL_1 (UB(U_LINK) | UB(U_DYNAMO) | UB(U_LANCER) | UB(U_SEVERER))
#define UNL_2 (UNL_1 | UB(U_LOBBER) | UB(U_ACCUM))
#define UNL_3 (UNL_2 | UB(U_MAST))
#define UNL_4 (UNL_3 | UB(U_DRILL) | UB(U_FORGE) | UB(U_MISTER))
#define UNL_5 (UNL_4 | UB(U_SKEET))
#define UNL_6 (UNL_5 | UB(U_SHAPER))
#define UNL_7 (UNL_6 | UB(U_BULWARK))
#define UNL_8 (UNL_7 | UB(U_AERIE))
#define UNL_9 (UNL_8 | UB(U_COLOSSUS))
#define UNL_ALL (UNL_9 | UB(U_UPLINK))

const MissionDef MISSIONS[] = {
    {"First Light", "Caelum",
     "The Lantern has set down on Caelum, the first stop on our long way out. Gloam is already welling from a vent to the northeast. Run Links out from the city, raise Dynamos for power and hold the tide with Lancers. Once you can reach it, build a Severer beside the vent and seal it for good.",
     "Links carry packets. Every structure needs a path back to the Lantern. Lancers can't fire at higher ground.",
     96, 96, 7101, ST_HIGHLANDS, TH_VERDANT, 1.0f, 9, 0.24f, 0.72f, {1, 0, 0, 0}, 0, 0, 0, 2, 0, OBJ_SEAL, 0, UNL_1, 50, 25, 0},
    {"Undertow", "Merrow Dry",
     "Two vents feed this valley. The gloam pools in the low ground and creeps uphill as it rises. Lobbers arc shells over cliffs and hit hardest where the gloam runs deep. Accumulators let you bank energy for the rush.",
     "High ground buys time. Lobbers ignore elevation; Lancers don't.",
     112, 112, 2207, ST_VALLEY, TH_DUST, 1.0f, 10, 0.12f, 0.50f, {1, 1, 0, 0}, 0, 0, 0, 2, 0, OBJ_SEAL, 0, UNL_2, 50, 30, 0},
    {"The Long Reach", "Hesper Rift",
     "Canyons split this world into islands of rock. Masts throw the network across the gaps, reaching any other Mast up to thirty cells away. Your weapons can lift off and fly: select one and right-click open ground to move it.",
     "Mast to Mast links span gaps. Select a weapon and right-click to relocate it.",
     128, 128, 3313, ST_CANYON, TH_FROST, 1.0f, 10, 0.18f, 0.20f, {2, 1, 0, 0}, 0, 0, 0, 3, 0, OBJ_SEAL, 0, UNL_3, 55, 30, 0},
    {"Amber Fields", "Ochre Shelf",
     "Ore glitters across these mesas. Drills mine it, Forges refine it into lumen, and Misters spray that lumen onto the gloam. Lumen cancels gloam and pools into a glowing barrier the tide has to climb over.",
     "Drills must sit on ore. One Forge feeds roughly one busy Mister.",
     128, 128, 4421, ST_MESA, TH_VERDANT, 1.0f, 10, 0.78f, 0.78f, {2, 1, 0, 0}, 0, 0, 0, 2, 5, OBJ_SEAL, 0, UNL_4, 60, 35, 0},
    {"Spore Season", "Cinder Reach",
     "Spires grow on this world. Every so often they hurl spores at your structures, and each one bursts into gloam where it lands. Skeets track and shoot them down in flight. Burn the spires out with Severers too.",
     "Ring your base with Skeets before the first volley lands.",
     128, 128, 5531, ST_HIGHLANDS, TH_EMBER, 1.1f, 11, 0.20f, 0.25f, {1, 2, 0, 0}, 2, 0, 0, 2, 3, OBJ_SEAL | OBJ_PURGE, 0, UNL_5, 60, 35, 70},
    {"Shaping Ground", "Thalassa Cut",
     "We came down low in a river cut and the vents are upstream. Shapers move the earth itself. Press T, pick a height and paint the cells you want raised or lowered. Wall the valley before it floods.",
     "T toggles the terraform brush. [ and ] set the height. Right-drag erases marks.",
     144, 144, 6607, ST_VALLEY, TH_ABYSS, 1.0f, 11, 0.86f, 0.50f, {1, 1, 1, 0}, 0, 0, 0, 3, 3, OBJ_SEAL, 0, UNL_6, 60, 45, 0},
    {"Hollow Vale", "Garrow Basin",
     "Hives sit in the basin. Whenever gloam reaches them they breed crawlers that skitter toward your structures and burst. Lancers pick them off, and Bulwarks push the gloam clear of anything you need to keep.",
     "Bulwarks drain energy only while gloam is in their field.",
     144, 144, 7717, ST_CRATER, TH_DUST, 1.0f, 11, 0.50f, 0.08f, {2, 1, 0, 0}, 0, 2, 0, 3, 3, OBJ_SEAL | OBJ_PURGE, 0, UNL_7, 60, 40, 60},
    {"Islands of Ash", "Pyre Atoll",
     "Gloam fills the lowlands between these islands. Aeries launch Hawk bombers. Select an Aerie and right-click a target, and its Hawk will keep bombing it until it's clean.",
     "A Hawk rearms at its Aerie between runs. More Aeries means more runs.",
     160, 160, 8803, ST_ISLANDS, TH_EMBER, 1.0f, 11, 0.20f, 0.80f, {2, 2, 0, 0}, 0, 0, 0, 4, 4, OBJ_SEAL, 0, UNL_8, 70, 40, 0},
    {"Titan's Gate", "Boreal Steps",
     "The vents here run deep and fast. A Colossus is a siege cannon. It costs ore, eats energy and has the range to hit almost anything. Select one and right-click to force a target.",
     "A Colossus needs 20 energy per shot. Feed it with Accumulators.",
     160, 160, 9907, ST_MESA, TH_FROST, 1.0f, 12, 0.15f, 0.15f, {1, 2, 1, 0}, 1, 0, 0, 3, 5, OBJ_SEAL | OBJ_PURGE, 0, UNL_9, 70, 40, 90},
    {"Kindling", "Lyra Highlands",
     "Old Beacons stand on these hills. Whoever built them knew the gloam too. Reach each one with the network and pour energy into it until it lights. Light them all and hold them; gloam on a Beacon puts it out.",
     "Beacons are lit with energy packets. All of them must be lit at the same time.",
     176, 176, 1123, ST_HIGHLANDS, TH_VERDANT, 1.0f, 12, 0.50f, 0.50f, {2, 2, 1, 0}, 1, 0, 4, 3, 5, OBJ_KINDLE, 0, UNL_9, 70, 50, 120},
    {"Ember Flight", "Kiln Crater",
     "Bad landing. We set down in the floor of a crater with vents on the rim. All of it will drain toward us. Select the Lantern, press M and fly it to high ground before the bowl fills. Then take the rim back.",
     "The Lantern can fly anywhere with a flat 5x5 patch. It stops sending packets while it travels.",
     176, 176, 1237, ST_CRATER, TH_EMBER, 1.0f, 12, 0.50f, 0.50f, {2, 2, 0, 0}, 1, 0, 0, 4, 4, OBJ_SEAL | OBJ_PURGE, 0, UNL_9, 80, 50, 90},
    {"Skyfire", "Vesper Shoals",
     "The fleet left an orbital lattice over this world. An Uplink can charge it and drop a lance of light anywhere you point. It won't seal vents, but it will wipe out a flood and flatten spires and hives.",
     "Select a charged Uplink and right-click to fire. It recharges from energy packets.",
     192, 192, 1381, ST_HIGHLANDS, TH_ABYSS, 1.2f, 12, 0.80f, 0.20f, {2, 2, 2, 0}, 2, 1, 0, 4, 6, OBJ_SEAL | OBJ_PURGE, 0, UNL_ALL, 80, 45, 90},
    {"Deep Tide", "Sable Course",
     "A river of gloam runs the length of this world. Two Beacons stand on its banks, with spires and hives all along the course. Use everything you have.",
     "Seal the vents and light both Beacons.",
     208, 208, 1447, ST_VALLEY, TH_DUST, 1.0f, 12, 0.06f, 0.50f, {2, 2, 1, 1}, 2, 2, 2, 4, 6, OBJ_SEAL | OBJ_KINDLE, 0, UNL_ALL, 90, 50, 100},
    {"Dawnwell", "The Last Light",
     "Every vent we've sealed has led here. The Dawnwell crater holds the deepest wound on the Reach. Seal it, light the old Beacons, burn out the nests, and the tide will finally break.",
     "Finale. Take it slow, build your economy and push from high ground.",
     224, 224, 1559, ST_CRATER, TH_ABYSS, 1.0f, 13, 0.50f, 0.94f, {3, 3, 2, 1}, 3, 2, 3, 5, 7, OBJ_SEAL | OBJ_KINDLE | OBJ_PURGE, 0, UNL_ALL, 100, 50, 110},
};
const int MISSION_COUNT = (int)(sizeof(MISSIONS) / sizeof(MISSIONS[0]));

static float s_acc;

static void ResetGame(const MissionDef *m) {
    memset(&G, 0, sizeof(G));
    G.md = *m;
    G.missionId = -1;
    G.lantern = -1;
    G.rng = m->seed * 747796405u + 1;
    static const float diffs[3] = {0.65f, 1.0f, 1.4f};
    int d = S.difficulty;
    if (d < 0) d = 0;
    if (d > 2) d = 2;
    G.diff = diffs[d];
    G.netDirty = true;
    FxClear();
    GenerateMap(m);
    G.energy = m->startEnergy > 0 ? m->startEnergy : 50;
    G.energyMax = 60;
    G.oreMax = 200;
    G.lumenMax = 150;
    RebuildNetwork();
    RenderReloadMap();
    s_acc = 0;
    g_selected = -1;
    g_tool = TOOL_NONE;
    g_paused = false;
    g_speed = 1;
    if (G.lantern >= 0) {
        Vector2 c = UnitCenter(&G.units[G.lantern]);
        CamFocus(c.x, c.y);
    }
}

void StartMission(int id) {
    if (id < 0 || id >= MISSION_COUNT) return;
    AutoSaveClear();
    ResetGame(&MISSIONS[id]);
    G.missionId = id;
    MusicSetMode(MUS_GAME);
}

void StartSkirmish(const MissionDef *m) {
    ResetGame(m);
    G.missionId = -1;
    MusicSetMode(MUS_GAME);
}

MissionDef SkirmishDef(int size, int style, int theme, int vents, int intensity, bool spires, bool hives, int objectives, unsigned seed) {
    static const int sizes[3] = {128, 176, 240};
    MissionDef m = {0};
    m.name = "Skirmish";
    m.sub = "Uncharted world";
    m.brief = "A world off the charts. Seal what you find and keep the Lantern alive.";
    m.tip = "Every structure is available.";
    if (size < 0) size = 0;
    if (size > 2) size = 2;
    m.w = m.h = sizes[size];
    m.seed = seed ? seed : 1;
    m.style = style % ST_COUNT;
    m.theme = theme % TH_COUNT;
    m.rough = 1.0f;
    m.maxLevel = 11 + size;
    uint32_t r = m.seed;
    m.sx = 0.15f + RngF(&r) * 0.7f;
    m.sy = 0.15f + RngF(&r) * 0.7f;
    if (m.style == ST_CRATER) { m.sx = 0.5f; m.sy = 0.92f; }
    if (m.style == ST_VALLEY) { m.sx = 0.06f; m.sy = 0.5f; }
    int v = vents < 1 ? 1 : vents;
    int strong = intensity;
    m.vents[0] = v - v / 2;
    m.vents[1] = v / 2;
    if (strong >= 1) { m.vents[2] = 1 + size / 2; }
    if (strong >= 2) { m.vents[3] = 1; m.vents[1] += 1; }
    m.spires = spires ? 1 + size : 0;
    m.hives = hives ? 1 + size / 2 : 0;
    m.beacons = (objectives & OBJ_KINDLE) ? 2 + size : 0;
    m.caches = 3 + size;
    m.ore = 4 + size * 2;
    m.objectives = objectives ? objectives : OBJ_SEAL;
    if (!(m.objectives & OBJ_SEAL) && (m.objectives & OBJ_PURGE) && !m.spires && !m.hives) m.spires = 1;
    m.survive = (m.objectives & OBJ_SURVIVE) ? 900 : 0;
    m.unlock = UNL_ALL;
    m.startEnergy = 80;
    m.ventDelay = 40;
    m.spireDelay = 90;
    return m;
}

static int CountBeacons(int *lit) {
    int n = 0, l = 0;
    for (int i = 0; i < G.unitHi; i++) {
        Unit *u = &G.units[i];
        if (!u->alive || u->type != U_BEACON) continue;
        n++;
        if (u->complete) l++;
    }
    if (lit) *lit = l;
    return n;
}

static int CountCaches(void) {
    int n = 0;
    for (int i = 0; i < G.unitHi; i++) if (G.units[i].alive && G.units[i].type == U_CACHE) n++;
    return n;
}

const char *ObjectiveLine(int idx, bool *done, bool *exists) {
    static char buf[128];
    *exists = false;
    *done = false;
    int o = G.md.objectives;
    switch (idx) {
    case 0:
        if (!(o & OBJ_SEAL)) return "";
        *exists = true;
        {
            int total = 0, sealed = 0;
            for (int e = 0; e < G.enemyCount; e++) if (G.enemies[e].type == E_VENT) { total++; if (G.enemies[e].sealed) sealed++; }
            *done = sealed >= total;
            snprintf(buf, sizeof(buf), "Seal the vents  %d/%d", sealed, total);
        }
        return buf;
    case 1:
        if (!(o & OBJ_KINDLE)) return "";
        *exists = true;
        {
            int lit = 0, n = CountBeacons(&lit);
            *done = n > 0 && lit >= n;
            snprintf(buf, sizeof(buf), "Light every Beacon  %d/%d", lit, n);
        }
        return buf;
    case 2:
        if (!(o & OBJ_PURGE)) return "";
        *exists = true;
        {
            int total = 0, dead = 0;
            for (int e = 0; e < G.enemyCount; e++) if (G.enemies[e].type != E_VENT) { total++; if (!G.enemies[e].alive) dead++; }
            *done = dead >= total;
            snprintf(buf, sizeof(buf), "Destroy spires and hives  %d/%d", dead, total);
        }
        return buf;
    case 3:
        if (!(o & OBJ_SURVIVE)) return "";
        *exists = true;
        {
            int left = (int)(G.md.survive - G.time);
            if (left < 0) left = 0;
            *done = G.time >= G.md.survive;
            snprintf(buf, sizeof(buf), "Hold out  %d:%02d", left / 60, left % 60);
        }
        return buf;
    case 4:
        if (!(o & OBJ_COLLECT)) return "";
        *exists = true;
        {
            int n = CountCaches();
            *done = n == 0;
            snprintf(buf, sizeof(buf), "Recover caches  %d left", n);
        }
        return buf;
    }
    return "";
}

void CheckObjectives(float dt) {
    if (G.status != 0) { G.statusT += dt; return; }
    bool all = true, any = false;
    for (int i = 0; i < 5; i++) {
        bool d, e;
        ObjectiveLine(i, &d, &e);
        if (!e) continue;
        any = true;
        if (!d) all = false;
    }
    if (any && all) {
        G.status = 1;
        G.statusT = 0;
        AutoSaveClear();
        if (G.missionId >= 0) {
            int id = G.missionId;
            PR.done[id] = true;
            if (PR.unlocked < id + 2) PR.unlocked = id + 2;
            if (PR.unlocked > MISSION_COUNT) PR.unlocked = MISSION_COUNT;
            if (PR.best[id] <= 0 || G.time < PR.best[id]) PR.best[id] = (float)G.time;
            ProgressSave();
        }
        MusicSetMode(MUS_VICTORY);
        SfxUi(SFX_VICTORY);
    }
}

void GameUpdate(float dt) {
    if (G.status == 2) {
        static bool played = false;
        if (G.statusT == 0 && !played) { SfxUi(SFX_DEFEAT); played = true; AutoSaveClear(); }
        if (G.statusT > 0.5f) played = false;
        G.statusT += dt;
    }
    if (g_paused) return;
    s_acc += dt * g_speed;
    if (s_acc > 0.5f) s_acc = 0.5f;
    int steps = 0;
    while (s_acc >= TICK && steps < 8) {
        s_acc -= TICK;
        steps++;
        G.time += TICK;
        G.tick++;
        UpdateEnemies(TICK);
        SimFluid();
        UpdateUnits(TICK);
        UpdatePackets(TICK);
        CheckObjectives(TICK);
    }
}
