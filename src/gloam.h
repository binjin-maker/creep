#ifndef GLOAM_H
#define GLOAM_H

#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#define GAME_TITLE   "GLOAM"
#define GAME_VERSION "1.0.6"
#define REPO_SLUG    "binjin-maker/creep"
#define REPO_RAW     "https://raw.githubusercontent.com/" REPO_SLUG "/main/release/"
#define REPO_API     "https://api.github.com/repos/" REPO_SLUG "/"

#define MAXW 256
#define MAXH 256
#define MAXCELLS (MAXW*MAXH)
#define CHUNK 32
#define MAXCH (MAXW/CHUNK)
#define HU 0.8f
#define TICK (1.0f/30.0f)

#define MAX_UNITS    700
#define MAX_PACKETS  1400
#define MAX_ENEMIES  64
#define MAX_SPORES   160
#define MAX_CRAWLERS 200
#define MAX_SHELLS   200
#define MAX_HAWKS    24
#define MAX_PATH     56
#define MAX_NBR      40

#define WET_EPS   0.012f
#define HARM_EPS  0.12f

typedef enum {
    U_NONE = 0, U_LANTERN, U_LINK, U_MAST, U_DYNAMO, U_ACCUM, U_DRILL, U_FORGE,
    U_LANCER, U_LOBBER, U_MISTER, U_SKEET, U_BULWARK, U_SHAPER,
    U_SEVERER, U_COLOSSUS, U_AERIE, U_UPLINK,
    U_BEACON, U_CACHE,
    U_COUNT
} UnitType;

enum { AM_NONE = 0, AM_ENERGY, AM_LUMEN };
enum { CAT_NET = 0, CAT_POWER, CAT_COMBAT, CAT_SPECIAL, CAT_NEUTRAL };
enum { US_IDLE = 0, US_LIFT, US_FLY, US_LAND };
enum { P_BUILD = 0, P_AMMO, P_LUMEN };
enum { E_VENT = 0, E_SPIRE, E_HIVE };
enum { CACHE_ENERGY = 0, CACHE_ORE, CACHE_LUMEN };
enum { SH_LOBBER = 0, SH_COLOSSUS, SH_BOMB, SH_ORBITAL };
enum { HK_DOCKED = 0, HK_OUT, HK_BOMB, HK_BACK };

enum { OBJ_SEAL = 1, OBJ_KINDLE = 2, OBJ_SURVIVE = 4, OBJ_PURGE = 8, OBJ_COLLECT = 16 };
enum { ST_HIGHLANDS = 0, ST_CANYON, ST_ISLANDS, ST_MESA, ST_VALLEY, ST_CRATER, ST_COUNT };
enum { TH_VERDANT = 0, TH_DUST, TH_FROST, TH_EMBER, TH_ABYSS, TH_COUNT };

typedef struct {
    const char *name;
    const char *desc;
    int size;
    float hp;
    float cost;
    float oreCost;
    bool node;
    float range;
    bool movable;
    float ammoMax;
    int ammoType;
    float wRange;
    float reload;
    int key;
    int cat;
    float portH;
} UnitDef;

typedef struct {
    uint8_t type, alive, complete, enabled, state, connected, kind, sel;
    int16_t x, y;
    int16_t lvl;
    float hp;
    float built, buildIn;
    float ammo, ammoIn;
    float reload;
    float yaw, pitch, recoil;
    float anim;
    float charge;
    float aimX, aimY, aimZ;
    float fx, fy, alt;
    int16_t dx, dy;
    int16_t nbr[MAX_NBR];
    uint8_t nbrCount;
    int16_t parent, depth;
    int16_t hawk;
    float workT;
    int16_t ftx, fty;
    float hurtT;
    float darkT;
    float value;
    float fireT;
} Unit;

typedef struct {
    uint8_t alive, type;
    int16_t target;
    int16_t path[MAX_PATH];
    uint8_t plen, seg;
    float t, amt;
} Packet;

typedef struct {
    uint8_t type, alive, sealed, pad;
    int16_t x, y;
    float amount, interval, timer, delay;
    float hp, spawnT, pulse;
    int count;
} Enemy;

typedef struct {
    uint8_t alive; int16_t target;
    Vector3 a, b, p;
    float t, dur, arc, hp;
} Spore;

typedef struct {
    uint8_t alive;
    float x, y, hp, anim, yaw;
} Crawler;

typedef struct {
    uint8_t alive, type;
    Vector3 a, b, p;
    float t, dur, arc, radius, dmg;
} Shell;

typedef struct {
    uint8_t alive, state;
    int16_t aerie;
    float x, y, alt, yaw, bombT, speed;
    int bombs;
    float tx, ty;
} Hawk;

