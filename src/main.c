#include "gloam.h"
#ifndef _WIN32
#include <unistd.h>
#endif
#include "util.c"
#include "mapgen.c"
#include "sim.c"
#include "units.c"
#include "enemy.c"
#include "fx.c"
#include "render.c"
#include "models.c"
#include "missions.c"
#include "ui.c"
#include "audio.c"
#include "save.c"
#include "assets_embed.c"
#include "updater.c"

Game G;
Settings S;
Progress PR;
char g_dataDir[512] = ".";
char g_exePath[1024];
bool g_devMode, g_god, g_instant;
Font g_font, g_fontBig;
float g_wallTime;
int g_shotMode;
bool g_quit;

void CamTitleOrbit(float dt);
void UiOpenBriefing(void);

static void SetupPaths(void) {
#ifdef _WIN32
    GetModuleFileNameA(NULL, g_exePath, sizeof(g_exePath));
#else
    ssize_t n = readlink("/proc/self/exe", g_exePath, sizeof(g_exePath) - 1);
    if (n > 0) g_exePath[n] = 0;
#endif
    const char *app = GetApplicationDirectory();
    snprintf(g_dataDir, sizeof(g_dataDir), "%sGloamData", app);
    EnsureDir(g_dataDir);
    char test[600];
    snprintf(test, sizeof(test), "%s/.write", g_dataDir);
    FILE *f = fopen(test, "wb");
    if (f) { fclose(f); remove(test); }
    else {
#ifdef _WIN32
        const char *ad = getenv("APPDATA");
        snprintf(g_dataDir, sizeof(g_dataDir), "%s/Gloam", ad ? ad : ".");
#else
        const char *hm = getenv("HOME");
        snprintf(g_dataDir, sizeof(g_dataDir), "%s/.gloam", hm ? hm : ".");
#endif
        EnsureDir(g_dataDir);
    }
    char sub[600];
    snprintf(sub, sizeof(sub), "%s/music", g_dataDir); EnsureDir(sub);
    snprintf(sub, sizeof(sub), "%s/saves", g_dataDir); EnsureDir(sub);
}

static Font LoadEmbeddedFont(const char *name, int size) {
    const EmbeddedFile *ef = FindEmbedded(name);
    if (!ef) return GetFontDefault();
    Font f = LoadFontFromMemory(".ttf", ef->data, (int)ef->size, size, NULL, 0);
    GenTextureMipmaps(&f.texture);
    SetTextureFilter(f.texture, TEXTURE_FILTER_TRILINEAR);
    return f;
}

static void DecorateDemo(void) {
    Unit *L = &G.units[G.lantern];
    int bx = L->x + 2, by = L->y + 2;
    static const int types[] = {U_LINK, U_DYNAMO, U_LANCER, U_LINK, U_LOBBER, U_DYNAMO, U_LANCER, U_MISTER, U_SKEET, U_LINK, U_ACCUM, U_MAST, U_LANCER, U_BULWARK, U_LINK, U_DYNAMO, U_LOBBER};
    int n = (int)(sizeof(types) / sizeof(types[0])), placed = 0;
    uint32_t r = 99;
    for (int k = 0; k < 900 && placed < n; k++) {
        float ang = RngF(&r) * 6.283f, rad = 5 + RngF(&r) * (6 + placed * 0.9f);
        int x = bx + (int)(cosf(ang) * rad), y = by + (int)(sinf(ang) * rad);
        if (CanPlace(types[placed], x, y, -1, NULL)) { UnitCreate(types[placed], x, y, true); placed++; }
    }
    for (int i = 0; i < G.unitHi; i++) { Unit *u = &G.units[i]; if (u->alive) u->ammo = UDEF[u->type].ammoMax; }
    for (int k = 0; k < 2; k++) {
        for (int t = 0; t < 200; t++) {
            float ang = RngF(&r) * 6.283f, rad = 24 + RngF(&r) * 10;
            int x = bx + (int)(cosf(ang) * rad), y = by + (int)(sinf(ang) * rad);
            if (x < 4 || y < 4 || x > G.w - 6 || y > G.h - 6) continue;
            bool clear = true;
            for (int yy = y - 1; yy < y + 3 && clear; yy++) for (int xx = x - 1; xx < x + 3; xx++) if (G.occ[Idx(xx, yy)] != -1) { clear = false; break; }
            if (!clear) continue;
            FlattenArea(x, y, 2, G.hgt[Idx(x, y)]);
            EnemyCreate(E_VENT, x, y, 16, 2.5f);
            break;
        }
    }
    G.energy = G.energyMax;
    G.lumen = 100;
}

