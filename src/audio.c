#include "gloam.h"


#define ALIASES 6
static const char *SFX_FILES[SFX_COUNT] = {
    "lancer.ogg", "lobber.ogg", "impact.ogg", "mister.ogg", "skeet.ogg", "complete.ogg", "place.ogg", "destroy.ogg",
    "sever.ogg", "engine.ogg", "bomb.ogg", "orbital.ogg", "click.ogg", "hover.ogg", "error.ogg", "alert.ogg",
    "spore.ogg", "colossus.ogg", "kindle.ogg", "collect.ogg", "victory.ogg", "defeat.ogg", "shape.ogg",
};
static Sound s_snd[SFX_COUNT][ALIASES];
static int s_next[SFX_COUNT];
static float s_lastT[SFX_COUNT];
static int s_burst[SFX_COUNT];
static bool s_audioOk;

typedef struct { const char *file; const char *title; int mode; } Track;
static const Track TRACKS[] = {
    {"floating_cities.ogg", "Floating Cities - Kevin MacLeod", MUS_MENU},
    {"dreamer.ogg", "Dreamer - Kevin MacLeod", MUS_VICTORY},
    {"deep_haze.ogg", "Deep Haze - Kevin MacLeod", MUS_GAME},
    {"space_background_yd.ogg", "Another Space Background Track - yd", MUS_GAME},
    {"machina.ogg", "Machina - Scott Buckley", MUS_GAME},
    {"calm_ambient_1.ogg", "Calm Ambient 1 - cynicmusic", MUS_GAME},
    {"ossuary_air.ogg", "Ossuary 6 - Air - Kevin MacLeod", MUS_GAME},
    {"space_zhelanov.ogg", "Space - Alexandr Zhelanov", MUS_GAME},
    {"singularity_calm.ogg", "Singularity - Vitalezzz", MUS_GAME},
    {"frozen_star.ogg", "Frozen Star - Kevin MacLeod", MUS_GAME},
    {"pondering_cosmos.ogg", "Pondering the Cosmos - Ruskerdax", MUS_GAME},
    {"ether_vox.ogg", "Ether Vox - Kevin MacLeod", MUS_GAME},
    {"galactic_temple.ogg", "Galactic Temple - yd", MUS_GAME},
};
#define NTRACKS ((int)(sizeof(TRACKS) / sizeof(TRACKS[0])))

static Music s_music;
static bool s_musicOn;
static int s_track = -1;
static int s_mode = MUS_MENU;
static int s_wantMode = MUS_MENU;
static float s_fade = 0;
static bool s_fadingOut;
static int s_gameOrder[NTRACKS];
static int s_gameN, s_gamePos;
int g_musicTracksReady;
const char *g_nowPlaying = "";

void AudioInit(void) {
    InitAudioDevice();
    s_audioOk = IsAudioDeviceReady();
    if (!s_audioOk) return;
    for (int i = 0; i < SFX_COUNT; i++) {
        const EmbeddedFile *f = FindEmbedded(SFX_FILES[i]);
        if (!f) continue;
        Wave w = LoadWaveFromMemory(".ogg", f->data, (int)f->size);
        if (!w.data) continue;
        s_snd[i][0] = LoadSoundFromWave(w);
        UnloadWave(w);
        for (int a = 1; a < ALIASES; a++) s_snd[i][a] = LoadSoundAlias(s_snd[i][0]);
    }
    uint32_t r = (uint32_t)time(NULL);
    for (int i = 0; i < NTRACKS; i++) if (TRACKS[i].mode == MUS_GAME) s_gameOrder[s_gameN++] = i;
    for (int i = s_gameN - 1; i > 0; i--) { int j = RngI(&r, i + 1); int t = s_gameOrder[i]; s_gameOrder[i] = s_gameOrder[j]; s_gameOrder[j] = t; }
}

static bool TrackPath(int t, char *out, int n) {
    char rel[160];
    snprintf(rel, sizeof(rel), "music/%s", TRACKS[t].file);
    DataPath(out, n, rel);
    return FileExists(out);
}

static int PickTrack(int mode) {
    if (mode == MUS_GAME) {
        for (int k = 0; k < s_gameN; k++) {
            int t = s_gameOrder[(s_gamePos + k) % s_gameN];
            char p[600];
            if (TrackPath(t, p, sizeof(p))) { s_gamePos = (s_gamePos + k + 1) % s_gameN; return t; }
        }
        return -1;
    }
    for (int t = 0; t < NTRACKS; t++) {
        char p[600];
        if (TRACKS[t].mode == mode && TrackPath(t, p, sizeof(p))) return t;
    }
    if (mode == MUS_VICTORY) return PickTrack(MUS_MENU);
    return -1;
}