typedef struct {
    const char *name;
    const char *sub;
    const char *brief;
    const char *tip;
    int w, h;
    unsigned seed;
    int style, theme;
    float rough;
    int maxLevel;
    float sx, sy;
    int vents[4];
    int spires, hives, beacons, caches, ore;
    int objectives;
    float survive;
    uint32_t unlock;
    float startEnergy;
    float ventDelay;
    float spireDelay;
} MissionDef;

typedef struct {
    int w, h;
    uint8_t hgt[MAXCELLS];
    float fl[MAXCELLS];
    uint8_t ore[MAXCELLS];
    int8_t mark[MAXCELLS];
    int16_t occ[MAXCELLS];

    Unit units[MAX_UNITS];
    int unitHi;
    Packet packets[MAX_PACKETS];
    Enemy enemies[MAX_ENEMIES];
    int enemyCount;
    Spore spores[MAX_SPORES];
    Crawler crawlers[MAX_CRAWLERS];
    Shell shells[MAX_SHELLS];
    Hawk hawks[MAX_HAWKS];

    float energy, energyMax, ore_, oreMax, lumen, lumenMax;
    float eIn, eOut, eInAcc, eOutAcc, rateT;
    float packetAcc;
    int rr;

    int lantern;
    double time;
    int tick;
    int missionId;
    MissionDef md;
    int status;
    float diff;
    uint32_t rng;
    bool netDirty;
    float crawlT;

    float gloamKilled;
    int built, lost, sealedCount;
    float statusT;
    bool everTerra;
} Game;

typedef struct {
    float master, music, sfx;
    bool shadows, bloom, fullscreen, edgePan, grid, vsync;
    float camSpeed;
    int difficulty;
} Settings;

typedef struct {
    int unlocked;
    bool done[32];
    float best[32];
} Progress;

typedef struct { const char *name; const unsigned char *data; unsigned int size; } EmbeddedFile;
const EmbeddedFile *FindEmbedded(const char *name);

/* globals */
extern Game G;
extern Settings S;
extern Progress PR;
extern const UnitDef UDEF[U_COUNT];
extern const MissionDef MISSIONS[];
extern const int MISSION_COUNT;
extern char g_dataDir[512];
extern char g_exePath[1024];
extern bool g_devMode, g_god, g_instant;
extern Font g_font, g_fontBig;
extern float g_wallTime;
extern int g_shotMode;
extern bool g_headless;
float RenderGroundY(float x, float z);

/* util */
uint32_t RngU(uint32_t *s);
float RngF(uint32_t *s);
int RngI(uint32_t *s, int n);
float Hash2(int x, int y, uint32_t seed);
float VNoise(float x, float y, uint32_t seed);
float Fbm(float x, float y, int oct, uint32_t seed);
float Ridged(float x, float y, int oct, uint32_t seed);
float Clampf(float v, float a, float b);
float Smooth01(float e0, float e1, float x);
uint32_t Crc32(const void *data, size_t n, uint32_t crc);
static inline int Idx(int x, int y) { return y * G.w + x; }
static inline bool InMap(int x, int y) { return x >= 0 && y >= 0 && x < G.w && y < G.h; }
void EnsureDir(const char *path);
void DataPath(char *out, int n, const char *rel);

/* mapgen */
void GenerateMap(const MissionDef *m);
void FlattenArea(int x0, int y0, int sz, int lvl);

/* sim */
void SimFluid(void);
float RemoveGloam(int x, int y, float amt);
void AddGloam(int x, int y, float amt);
void AddLumen(int x, int y, float amt);
float MaxGloamOver(int x, int y, int sz);
void SplashGloam(float cx, float cy, float radius, float dmg);
extern uint8_t g_wetChunk[MAXCH][MAXCH];
extern int g_wetCells, g_lumenCells;

/* units */
int UnitCreate(int type, int x, int y, bool complete);
void UnitKill(int i, bool explode);
bool CanPlace(int type, int x, int y, int ignore, const char **why);
void RebuildNetwork(void);
void UpdateUnits(float dt);
void UpdatePackets(float dt);
Vector2 UnitCenter(const Unit *u);
Vector3 UnitWorld(const Unit *u);
Vector3 UnitPort(const Unit *u);
float UnitSize(const Unit *u);
bool UnitOrderMove(int i, int x, int y);
bool LanternOrderMove(int x, int y);
void UplinkFire(int i, int x, int y);
void SetForceTarget(int i, int x, int y);
int CountUnits(int type, bool completeOnly);
void DamageUnitsRadius(float cx, float cy, float r, float dmg);
float UnitLevelY(const Unit *u);
float HeightBonus(int type);

/* enemy */
void UpdateEnemies(float dt);
int EnemyCreate(int type, int x, int y, float amount, float interval);
void SeverEnemy(int e);
void DamageEnemyRadius(float cx, float cy, float r, float dmg, bool allowVents);
void KillCrawlersRadius(float cx, float cy, float r);
void KillSporesRadius(Vector3 p, float r);
int EnemiesAlive(int type);
float TerrainY(float x, float y);