void TitleEnter(void) {
    static const int looks[] = {TH_VERDANT, TH_FROST, TH_ABYSS, TH_DUST, TH_EMBER};
    static int cycle = 0;
    cycle++;
    MissionDef m = SkirmishDef(1, ST_HIGHLANDS, looks[cycle % 5], 5, 1, false, false, OBJ_SEAL, 4242 + cycle * 17);
    m.ventDelay = 0;
    m.sx = 0.5f; m.sy = 0.5f;
    StartSkirmish(&m);
    DecorateDemo();
    for (int e = 0; e < G.enemyCount; e++) G.enemies[e].delay = 0;
    g_speed = 1;
    for (int k = 0; k < 1500; k++) { G.time += TICK; UpdateEnemies(TICK); SimFluid(); if (k > 900) UpdateUnits(TICK); }
    RebuildNetwork();
    g_devMode = false; g_instant = false; g_god = false;
    MusicSetMode(MUS_MENU);
    UiResetModal();
}

static void DrawBoot(float t) {
    float W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
    ClearBackground((Color){4, 5, 10, 255});
    float sz = 130 * Clampf(H / 900.0f, 0.8f, 1.9f);
    Vector2 m = MeasureTextEx(g_fontBig, "GLOAM", sz, sz * 0.08f);
    DrawTextEx(g_fontBig, "GLOAM", (Vector2){W / 2 - m.x / 2, H * 0.36f}, sz, sz * 0.08f, (Color){230, 225, 255, (unsigned char)(255 * Clampf(t * 2, 0, 1))});
    const char *msg = UpdaterMessage();
    Vector2 mm = MeasureTextEx(g_font, msg, 22, 0.4f);
    DrawTextEx(g_font, msg, (Vector2){W / 2 - mm.x / 2, H * 0.62f}, 22, 0.4f, (Color){150, 170, 190, 255});
    int st = UpdaterState();
    if (st == UPD_DOWNLOADING || st == UPD_READY) {
        float bw = W * 0.3f;
        DrawRectangle((int)(W / 2 - bw / 2), (int)(H * 0.67f), (int)bw, 6, (Color){30, 40, 55, 255});
        DrawRectangle((int)(W / 2 - bw / 2), (int)(H * 0.67f), (int)(bw * (st == UPD_READY ? 1 : UpdaterProgress())), 6, (Color){110, 220, 255, 255});
    }
}