static void StartTrack(int t) {
    if (s_musicOn) { StopMusicStream(s_music); UnloadMusicStream(s_music); s_musicOn = false; }
    s_track = t;
    g_nowPlaying = "";
    if (t < 0) return;
    char p[600];
    if (!TrackPath(t, p, sizeof(p))) return;
    s_music = LoadMusicStream(p);
    if (!s_music.stream.buffer) return;
    s_music.looping = false;
    s_musicOn = true;
    PlayMusicStream(s_music);
    g_nowPlaying = TRACKS[t].title;
    s_fade = 0;
}

void MusicSetMode(int mode) {
    s_wantMode = mode;
    if (s_musicOn && mode != s_mode) s_fadingOut = true;
}

void AudioUpdate(float dt) {
    if (!s_audioOk) return;
    int ready = 0;
    static float chk = 0;
    chk -= dt;
    if (chk <= 0) {
        chk = 2.0f;
        for (int t = 0; t < NTRACKS; t++) { char p[600]; if (TrackPath(t, p, sizeof(p))) ready++; }
        g_musicTracksReady = ready;
    }
    float vol = S.master * S.music;
    if (s_musicOn) {
        UpdateMusicStream(s_music);
        if (s_fadingOut) {
            s_fade -= dt / 1.5f;
            if (s_fade <= 0) { s_fadingOut = false; s_mode = s_wantMode; StartTrack(PickTrack(s_mode)); }
        } else s_fade = fminf(1, s_fade + dt / 2.0f);
        if (s_musicOn) {
            SetMusicVolume(s_music, vol * fmaxf(0, s_fade));
            float len = GetMusicTimeLength(s_music), at = GetMusicTimePlayed(s_music);
            if (!IsMusicStreamPlaying(s_music) || (len > 0 && at >= len - 0.05f)) {
                int nt = s_mode == MUS_GAME ? PickTrack(MUS_GAME) : PickTrack(s_mode == MUS_VICTORY ? MUS_MENU : s_mode);
                if (s_mode == MUS_MENU) {
                    int alt = -1;
                    for (int t = 0; t < NTRACKS; t++) { char p[600]; if ((TRACKS[t].mode == MUS_MENU || TRACKS[t].mode == MUS_VICTORY) && t != s_track && TrackPath(t, p, sizeof(p))) { alt = t; break; } }
                    if (alt >= 0) nt = alt;
                }
                StartTrack(nt);
            }
        }
    } else {
        static float retry = 0;
        retry -= dt;
        if (retry <= 0) {
            retry = 3.0f;
            s_mode = s_wantMode;
            int t = PickTrack(s_mode);
            if (t >= 0) StartTrack(t);
        }
    }
    for (int i = 0; i < SFX_COUNT; i++) {
        s_lastT[i] += dt;
        if (s_lastT[i] > 0.12f) s_burst[i] = 0;
    }
}

static void PlayAt(int id, float vol, float pan) {
    if (!s_audioOk || id < 0 || id >= SFX_COUNT || !s_snd[id][0].frameCount) return;
    if (s_burst[id] >= 3) return;
    s_burst[id]++;
    s_lastT[id] = 0;
    Sound *s = &s_snd[id][s_next[id]];
    s_next[id] = (s_next[id] + 1) % ALIASES;
    SetSoundVolume(*s, Clampf(vol * S.master * S.sfx, 0, 1));
    SetSoundPan(*s, Clampf(pan, 0, 1));
    SetSoundPitch(*s, 0.94f + (GetRandomValue(0, 120) / 1000.0f));
    PlaySound(*s);
}

void Sfx(int id, Vector3 pos, float vol) {
    if (g_screen != SCR_GAME) vol *= 0.25f;
    Vector3 lis = g_cam.target;
    float d = Vector3Distance(pos, lis);
    float zoom = Vector3Distance(g_cam.position, g_cam.target);
    float range = 30 + zoom * 0.8f;
    if (d > range * 2.2f) return;
    float att = 1.0f / (1.0f + (d / range) * (d / range) * 2.5f);
    Vector2 sp = GetWorldToScreen(pos, g_cam);
    float pan = 1.0f - Clampf(sp.x / (float)GetScreenWidth(), 0, 1);
    pan = 0.5f + (pan - 0.5f) * 0.6f;
    PlayAt(id, vol * att, pan);
}

void SfxUi(int id) { PlayAt(id, 0.6f, 0.5f); }
