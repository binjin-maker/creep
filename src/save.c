#include "gloam.h"

#define SAVE_MAGIC 0x4D4F4C47u
#define SAVE_VER 3

typedef struct {
    uint32_t magic, ver, gameSize;
    int missionId;
    double time;
    char label[96];
    int64_t stamp;
} SaveHeader;

void SettingsLoad(void) {
    S.master = 0.8f; S.music = 0.55f; S.sfx = 0.8f;
    S.shadows = true; S.bloom = true; S.fullscreen = false; S.edgePan = false; S.grid = true; S.vsync = true;
    S.camSpeed = 1.0f; S.difficulty = 1;
    char p[600];
    DataPath(p, sizeof(p), "settings.ini");
    char *txt = LoadFileText(p);
    if (!txt) return;
    char *line = txt;
    while (line && *line) {
        char *nl = strchr(line, '\n');
        if (nl) *nl = 0;
        char k[64]; float v;
        if (sscanf(line, "%63[^=]=%f", k, &v) == 2) {
            if (!strcmp(k, "master")) S.master = Clampf(v, 0, 1);
            else if (!strcmp(k, "music")) S.music = Clampf(v, 0, 1);
            else if (!strcmp(k, "sfx")) S.sfx = Clampf(v, 0, 1);
            else if (!strcmp(k, "shadows")) S.shadows = v != 0;
            else if (!strcmp(k, "bloom")) S.bloom = v != 0;
            else if (!strcmp(k, "fullscreen")) S.fullscreen = v != 0;
            else if (!strcmp(k, "edgepan")) S.edgePan = v != 0;
            else if (!strcmp(k, "grid")) S.grid = v != 0;
            else if (!strcmp(k, "vsync")) S.vsync = v != 0;
            else if (!strcmp(k, "camspeed")) S.camSpeed = Clampf(v, 0.3f, 2.0f);
            else if (!strcmp(k, "difficulty")) S.difficulty = (int)Clampf(v, 0, 2);
        }
        line = nl ? nl + 1 : NULL;
    }
    UnloadFileText(txt);
}

void SettingsSave(void) {
    char p[600];
    DataPath(p, sizeof(p), "settings.ini");
    FILE *f = fopen(p, "w");
    if (!f) return;
    fprintf(f, "master=%.3f\nmusic=%.3f\nsfx=%.3f\nshadows=%d\nbloom=%d\nfullscreen=%d\nedgepan=%d\ngrid=%d\nvsync=%d\ncamspeed=%.3f\ndifficulty=%d\n",
            S.master, S.music, S.sfx, S.shadows, S.bloom, S.fullscreen, S.edgePan, S.grid, S.vsync, S.camSpeed, S.difficulty);
    fclose(f);
}

void ProgressLoad(void) {
    memset(&PR, 0, sizeof(PR));
    PR.unlocked = 1;
    char p[600];
    DataPath(p, sizeof(p), "progress.dat");
    FILE *f = fopen(p, "rb");
    if (!f) return;
    Progress tmp;
    if (fread(&tmp, sizeof(tmp), 1, f) == 1 && tmp.unlocked >= 1 && tmp.unlocked <= 32) PR = tmp;
    fclose(f);
}

void ProgressSave(void) {
    char p[600];
    DataPath(p, sizeof(p), "progress.dat");
    FILE *f = fopen(p, "wb");
    if (!f) return;
    fwrite(&PR, sizeof(PR), 1, f);
    fclose(f);
}

static void SlotPath(int slot, char *out, int n) {
    char rel[64];
    snprintf(rel, sizeof(rel), "saves/slot%d.sav", slot);
    DataPath(out, n, rel);
}

bool SaveGame(int slot) {
    if (g_screen != SCR_GAME || G.status != 0) return false;
    char dir[600];
    DataPath(dir, sizeof(dir), "saves");
    EnsureDir(dir);
    char p[600];
    SlotPath(slot, p, sizeof(p));
    FILE *f = fopen(p, "wb");
    if (!f) return false;
    SaveHeader h = {0};
    h.magic = SAVE_MAGIC; h.ver = SAVE_VER; h.gameSize = (uint32_t)sizeof(Game);
    h.missionId = G.missionId; h.time = G.time; h.stamp = (int64_t)time(NULL);
    int t = (int)G.time;
    snprintf(h.label, sizeof(h.label), "%s  %d:%02d", G.missionId >= 0 ? MISSIONS[G.missionId].name : "Skirmish", t / 60, t % 60);
    bool ok = fwrite(&h, sizeof(h), 1, f) == 1 && fwrite(&G, sizeof(Game), 1, f) == 1;
    fclose(f);
    return ok;
}

bool AutoSave(void) { return SaveGame(AUTOSAVE_SLOT); }
void AutoSaveClear(void) { char p[600]; SlotPath(AUTOSAVE_SLOT, p, sizeof(p)); remove(p); }

bool SaveSlotInfo(int slot, char *buf, int n) {
    char p[600];
    SlotPath(slot, p, sizeof(p));
    FILE *f = fopen(p, "rb");
    if (!f) return false;
    SaveHeader h;
    bool ok = fread(&h, sizeof(h), 1, f) == 1 && h.magic == SAVE_MAGIC && h.ver == SAVE_VER && h.gameSize == sizeof(Game);
    fclose(f);
    if (ok) {
        time_t tt = (time_t)h.stamp;
        struct tm *tm = localtime(&tt);
        char when[32] = "";
        if (tm) strftime(when, sizeof(when), "%b %d %H:%M", tm);
        snprintf(buf, n, "%s   (%s)", h.label, when);
    }
    return ok;
}

extern void UiResetModal(void);
void RecountWet(void);

bool LoadGame(int slot) {
    char p[600];
    SlotPath(slot, p, sizeof(p));
    FILE *f = fopen(p, "rb");
    if (!f) return false;
    SaveHeader h;
    if (fread(&h, sizeof(h), 1, f) != 1 || h.magic != SAVE_MAGIC || h.ver != SAVE_VER || h.gameSize != sizeof(Game)) { fclose(f); return false; }
    static Game tmp;
    bool ok = fread(&tmp, sizeof(Game), 1, f) == 1;
    fclose(f);
    if (!ok) return false;
    G = tmp;
    if (G.missionId >= 0 && G.missionId < MISSION_COUNT) {
        G.md.name = MISSIONS[G.missionId].name;
        G.md.sub = MISSIONS[G.missionId].sub;
        G.md.brief = MISSIONS[G.missionId].brief;
        G.md.tip = MISSIONS[G.missionId].tip;
    } else {
        G.md.name = "Skirmish";
        G.md.sub = "Uncharted world";
        G.md.brief = "A world off the charts. Seal what you find and keep the Lantern alive.";
        G.md.tip = "Every structure is available.";
    }
    G.netDirty = true;
    FxClear();
    RenderReloadMap();
    RecountWet();
    g_selected = -1;
    g_tool = TOOL_NONE;
    g_paused = false;
    if (G.lantern >= 0 && G.units[G.lantern].alive) { Vector2 c = UnitCenter(&G.units[G.lantern]); CamFocus(c.x, c.y); }
    MusicSetMode(MUS_GAME);
    g_screen = SCR_GAME;
    UiResetModal();
    return true;
}