static int RunShot(int argc, char **argv) {
    int mission = -2, frames = 4; float simSec = 0; const char *out = "shot.png";
    float cx = -1, cy = -1, dist = 60, yaw = 0.7f, pitch = 0.9f;
    int scr = SCR_GAME, w = 1600, h = 900;
    bool build = false, ui = true;
    int selType = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--mission") && i + 1 < argc) mission = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--sim") && i + 1 < argc) simSec = (float)atof(argv[++i]);
        else if (!strcmp(argv[i], "--shot") && i + 1 < argc) out = argv[++i];
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--screen") && i + 1 < argc) scr = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--size") && i + 2 < argc) { w = atoi(argv[++i]); h = atoi(argv[++i]); }
        else if (!strcmp(argv[i], "--cam") && i + 5 < argc) { cx = (float)atof(argv[++i]); cy = (float)atof(argv[++i]); dist = (float)atof(argv[++i]); yaw = (float)atof(argv[++i]); pitch = (float)atof(argv[++i]); }
        else if (!strcmp(argv[i], "--build")) build = true;
        else if (!strcmp(argv[i], "--noui")) ui = false;
        else if (!strcmp(argv[i], "--sel") && i + 1 < argc) selType = atoi(argv[++i]);
    }
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(w, h, "GLOAM");
    g_font = LoadEmbeddedFont("Rajdhani-SemiBold.ttf", 44);
    g_fontBig = LoadEmbeddedFont("Rajdhani-Bold.ttf", 96);
    RenderInit(); ModelsInit(); UiInit();
    g_screen = scr;
    if (scr != SCR_GAME) TitleEnter();
    else if (mission >= 0) StartMission(mission);
    else TitleEnter();
    if (scr == SCR_GAME && build) {
        Unit *L = &G.units[G.lantern];
        int bx = L->x + 2, by = L->y + 2;
        int types[] = {U_LINK, U_DYNAMO, U_LANCER, U_LANCER, U_LOBBER, U_MISTER, U_SKEET, U_BULWARK, U_DYNAMO, U_ACCUM, U_MAST, U_SHAPER, U_COLOSSUS, U_AERIE, U_UPLINK, U_FORGE, U_LINK, U_LINK, U_DYNAMO};
        int n = sizeof(types) / sizeof(types[0]), placed = 0;
        for (int r = 6; r < 30 && placed < n; r++)
            for (int a = 0; a < 24 && placed < n; a++) {
                float ang = a * 6.283f / 24;
                int x = bx + (int)(cosf(ang) * r), y = by + (int)(sinf(ang) * r);
                if (CanPlace(types[placed], x, y, -1, NULL)) { UnitCreate(types[placed], x, y, placed % 6 != 5); placed++; }
            }
        G.md.unlock = 0xFFFFFFFFu;
    }
    float t = 0;
    while (t < simSec) { GameUpdate(0.1f); FxUpdate(0.1f); t += 0.1f; }
    for (int e = 0; e < G.enemyCount; e++) printf("enemy %d type %d at %d,%d\n", e, G.enemies[e].type, G.enemies[e].x, G.enemies[e].y);
    printf("time %.1f wet %d units %d status %d energy %.1f lantern %d,%d\n", G.time, g_wetCells, G.unitHi, G.status, G.energy, G.units[G.lantern].x, G.units[G.lantern].y);
    if (selType > 0) {
        int best = -1, bl = -1;
        for (int i = 0; i < G.unitHi; i++) if (G.units[i].alive && G.units[i].type == selType && G.units[i].lvl > bl) { bl = G.units[i].lvl; best = i; }
        if (best >= 0) { G.units[best].sel = 1; g_selected = best; Vector2 c = UnitCenter(&G.units[best]); if (cx < 0) { cx = c.x; cy = c.y; } printf("selected %d lvl %d\n", best, bl); }
    }
    if (cx >= 0) { CamFocus(cx, cy); C.tdist = C.dist = dist; C.yaw = yaw; C.pitch = pitch; }
    else if (scr == SCR_GAME) { Vector2 c = UnitCenter(&G.units[G.lantern]); CamFocus(c.x, c.y); C.tdist = C.dist = dist; C.yaw = yaw; C.pitch = pitch; }
    UpdateMinimap();
    for (int f = 0; f < frames; f++) {
        g_wallTime += 0.016f;
        if (scr == SCR_GAME) CamUpdate(0.016f, false); else CamTitleOrbit(0.016f);
        FxUpdate(0.016f);
        BeginDrawing();
        ClearBackground(BLACK);
        RenderWorld(g_cam, scr != SCR_GAME);
        RenderPostAndPresent();
        if (ui) { if (scr == SCR_GAME) { UiHandleGameInput(); UiGame(); } else UiTitle(); }
        EndDrawing();
    }
    Image img = LoadImageFromScreen();
    ExportImage(img, out);
    UnloadImage(img);
    CloseWindow();
    return 0;
}