/* fx */
void FxUpdate(float dt);
void FxDraw(Camera3D cam);
void FxBeam(Vector3 a, Vector3 b, Color c, float width, float life);
void FxBurst(Vector3 p, Color c, int n, float speed, float size, float life);
void FxSpray(Vector3 a, Vector3 b, Color c, int n);
void FxRing(Vector3 p, Color c, float radius, float life);
void FxSmoke(Vector3 p, int n);
void FxExplosion(Vector3 p, float scale);
void FxShake(float amt);
void FxClear(void);
extern float g_shake;

/* render */
void RenderInit(void);
void RenderReloadMap(void);
void RenderMarkTerrainDirty(int x, int y);
void RenderWorld(Camera3D cam, bool forTitle);
void RenderPostAndPresent(void);
void RenderBeginScene(void);
void RenderResize(void);
Ray GetPickRay(Vector2 mouse, Camera3D cam);
bool PickTerrain(Ray r, Vector3 *hit, int *cx, int *cy);
void SetDecalRings(void);
void DrawBeam3D(Vector3 a, Vector3 b, float w, Color c);
Texture2D RenderUnitIcon(int type);
extern Texture2D g_glowTex;
extern Texture2D g_minimap;
void UpdateMinimap(void);
Color ThemeColor(int lvl);

/* models */
void ModelsInit(void);
void DrawUnitModel(const Unit *u, Vector3 pos, float alpha, int mode);
void DrawUnitGhost(int type, Vector3 pos, bool ok);
void DrawEnemyModel(const Enemy *e);
void DrawHawkModel(const Hawk *h);
void DrawSporeModel(const Spore *s);
void DrawCrawlerModel(const Crawler *c);
void ModelsBeginFrame(Camera3D cam);

/* game flow / missions */
void StartMission(int id);
void StartSkirmish(const MissionDef *m);
void CheckObjectives(float dt);
void GameUpdate(float dt);
void ObjectiveText(char *buf, int n, int *done, int *total);
const char *ObjectiveLine(int idx, bool *done, bool *exists);
MissionDef SkirmishDef(int size, int style, int theme, int vents, int intensity, bool spires, bool hives, int objectives, unsigned seed);

/* ui */
void UiInit(void);
void UiGame(void);
void UiTitle(void);
void Notify(const char *fmt, ...);
void UiHandleGameInput(void);
extern int g_screen;
enum { SCR_BOOT = 0, SCR_TITLE, SCR_CAMPAIGN, SCR_SKIRMISH, SCR_LOAD, SCR_SETTINGS, SCR_CREDITS, SCR_GAME };
extern Camera3D g_cam;
void CamUpdate(float dt, bool allowInput);
void CamFocus(float x, float y);
extern int g_selected;
extern bool g_paused;
extern int g_speed;
extern int g_tool, g_placeType, g_placeX, g_placeY, g_hoverX, g_hoverY, g_terraLevel;
extern bool g_placeOk, g_hoverValid;
enum { TOOL_NONE = 0, TOOL_PLACE, TOOL_TERRA, TOOL_MOVE, TOOL_TARGET, TOOL_LANTERN };

/* audio */
void AudioInit(void);
void AudioUpdate(float dt);
void Sfx(int id, Vector3 pos, float vol);
void SfxUi(int id);
void MusicSetMode(int mode);
enum { SFX_LANCER = 0, SFX_LOBBER, SFX_IMPACT, SFX_MISTER, SFX_SKEET, SFX_COMPLETE, SFX_PLACE, SFX_DESTROY,
       SFX_SEVER, SFX_ENGINE, SFX_BOMB, SFX_ORBITAL, SFX_CLICK, SFX_HOVER, SFX_ERROR, SFX_ALERT,
       SFX_SPORE, SFX_COLOSSUS, SFX_KINDLE, SFX_COLLECT, SFX_VICTORY, SFX_DEFEAT, SFX_SHAPE, SFX_COUNT };
enum { MUS_MENU = 0, MUS_GAME, MUS_VICTORY };
extern int g_musicTracksReady;
extern const char *g_nowPlaying;

/* updater */
void UpdaterStart(void);
int UpdaterState(void);
float UpdaterProgress(void);
const char *UpdaterMessage(void);
void UpdaterApplyAndRestart(void);
int UpdaterAssetsPending(void);
enum { UPD_IDLE = 0, UPD_CHECKING, UPD_UPTODATE, UPD_DOWNLOADING, UPD_READY, UPD_FAILED, UPD_OFFLINE };

/* save */
void SettingsLoad(void);
void SettingsSave(void);
void ProgressLoad(void);
void ProgressSave(void);
bool SaveGame(int slot);
bool LoadGame(int slot);
bool SaveSlotInfo(int slot, char *buf, int n);
#define AUTOSAVE_SLOT 9
bool AutoSave(void);
void AutoSaveClear(void);

#endif