int main(int argc, char **argv) {
    SetTraceLogLevel(LOG_WARNING);
    SetupPaths();
    SettingsLoad();
    ProgressLoad();
    for (int i = 1; i < argc; i++) if (!strcmp(argv[i], "--shot")) { S.difficulty = 1; return RunShot(argc, argv); }

    unsigned flags = FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT;
    if (S.vsync) flags |= FLAG_VSYNC_HINT;
    SetConfigFlags(flags);
    InitWindow(1280, 720, "GLOAM");
    {
        int mon = GetCurrentMonitor(), mw = GetMonitorWidth(mon), mh = GetMonitorHeight(mon);
        int ww = 1600, wh = 900;
        if (mw > 0 && (ww > mw * 0.9f || wh > mh * 0.85f)) { ww = (int)(mw * 0.85f); wh = (int)(ww * 9 / 16); if (wh > mh * 0.85f) { wh = (int)(mh * 0.85f); ww = wh * 16 / 9; } }
        SetWindowSize(ww, wh);
        if (mw > 0) SetWindowPosition((mw - ww) / 2, (mh - wh) / 2);
    }
    SetWindowMinSize(1024, 576);
    SetExitKey(KEY_NULL);
    if (!S.vsync) SetTargetFPS(144);
    if (S.fullscreen) {
        int mon = GetCurrentMonitor();
        SetWindowSize(GetMonitorWidth(mon), GetMonitorHeight(mon));
        ToggleFullscreen();
    }
    g_font = LoadEmbeddedFont("Rajdhani-SemiBold.ttf", 44);
    g_fontBig = LoadEmbeddedFont("Rajdhani-Bold.ttf", 96);

    BeginDrawing(); ClearBackground((Color){4, 5, 10, 255}); EndDrawing();
    UpdaterStart();
    RenderInit();
    ModelsInit();
    UiInit();
    {
        const EmbeddedFile *ef = FindEmbedded("gloam_256.png");
        if (ef) {
            Image ic = LoadImageFromMemory(".png", ef->data, (int)ef->size);
            ImageFormat(&ic, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
            SetWindowIcon(ic);
            UnloadImage(ic);
        }
    }
    AudioInit();
    TitleEnter();

    float bootT = 0;
    bool applied = false;
    float minimapT = 0;
    g_screen = SCR_BOOT;
    while (!WindowShouldClose() && !g_quit) {
        float dt = GetFrameTime();
        if (dt > 0.1f) dt = 0.1f;
        g_wallTime += dt;
        AudioUpdate(dt);
        if (IsKeyPressed(KEY_F11)) {
            S.fullscreen = !IsWindowFullscreen();
            if (S.fullscreen) { int mon = GetCurrentMonitor(); SetWindowSize(GetMonitorWidth(mon), GetMonitorHeight(mon)); ToggleFullscreen(); }
            else { ToggleFullscreen(); SetWindowSize(1600, 900); }
            SettingsSave();
        }
        int ust = UpdaterState();
        if (g_screen == SCR_BOOT) {
            bootT += dt;
            BeginDrawing();
            DrawBoot(bootT);
            EndDrawing();
            if (ust == UPD_READY && !applied) {
                applied = true;
                BeginDrawing(); DrawBoot(bootT); EndDrawing();
                UpdaterApplyAndRestart();
            }
            bool waiting = ust == UPD_IDLE || ust == UPD_CHECKING || ust == UPD_DOWNLOADING;
            float limit = ust == UPD_DOWNLOADING ? 90.0f : 5.0f;
            if ((!waiting && ust != UPD_READY) || bootT > limit || (applied && ust != UPD_READY)) { g_screen = SCR_TITLE; MusicSetMode(MUS_MENU); }
            continue;
        }
        if (g_screen != SCR_GAME) {
            if (ust == UPD_READY && !applied) { applied = true; UpdaterApplyAndRestart(); }
            GameUpdate(dt);
            FxUpdate(dt);
            CamTitleOrbit(dt);
            minimapT -= dt;
            BeginDrawing();
            ClearBackground(BLACK);
            RenderWorld(g_cam, true);
            RenderPostAndPresent();
            UiTitle();
            EndDrawing();
        } else {
            UiHandleGameInput();
            CamUpdate(dt, true);
            GameUpdate(dt);
            static float autoT = 0;
            if (!g_paused && G.status == 0) autoT += dt;
            if (autoT > 45.0f) { AutoSave(); autoT = 0; }
            FxUpdate(g_paused ? 0 : dt * g_speed);
            minimapT -= dt;
            if (minimapT <= 0) { UpdateMinimap(); minimapT = 0.4f; }
            BeginDrawing();
            ClearBackground(BLACK);
            RenderWorld(g_cam, false);
            RenderPostAndPresent();
            UiGame();
            EndDrawing();
        }
    }
    if (g_screen == SCR_GAME && G.status == 0) AutoSave();
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
