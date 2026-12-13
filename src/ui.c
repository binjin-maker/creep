#include "gloam.h"
#include <stdarg.h>

int g_screen = SCR_BOOT;
Camera3D g_cam;
int g_selected = -1;
bool g_paused;
int g_speed = 1;
int g_tool, g_placeType, g_placeX, g_placeY, g_hoverX, g_hoverY, g_terraLevel = 6;
bool g_placeOk, g_hoverValid;

enum { MD_NONE = 0, MD_BRIEF, MD_PAUSE, MD_SAVE, MD_LOAD, MD_SETTINGS, MD_END, MD_HELP };

static Texture2D s_icons[U_COUNT];
static bool s_iconsOk;
static float U = 1;
static bool s_overUi, s_clickUsed;
static int s_modal;
static Vector3 s_hit;
static int s_hoverUnit = -1;
static const char *s_why = "";
static bool s_boxing; static Vector2 s_boxStart;
static bool s_rDown, s_rDrag; static Vector2 s_rStart, s_rLast;
static bool s_painting, s_erasing; static int s_pStartX, s_pStartY;
static bool s_mDown; static Vector2 s_mLast;
static char s_typed[8];
static bool s_escEaten;
static bool EscNow(void) { if (s_escEaten || !IsKeyDown(KEY_ESCAPE) || !IsKeyPressed(KEY_ESCAPE)) return false; s_escEaten = true; return true; }
static float s_errT;
static int s_titleMenuSel;
static int s_selMission;
static float s_scroll;

/* skirmish options */
static int sk_size = 1, sk_style = 0, sk_theme = 0, sk_vents = 4, sk_int = 1, sk_obj = 0;
static bool sk_spires = true, sk_hives = false;
static unsigned sk_seed = 12345;

static const Color UI_BG = {9, 13, 21, 222};
static const Color UI_BG2 = {14, 22, 34, 235};
static const Color UI_BORDER = {60, 140, 190, 170};
static const Color UI_ACC = {110, 220, 255, 255};
static const Color UI_TEXT = {222, 232, 240, 255};
static const Color UI_DIM = {136, 152, 168, 255};
static const Color UI_WARN = {255, 140, 90, 255};
static const Color UI_GOOD = {120, 255, 170, 255};
static const Color UI_GOLDC = {255, 205, 110, 255};
static const Color UI_VIO = {190, 120, 255, 255};

typedef struct { char text[120]; float t; } Note;
static Note s_notes[6];

void Notify(const char *fmt, ...) {
    for (int i = 5; i > 0; i--) s_notes[i] = s_notes[i - 1];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(s_notes[0].text, sizeof(s_notes[0].text), fmt, ap);
    va_end(ap);
    s_notes[0].t = 5.0f;
}

/* ---------- text & widgets ---------- */

static void Txt(const char *s, float x, float y, float sz, Color c) { DrawTextEx(g_font, s, (Vector2){roundf(x), roundf(y)}, sz, 0.4f, c); }
static float TxtW(const char *s, float sz) { return MeasureTextEx(g_font, s, sz, 0.4f).x; }
static void TxtC(const char *s, float cx, float y, float sz, Color c) { Txt(s, cx - TxtW(s, sz) * 0.5f, y, sz, c); }
static void TxtR(const char *s, float rx, float y, float sz, Color c) { Txt(s, rx - TxtW(s, sz), y, sz, c); }
static void BigC(const char *s, float cx, float y, float sz, Color c) {
    Vector2 m = MeasureTextEx(g_fontBig, s, sz, sz * 0.08f);
    DrawTextEx(g_fontBig, s, (Vector2){roundf(cx - m.x / 2), roundf(y)}, sz, sz * 0.08f, c);
}

static float TxtWrap(const char *s, Rectangle r, float sz, Color c) {
    char line[512]; int ll = 0;
    line[0] = 0;
    float y = r.y;
    const char *p = s;
    char word[128];
    while (*p) {
        int wl = 0;
        while (*p == ' ') p++;
        if (*p == '\n') { line[ll] = 0; if (ll) Txt(line, r.x, y, sz, c); y += sz * 1.25f; ll = 0; line[0] = 0; p++; continue; }
        while (*p && *p != ' ' && *p != '\n' && wl < 126) word[wl++] = *p++;
        word[wl] = 0;
        if (!wl) break;
        char test[640];
        snprintf(test, sizeof(test), "%s%s%s", ll ? line : "", ll ? " " : "", word);
        if (ll && TxtW(test, sz) > r.width) {
            line[ll] = 0;
            Txt(line, r.x, y, sz, c);
            y += sz * 1.25f;
            ll = 0;
            snprintf(line, sizeof(line), "%s", word);
            ll = (int)strlen(line);
        } else {
            snprintf(line, sizeof(line), "%s", test);
            ll = (int)strlen(line);
        }
    }
    if (ll) { line[ll] = 0; Txt(line, r.x, y, sz, c); y += sz * 1.25f; }
    return y - r.y;
}

static void Panel(Rectangle r) {
    DrawRectangleRounded(r, 0.06f, 6, UI_BG);
    DrawRectangleRoundedLinesEx(r, 0.06f, 6, 1.2f, UI_BORDER);
}

static void Hot(Rectangle r) { if (CheckCollisionPointRec(GetMousePosition(), r)) s_overUi = true; }

static bool Btn(Rectangle r, const char *label, bool enabled, bool active, float sz) {
    Vector2 m = GetMousePosition();
    bool hov = enabled && CheckCollisionPointRec(m, r);
    Color bg = active ? (Color){26, 74, 104, 235} : (hov ? (Color){26, 46, 66, 235} : (Color){15, 23, 35, 225});
    DrawRectangleRounded(r, 0.22f, 6, bg);
    DrawRectangleRoundedLinesEx(r, 0.22f, 6, 1.3f, (hov || active) ? UI_ACC : UI_BORDER);
    TxtC(label, r.x + r.width / 2, r.y + (r.height - sz) / 2 - 1, sz, enabled ? UI_TEXT : UI_DIM);
    if (CheckCollisionPointRec(m, r)) s_overUi = true;
    if (hov && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !s_clickUsed) { s_clickUsed = true; SfxUi(SFX_CLICK); return true; }
    return false;
}

static bool Slider(Rectangle r, float *v, const char *label) {
    Txt(label, r.x, r.y - 2, 18 * U, UI_TEXT);
    Rectangle bar = {r.x + r.width * 0.42f, r.y + r.height * 0.35f, r.width * 0.5f, r.height * 0.3f};
    DrawRectangleRounded(bar, 0.5f, 4, (Color){30, 40, 55, 255});
    DrawRectangleRounded((Rectangle){bar.x, bar.y, bar.width * *v, bar.height}, 0.5f, 4, UI_ACC);
    DrawCircle((int)(bar.x + bar.width * *v), (int)(bar.y + bar.height / 2), bar.height * 0.9f, UI_TEXT);
    char b[16]; snprintf(b, 16, "%d%%", (int)(*v * 100 + 0.5f));
    TxtR(b, r.x + r.width, r.y - 2, 18 * U, UI_DIM);
    Vector2 m = GetMousePosition();
    Rectangle hit = {bar.x - 8, r.y, bar.width + 16, r.height};
    if (CheckCollisionPointRec(m, hit)) s_overUi = true;
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(m, hit)) {
        *v = Clampf((m.x - bar.x) / bar.width, 0, 1);
        s_clickUsed = true;
        return true;
    }
    return false;
}

static bool Toggle(Rectangle r, const char *label, bool *v) {
    Txt(label, r.x, r.y, 18 * U, UI_TEXT);
    Rectangle b = {r.x + r.width - 58 * U, r.y, 58 * U, 24 * U};
    if (Btn(b, *v ? "ON" : "OFF", true, *v, 16 * U)) { *v = !*v; return true; }
    return false;
}

static int Selector(Rectangle r, const char *label, const char *value) {
    Txt(label, r.x, r.y + 2, 19 * U, UI_TEXT);
    float bw = 30 * U;
    Rectangle l = {r.x + r.width * 0.45f, r.y, bw, r.height};
    Rectangle rr = {r.x + r.width - bw, r.y, bw, r.height};
    int d = 0;
    if (Btn(l, "<", true, false, 18 * U)) d = -1;
    if (Btn(rr, ">", true, false, 18 * U)) d = 1;
    TxtC(value, (l.x + bw + rr.x) / 2, r.y + 2, 19 * U, UI_ACC);
    return d;
}

/* ---------- camera ---------- */

static struct { float tx, ty, dist, tdist, yaw, pitch, gy; } C = {64, 64, 60, 60, 0.7f, 0.95f, 0};

void CamFocus(float x, float y) { C.tx = x; C.ty = y; C.gy = TerrainY(x, y); }

void CamUpdate(float dt, bool input) {
    if (input) {
        float sp = (S.camSpeed > 0.05f ? S.camSpeed : 1.0f) * (22 + C.dist * 0.95f) * dt;
        if (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT)) sp *= 2.2f;
        float fx = -sinf(C.yaw), fz = -cosf(C.yaw);
        float rx = -fz, rz = fx;
        float mx = 0, mz = 0;
        bool typingTerra = g_tool == TOOL_TERRA;
        if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) { mx += fx; mz += fz; }
        if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) { mx -= fx; mz -= fz; }
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) { mx += rx; mz += rz; }
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) { mx -= rx; mz -= rz; }
        (void)typingTerra;
        if (S.edgePan && IsWindowFocused()) {
            Vector2 m = GetMousePosition();
            float e = 5;
            if (m.x <= e) { mx -= rx; mz -= rz; }
            if (m.x >= GetScreenWidth() - e) { mx += rx; mz += rz; }
            if (m.y <= e) { mx += fx; mz += fz; }
            if (m.y >= GetScreenHeight() - e) { mx -= fx; mz -= fz; }
        }
        C.tx += mx * sp; C.ty += mz * sp;
        if (IsKeyDown(KEY_Q)) C.yaw += 1.7f * dt;
        if (IsKeyDown(KEY_E)) C.yaw -= 1.7f * dt;
        if (IsKeyDown(KEY_R)) C.pitch = Clampf(C.pitch + 0.9f * dt, 0.3f, 1.48f);
        if (IsKeyDown(KEY_F)) C.pitch = Clampf(C.pitch - 0.9f * dt, 0.3f, 1.48f);
        float wh = GetMouseWheelMove();
        if (wh != 0 && !s_overUi && !(g_tool == TOOL_TERRA && (IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_LEFT_ALT)))) C.tdist = Clampf(C.tdist * (1 - wh * 0.12f), 7, 230);
        if (IsKeyPressed(KEY_HOME)) C.tdist = 60;
    }
    C.dist += (C.tdist - C.dist) * Clampf(dt * 10, 0, 1);
    C.tx = Clampf(C.tx, 0, (float)G.w);
    C.ty = Clampf(C.ty, 0, (float)G.h);
    C.gy += (TerrainY(C.tx, C.ty) - C.gy) * Clampf(dt * 5, 0, 1);
    Vector3 tgt = {C.tx, C.gy, C.ty};
    Vector3 off = {sinf(C.yaw) * cosf(C.pitch) * C.dist, sinf(C.pitch) * C.dist, cosf(C.yaw) * cosf(C.pitch) * C.dist};
    if (g_shake > 0) {
        float s = g_shake * 0.35f;
        tgt.x += (GetRandomValue(-100, 100) / 100.0f) * s;
        tgt.z += (GetRandomValue(-100, 100) / 100.0f) * s;
    }
    g_cam.target = tgt;
    g_cam.position = Vector3Add(tgt, off);
    g_cam.up = (Vector3){0, 1, 0};
    g_cam.fovy = 45;
    g_cam.projection = CAMERA_PERSPECTIVE;
}

static void CamRotate(float dx, float dy) {
    C.yaw -= dx * 0.006f;
    C.pitch = Clampf(C.pitch + dy * 0.004f, 0.3f, 1.48f);
}

void CamTitleOrbit(float dt) {
    C.yaw += dt * 0.035f;
    C.pitch = 0.62f;
    C.tdist = 95;
    CamUpdate(dt, false);
}

/* ---------- init ---------- */

void UiInit(void) {
    for (int t = U_LANTERN; t < U_COUNT; t++) s_icons[t] = RenderUnitIcon(t);
    s_iconsOk = true;
    sk_seed = (unsigned)time(NULL) % 99991 + 7;
}

/* ---------- layout ---------- */

static Rectangle r_top, r_build, r_info, r_mini, r_obj, r_dev;
static int s_buildN;
static int s_buildTypes[U_COUNT];

static bool Unlocked(int t) {
    if (t <= U_LANTERN || t >= U_BEACON) return false;
    if (g_devMode) return true;
    return (G.md.unlock >> t) & 1u;
}

static void Layout(void) {
    float W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
    U = Clampf(H / 900.0f, 0.8f, 1.9f);
    r_top = (Rectangle){0, 0, W, 46 * U};
    s_buildN = 0;
    for (int t = U_LINK; t < U_BEACON; t++) if (Unlocked(t)) s_buildTypes[s_buildN++] = t;
    float bs = 60 * U, gap = 6 * U;
    float bw = s_buildN * (bs + gap) + gap + 3 * 10 * U;
    r_build = (Rectangle){W / 2 - bw / 2, H - bs - 2 * gap - 18 * U, bw, bs + 2 * gap + 16 * U};
    r_info = (Rectangle){10 * U, H - 170 * U - 10 * U, 340 * U, 170 * U};
    float ms = 200 * U;
    r_mini = (Rectangle){W - ms - 10 * U, H - ms - 10 * U, ms, ms};
    r_obj = (Rectangle){W - 320 * U, r_top.height + 10 * U, 310 * U, 40 * U};
    r_dev = (Rectangle){10 * U, r_top.height + 10 * U, 200 * U, 250 * U};
}

/* ---------- selection helpers ---------- */

static void ClearSel(void) {
    for (int i = 0; i < G.unitHi; i++) G.units[i].sel = 0;
    g_selected = -1;
}

static int SelCount(bool movableOnly) {
    int n = 0;
    for (int i = 0; i < G.unitHi; i++) {
        Unit *u = &G.units[i];
        if (u->alive && u->sel && (!movableOnly || UDEF[u->type].movable)) n++;
    }
    return n;
}

static void SelectUnit(int i, bool add) {
    if (!add) ClearSel();
    if (i >= 0 && G.units[i].alive) { G.units[i].sel = 1; g_selected = i; }
}

static void FixSel(void) {
    if (g_selected >= 0 && !G.units[g_selected].alive) g_selected = -1;
    if (g_selected < 0) {
        for (int i = 0; i < G.unitHi; i++) if (G.units[i].alive && G.units[i].sel) { g_selected = i; break; }
    }
}

static bool FindNear(int type, int tx, int ty, int ignore, int *ox, int *oy) {
    for (int r = 0; r < 8; r++)
        for (int dy = -r; dy <= r; dy++)
            for (int dx = -r; dx <= r; dx++) {
                if (abs(dx) != r && abs(dy) != r) continue;
                if (CanPlace(type, tx + dx, ty + dy, ignore, NULL)) { *ox = tx + dx; *oy = ty + dy; return true; }
            }
    return false;
}

static void OrderSelectedMove(void) {
    int moved = 0;
    for (int i = 0; i < G.unitHi; i++) {
        Unit *u = &G.units[i];
        if (!u->alive || !u->sel || !UDEF[u->type].movable || u->state != US_IDLE) continue;
        int sz = UDEF[u->type].size;
        int tx = (int)floorf(s_hit.x - sz * 0.5f + 0.5f), ty = (int)floorf(s_hit.z - sz * 0.5f + 0.5f);
        int ox, oy;
        if (FindNear(u->type, tx, ty, i, &ox, &oy) && UnitOrderMove(i, ox, oy)) moved++;
    }
    if (moved) SfxUi(SFX_PLACE); else { SfxUi(SFX_ERROR); Notify("No room to land there"); }
}

static void DoAction(int u, int action);

/* ---------- world input ---------- */

static void PlaceStructure(void) {
    const UnitDef *d = &UDEF[g_placeType];
    if (!g_placeOk) {
        if (s_errT <= 0) { Notify("%s", (G.ore_ < d->oreCost) ? "Not enough ore" : s_why); s_errT = 0.6f; }
        SfxUi(SFX_ERROR);
        return;
    }
    G.ore_ -= d->oreCost;
    int i = UnitCreate(g_placeType, g_placeX, g_placeY, g_devMode && g_instant);
    if (i >= 0) SfxUi(SFX_PLACE);
}

static void ApplyTerra(int x0, int y0, int x1, int y1, bool erase) {
    if (x0 > x1) { int t = x0; x0 = x1; x1 = t; }
    if (y0 > y1) { int t = y0; y0 = y1; y1 = t; }
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            if (!InMap(x, y)) continue;
            int i = Idx(x, y);
            if (erase || G.hgt[i] == g_terraLevel) G.mark[i] = -1;
            else G.mark[i] = (int8_t)g_terraLevel;
        }
    G.everTerra = true;
}

static void WorldInput(void) {
    Vector2 m = GetMousePosition();
    g_hoverValid = false;
    if (!s_overUi && !s_modal) {
        Ray r = GetPickRay(m, g_cam);
        int cx, cy;
        if (PickTerrain(r, &s_hit, &cx, &cy)) { g_hoverValid = true; g_hoverX = cx; g_hoverY = cy; }
    }
    int size = 1;
    if (g_tool == TOOL_PLACE) size = UDEF[g_placeType].size;
    else if (g_tool == TOOL_LANTERN) size = 5;
    else if (g_tool == TOOL_MOVE && g_selected >= 0) size = UDEF[G.units[g_selected].type].size;
    if (g_hoverValid) {
        g_placeX = (int)floorf(s_hit.x - size * 0.5f + 0.5f);
        g_placeY = (int)floorf(s_hit.z - size * 0.5f + 0.5f);
    }
    g_placeOk = false;
    if (g_hoverValid) {
        if (g_tool == TOOL_PLACE) g_placeOk = CanPlace(g_placeType, g_placeX, g_placeY, -1, &s_why) && G.ore_ >= UDEF[g_placeType].oreCost;
        else if (g_tool == TOOL_LANTERN) g_placeOk = CanPlace(U_LANTERN, g_placeX, g_placeY, G.lantern, &s_why);
        else if (g_tool == TOOL_MOVE && g_selected >= 0) g_placeOk = CanPlace(G.units[g_selected].type, g_placeX, g_placeY, g_selected, &s_why);
        else if (g_tool == TOOL_TARGET) g_placeOk = true;
    }
    s_hoverUnit = -1;
    if (g_hoverValid) {
        int o = G.occ[Idx(g_hoverX, g_hoverY)];
        if (o >= 0 && G.units[o].alive) s_hoverUnit = o;
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE)) { s_mDown = true; s_mLast = m; }
    if (s_mDown) {
        if (IsMouseButtonDown(MOUSE_BUTTON_MIDDLE)) { CamRotate(m.x - s_mLast.x, m.y - s_mLast.y); s_mLast = m; }
        else s_mDown = false;
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) && !s_overUi && !s_modal) { s_rDown = true; s_rDrag = false; s_rStart = s_rLast = m; if (g_tool == TOOL_TERRA && g_hoverValid) { s_erasing = true; s_pStartX = g_hoverX; s_pStartY = g_hoverY; } }
    if (s_rDown) {
        if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
            if (Vector2Distance(m, s_rStart) > 6) s_rDrag = true;
            if (s_rDrag && !s_erasing) CamRotate(m.x - s_rLast.x, m.y - s_rLast.y);
            s_rLast = m;
        } else {
            s_rDown = false;
            if (s_erasing) {
                s_erasing = false;
                if (s_rDrag && g_hoverValid) ApplyTerra(s_pStartX, s_pStartY, g_hoverX, g_hoverY, true);
                else if (!s_rDrag) g_tool = TOOL_NONE;
            } else if (!s_rDrag) {
                if (g_tool != TOOL_NONE) { g_tool = TOOL_NONE; }
                else if (g_hoverValid) {
                    FixSel();
                    int s = g_selected;
                    if (SelCount(true) > 0) OrderSelectedMove();
                    else if (s >= 0 && G.units[s].type == U_AERIE) DoAction(s, 3);
                    else if (s >= 0 && G.units[s].type == U_COLOSSUS) DoAction(s, 3);
                    else if (s >= 0 && G.units[s].type == U_UPLINK) DoAction(s, 3);
                    else if (s >= 0 && G.units[s].type == U_LANTERN) {
                        int x = (int)floorf(s_hit.x - 2.0f), y = (int)floorf(s_hit.z - 2.0f);
                        if (LanternOrderMove(x, y)) Notify("Lantern lifting off"); else { SfxUi(SFX_ERROR); Notify("The Lantern needs flat open ground (5x5)"); }
                    } else ClearSel();
                }
            }
        }
    }

    if (s_overUi || s_modal) { if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) { s_boxing = false; s_painting = false; } return; }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !s_clickUsed) {
        switch (g_tool) {
        case TOOL_PLACE: PlaceStructure(); break;
        case TOOL_TERRA:
            if (g_hoverValid) {
                if (IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT)) { g_terraLevel = G.hgt[Idx(g_hoverX, g_hoverY)]; Notify("Brush height %d", g_terraLevel); }
                else { s_painting = true; s_pStartX = g_hoverX; s_pStartY = g_hoverY; }
            }
            break;
        case TOOL_MOVE:
            if (SelCount(true) > 1) { OrderSelectedMove(); g_tool = TOOL_NONE; }
            else if (g_placeOk && g_selected >= 0 && UnitOrderMove(g_selected, g_placeX, g_placeY)) { SfxUi(SFX_PLACE); g_tool = TOOL_NONE; }
            else { SfxUi(SFX_ERROR); Notify("Can't land there"); }
            break;
        case TOOL_LANTERN:
            if (g_placeOk && LanternOrderMove(g_placeX, g_placeY)) { Notify("Lantern lifting off"); g_tool = TOOL_NONE; }
            else { SfxUi(SFX_ERROR); Notify("The Lantern needs flat open ground (5x5)"); }
            break;
        case TOOL_TARGET:
            if (g_hoverValid && g_selected >= 0) {
                Unit *u = &G.units[g_selected];
                if (u->type == U_UPLINK) UplinkFire(g_selected, g_hoverX, g_hoverY);
                else { SetForceTarget(g_selected, g_hoverX, g_hoverY); SfxUi(SFX_CLICK); }
                g_tool = TOOL_NONE;
            }
            break;
        default:
            s_boxing = true; s_boxStart = m;
            break;
        }
    }
    if (s_painting && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        s_painting = false;
        if (g_hoverValid) ApplyTerra(s_pStartX, s_pStartY, g_hoverX, g_hoverY, false);
    }
    if (s_boxing && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        s_boxing = false;
        bool add = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
        if (Vector2Distance(m, s_boxStart) < 6) {
            if (s_hoverUnit >= 0) SelectUnit(s_hoverUnit, add);
            else if (!add) ClearSel();
        } else {
            if (!add) ClearSel();
            float x0 = fminf(m.x, s_boxStart.x), x1 = fmaxf(m.x, s_boxStart.x), y0 = fminf(m.y, s_boxStart.y), y1 = fmaxf(m.y, s_boxStart.y);
            for (int i = 0; i < G.unitHi; i++) {
                Unit *u = &G.units[i];
                if (!u->alive || UDEF[u->type].cat == CAT_NEUTRAL || u->type == U_LANTERN) continue;
                Vector2 sp = GetWorldToScreen(UnitWorld(u), g_cam);
                if (sp.x >= x0 && sp.x <= x1 && sp.y >= y0 && sp.y <= y1) { u->sel = 1; if (g_selected < 0) g_selected = i; }
            }
        }
    }
}

static void DoAction(int ui, int action) {
    Unit *u = &G.units[ui];
    if (!u->alive) return;
    switch (action) {
    case 0:
        if (u->type == U_LANTERN) { g_tool = TOOL_LANTERN; }
        else if (UDEF[u->type].movable) g_tool = TOOL_MOVE;
        break;
    case 1:
        for (int i = 0; i < G.unitHi; i++) {
            Unit *v = &G.units[i];
            if (v->alive && v->sel && v->type != U_LANTERN && UDEF[v->type].cat != CAT_NEUTRAL) v->enabled = !v->enabled;
        }
        SfxUi(SFX_CLICK);
        break;
    case 2:
        for (int i = 0; i < G.unitHi; i++) {
            Unit *v = &G.units[i];
            if (v->alive && v->sel && v->type != U_LANTERN && UDEF[v->type].cat != CAT_NEUTRAL) UnitKill(i, true);
        }
        g_selected = -1;
        break;
    case 3:
        if (u->type == U_UPLINK) {
            if (u->complete && u->ammo >= UDEF[U_UPLINK].ammoMax - 0.01f) {
                if (g_hoverValid && g_tool == TOOL_NONE && IsMouseButtonReleased(MOUSE_BUTTON_RIGHT)) UplinkFire(ui, g_hoverX, g_hoverY);
                else g_tool = TOOL_TARGET;
            } else { SfxUi(SFX_ERROR); Notify("Uplink still charging"); }
        } else if (u->type == U_AERIE || u->type == U_COLOSSUS) {
            if (g_hoverValid && g_tool == TOOL_NONE && IsMouseButtonReleased(MOUSE_BUTTON_RIGHT)) { SetForceTarget(ui, g_hoverX, g_hoverY); SfxUi(SFX_CLICK); Notify(u->type == U_AERIE ? "Strike target set" : "Colossus target locked"); }
            else g_tool = TOOL_TARGET;
        }
        break;
    case 4:
        SetForceTarget(ui, -1, -1);
        Notify(u->type == U_AERIE ? "Strikes called off" : "Colossus on automatic");
        break;
    }
}

static void KeyInput(void) {
    int ch;
    while ((ch = GetCharPressed()) > 0) {
        if (ch < 32 || ch > 126) continue;
        memmove(s_typed, s_typed + 1, 3);
        s_typed[3] = (char)ch;
        s_typed[4] = 0;
        if (!strcmp(s_typed, "2323")) {
            g_devMode = !g_devMode;
            g_tool = TOOL_NONE;
            Notify(g_devMode ? "Dev mode on" : "Dev mode off");
            SfxUi(SFX_COLLECT);
            memset(s_typed, 0, sizeof(s_typed));
        }
    }
    if (s_modal) return;
    for (int t = U_LINK; t < U_BEACON; t++) {
        if (UDEF[t].key && IsKeyPressed(UDEF[t].key) && Unlocked(t)) { g_tool = TOOL_PLACE; g_placeType = t; SfxUi(SFX_CLICK); }
    }
    if (IsKeyPressed(KEY_T) && Unlocked(U_SHAPER)) { g_tool = g_tool == TOOL_TERRA ? TOOL_NONE : TOOL_TERRA; }
    if (g_tool == TOOL_TERRA) {
        int maxL = 15;
        if (IsKeyPressed(KEY_LEFT_BRACKET)) g_terraLevel = g_terraLevel > 0 ? g_terraLevel - 1 : 0;
        if (IsKeyPressed(KEY_RIGHT_BRACKET)) g_terraLevel = g_terraLevel < maxL ? g_terraLevel + 1 : maxL;
        float wh = GetMouseWheelMove();
        if (wh != 0 && (IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_LEFT_ALT))) g_terraLevel = (int)Clampf(g_terraLevel + (wh > 0 ? 1 : -1), 0, maxL);
    }
    if (IsKeyPressed(KEY_SPACE) && G.lantern >= 0 && G.units[G.lantern].alive) { Vector2 c = UnitCenter(&G.units[G.lantern]); CamFocus(c.x, c.y); }
    if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_PAUSE)) g_paused = !g_paused;
    if (IsKeyPressed(KEY_EQUAL) || IsKeyPressed(KEY_KP_ADD)) g_speed = g_speed < 3 ? g_speed + 1 : 3;
    if (IsKeyPressed(KEY_MINUS) || IsKeyPressed(KEY_KP_SUBTRACT)) g_speed = g_speed > 1 ? g_speed - 1 : 1;
    if (IsKeyPressed(KEY_TAB)) g_speed = g_speed == 1 ? 3 : 1;
    FixSel();
    if (g_selected >= 0) {
        if (IsKeyPressed(KEY_M)) DoAction(g_selected, 0);
        if (IsKeyPressed(KEY_O)) DoAction(g_selected, 1);
        if (IsKeyPressed(KEY_DELETE) || IsKeyPressed(KEY_BACKSPACE)) DoAction(g_selected, 2);
    }
    if (IsKeyPressed(KEY_F5)) { if (SaveGame(0)) Notify("Quick saved"); }
    if (IsKeyPressed(KEY_F9)) { if (LoadGame(0)) Notify("Quick loaded"); }
    if (IsKeyPressed(KEY_F1)) s_modal = MD_HELP;
    if (EscNow()) {
        if (g_tool != TOOL_NONE) g_tool = TOOL_NONE;
        else if (SelCount(false) > 0) ClearSel();
        else { s_modal = MD_PAUSE; }
    }
}

void UiHandleGameInput(void) {
    s_escEaten = false;
    s_overUi = false;
    s_clickUsed = false;
    Layout();
    if (s_errT > 0) s_errT -= GetFrameTime();
    Hot(r_top);
    if (!s_modal) {
        Hot(r_build); Hot(r_mini); Hot(r_obj);
        FixSel();
        if (g_selected >= 0) Hot(r_info);
        if (g_devMode) Hot(r_dev);
    }
    if (s_modal) s_overUi = true;
    KeyInput();
    WorldInput();
}

void UiOpenBriefing(void) { s_modal = MD_BRIEF; g_paused = true; }

/* ---------- HUD drawing ---------- */

static void DrawIconBolt(float x, float y, float s, Color c) {
    DrawTriangle((Vector2){x + s * 0.55f, y}, (Vector2){x + s * 0.15f, y + s * 0.55f}, (Vector2){x + s * 0.5f, y + s * 0.55f}, c);
    DrawTriangle((Vector2){x + s * 0.5f, y + s * 0.45f}, (Vector2){x + s * 0.45f, y + s}, (Vector2){x + s * 0.85f, y + s * 0.45f}, c);
    DrawTriangle((Vector2){x + s * 0.55f, y}, (Vector2){x + s * 0.5f, y + s * 0.55f}, (Vector2){x + s * 0.85f, y + s * 0.45f}, c);
    DrawTriangle((Vector2){x + s * 0.15f, y + s * 0.55f}, (Vector2){x + s * 0.45f, y + s}, (Vector2){x + s * 0.5f, y + s * 0.45f}, c);
}
static void DrawIconGem(float x, float y, float s, Color c) {
    Vector2 t = {x + s / 2, y}, l = {x, y + s * 0.4f}, r = {x + s, y + s * 0.4f}, b = {x + s / 2, y + s};
    DrawTriangle(t, l, r, c);
    DrawTriangle(l, b, r, Fade(c, 0.75f));
}
static void DrawIconDrop(float x, float y, float s, Color c) {
    DrawCircle((int)(x + s / 2), (int)(y + s * 0.62f), s * 0.36f, c);
    DrawTriangle((Vector2){x + s / 2, y}, (Vector2){x + s * 0.17f, y + s * 0.55f}, (Vector2){x + s * 0.83f, y + s * 0.55f}, c);
}

static void ResBlock(float x, float y, int kind, float val, float max, const char *extra, Color col) {
    float s = 20 * U;
    if (kind == 0) DrawIconBolt(x, y + 3 * U, s, col);
    else if (kind == 1) DrawIconGem(x, y + 3 * U, s, col);
    else DrawIconDrop(x, y + 3 * U, s, col);
    char b[64];
    snprintf(b, sizeof(b), "%d / %d", (int)val, (int)max);
    Txt(b, x + s + 6 * U, y, 20 * U, UI_TEXT);
    float bw = 110 * U;
    Rectangle bar = {x + s + 6 * U, y + 22 * U, bw, 4 * U};
    DrawRectangleRec(bar, (Color){30, 40, 55, 255});
    DrawRectangleRec((Rectangle){bar.x, bar.y, bw * Clampf(max > 0 ? val / max : 0, 0, 1), bar.height}, col);
    if (extra) Txt(extra, x + s + 6 * U + bw + 6 * U, y + 2 * U, 16 * U, UI_DIM);
}

static void DrawTopBar(void) {
    float W = (float)GetScreenWidth();
    DrawRectangleRec(r_top, (Color){7, 10, 17, 230});
    DrawLineEx((Vector2){0, r_top.height}, (Vector2){W, r_top.height}, 1.5f, UI_BORDER);
    Txt(G.md.name ? G.md.name : "", 14 * U, 5 * U, 21 * U, UI_ACC);
    Txt(G.md.sub ? G.md.sub : "", 14 * U, 25 * U, 15 * U, UI_DIM);
    float x = W * 0.5f - 330 * U;
    char ex[48];
    snprintf(ex, sizeof(ex), "+%.1f  -%.1f", G.eIn, G.eOut);
    ResBlock(x, 6 * U, 0, G.energy, G.energyMax, ex, UI_ACC);
    bool showOre = Unlocked(U_DRILL) || G.ore_ > 0 || Unlocked(U_COLOSSUS);
    if (showOre) ResBlock(x + 270 * U, 6 * U, 1, G.ore_, G.oreMax, NULL, (Color){255, 170, 70, 255});
    if (Unlocked(U_FORGE) || G.lumen > 0) ResBlock(x + 430 * U, 6 * U, 2, G.lumen, G.lumenMax, NULL, UI_GOLDC);
    int t = (int)G.time;
    char tb[32]; snprintf(tb, sizeof(tb), "%d:%02d", t / 60, t % 60);
    float rx = W - 14 * U;
    float bw = 40 * U, bh = 28 * U, by = 9 * U;
    Rectangle menu = {rx - bw * 1.4f, by, bw * 1.4f, bh};
    if (Btn(menu, "MENU", true, false, 14 * U)) s_modal = MD_PAUSE;
    rx -= bw * 1.4f + 14 * U;
    for (int s = 3; s >= 1; s--) {
        char lb[4]; snprintf(lb, 4, "%dx", s);
        Rectangle b = {rx - bw, by, bw, bh};
        if (Btn(b, lb, true, g_speed == s && !g_paused, 17 * U)) { g_speed = s; g_paused = false; }
        rx -= bw + 4 * U;
    }
    Rectangle pb = {rx - bw, by, bw, bh};
    if (Btn(pb, g_paused ? ">" : "II", true, g_paused, 17 * U)) g_paused = !g_paused;
    rx -= bw + 12 * U;
    TxtR(tb, rx, 12 * U, 21 * U, UI_TEXT);
}

static void DrawObjectives(void) {
    int lines = 0;
    for (int i = 0; i < 5; i++) { bool d, e; ObjectiveLine(i, &d, &e); if (e) lines++; }
    r_obj.height = (34 + lines * 24) * U;
    Panel(r_obj);
    Txt("OBJECTIVES", r_obj.x + 12 * U, r_obj.y + 7 * U, 16 * U, UI_DIM);
    float y = r_obj.y + 30 * U;
    for (int i = 0; i < 5; i++) {
        bool d, e;
        const char *s = ObjectiveLine(i, &d, &e);
        if (!e) continue;
        Rectangle box = {r_obj.x + 12 * U, y + 3 * U, 14 * U, 14 * U};
        DrawRectangleLinesEx(box, 1.5f, d ? UI_GOOD : UI_DIM);
        if (d) DrawRectangleRec((Rectangle){box.x + 3 * U, box.y + 3 * U, box.width - 6 * U, box.height - 6 * U}, UI_GOOD);
        Txt(s, r_obj.x + 34 * U, y, 18 * U, d ? UI_GOOD : UI_TEXT);
        y += 24 * U;
    }
}

static void DrawBuildBar(void) {
    Panel(r_build);
    float bs = 60 * U, gap = 6 * U;
    float x = r_build.x + gap;
    float y = r_build.y + gap + 14 * U;
    int lastCat = -1;
    int hover = -1; Rectangle hoverR = {0};
    Txt(g_tool == TOOL_TERRA ? "TERRAFORM" : "BUILD", r_build.x + 10 * U, r_build.y + 3 * U, 13 * U, UI_DIM);
    for (int k = 0; k < s_buildN; k++) {
        int t = s_buildTypes[k];
        const UnitDef *d = &UDEF[t];
        if (lastCat >= 0 && d->cat != lastCat) x += 10 * U;
        lastCat = d->cat;
        Rectangle r = {x, y, bs, bs};
        Vector2 m = GetMousePosition();
        bool hov = CheckCollisionPointRec(m, r);
        bool act = g_tool == TOOL_PLACE && g_placeType == t;
        bool afford = G.ore_ >= d->oreCost;
        DrawRectangleRounded(r, 0.15f, 5, act ? (Color){28, 78, 108, 240} : (hov ? (Color){24, 40, 58, 240} : (Color){14, 20, 30, 240}));
        DrawRectangleRoundedLinesEx(r, 0.15f, 5, 1.2f, act ? UI_ACC : (hov ? UI_ACC : (Color){50, 90, 120, 160}));
        if (s_iconsOk) DrawTexturePro(s_icons[t], (Rectangle){0, 0, 96, 96}, (Rectangle){r.x + 3 * U, r.y + 1 * U, bs - 6 * U, bs - 6 * U}, (Vector2){0, 0}, 0, afford ? WHITE : Fade(WHITE, 0.4f));
        const char *kn = "";
        switch (d->key) {
        case KEY_ONE: kn = "1"; break; case KEY_TWO: kn = "2"; break; case KEY_THREE: kn = "3"; break; case KEY_FOUR: kn = "4"; break;
        case KEY_FIVE: kn = "5"; break; case KEY_SIX: kn = "6"; break; case KEY_Z: kn = "Z"; break; case KEY_X: kn = "X"; break;
        case KEY_C: kn = "C"; break; case KEY_V: kn = "V"; break; case KEY_B: kn = "B"; break; case KEY_N: kn = "N"; break;
        case KEY_F: kn = "F"; break; case KEY_G: kn = "G"; break; case KEY_H: kn = "H"; break; case KEY_J: kn = "J"; break;
        }
        Txt(kn, r.x + 4 * U, r.y + 2 * U, 14 * U, UI_DIM);
        char cb[16]; snprintf(cb, 16, "%d", (int)d->cost);
        TxtR(cb, r.x + bs - 4 * U, r.y + bs - 16 * U, 14 * U, UI_ACC);
        if (hov) { hover = t; hoverR = r; s_overUi = true;
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !s_clickUsed) { s_clickUsed = true; g_tool = act ? TOOL_NONE : TOOL_PLACE; g_placeType = t; SfxUi(SFX_CLICK); }
        }
        x += bs + gap;
    }
    if (Unlocked(U_SHAPER)) {
        x += 10 * U;
        Rectangle r = {x, y, bs * 0.8f, bs};
        char lb[24]; snprintf(lb, sizeof(lb), "T");
        if (Btn(r, lb, true, g_tool == TOOL_TERRA, 18 * U)) g_tool = g_tool == TOOL_TERRA ? TOOL_NONE : TOOL_TERRA;
        Txt("TERRA", r.x + 5 * U, r.y + bs - 16 * U, 12 * U, UI_DIM);
        r_build.width = x + bs * 0.8f + gap - r_build.x;
    }
    if (hover > 0) {
        const UnitDef *d = &UDEF[hover];
        float tw = 300 * U, th = 92 * U;
        Rectangle tr = {Clampf(hoverR.x + hoverR.width / 2 - tw / 2, 4, GetScreenWidth() - tw - 4), r_build.y - th - 8 * U, tw, th};
        Panel(tr);
        Txt(d->name, tr.x + 10 * U, tr.y + 6 * U, 20 * U, UI_ACC);
        char cost[64];
        if (d->oreCost > 0) snprintf(cost, sizeof(cost), "%d energy  +  %d ore", (int)d->cost, (int)d->oreCost);
        else snprintf(cost, sizeof(cost), "%d energy", (int)d->cost);
        TxtR(cost, tr.x + tw - 10 * U, tr.y + 9 * U, 16 * U, UI_GOLDC);
        TxtWrap(d->desc, (Rectangle){tr.x + 10 * U, tr.y + 32 * U, tw - 20 * U, th}, 16 * U, UI_TEXT);
    }
    if (g_tool == TOOL_TERRA) {
        char b[96]; snprintf(b, sizeof(b), "Brush height %d   ([ ] or Ctrl+wheel, Alt+click to sample, right-drag erases)", g_terraLevel);
        TxtC(b, r_build.x + r_build.width / 2, r_build.y - 26 * U, 17 * U, (Color){150, 255, 210, 255});
    }
}

static void Bar(float x, float y, float w, float h, float f, Color c) {
    DrawRectangleRec((Rectangle){x - 1, y - 1, w + 2, h + 2}, (Color){0, 0, 0, 170});
    DrawRectangleRec((Rectangle){x, y, w * Clampf(f, 0, 1), h}, c);
}

static void DrawInfo(void) {
    FixSel();
    if (g_selected < 0) return;
    Unit *u = &G.units[g_selected];
    const UnitDef *d = &UDEF[u->type];
    Panel(r_info);
    float x = r_info.x + 10 * U, y = r_info.y + 10 * U;
    if (s_iconsOk) DrawTexturePro(s_icons[u->type], (Rectangle){0, 0, 96, 96}, (Rectangle){x, y, 64 * U, 64 * U}, (Vector2){0, 0}, 0, WHITE);
    int n = SelCount(false);
    char title[64];
    if (n > 1) snprintf(title, sizeof(title), "%s  (+%d)", d->name, n - 1); else snprintf(title, sizeof(title), "%s", d->name);
    Txt(title, x + 74 * U, y, 22 * U, UI_ACC);
    const char *st;
    char sb[96];
    if (u->type == U_BEACON) st = u->complete ? "Kindled" : (u->connected ? "Kindling..." : "Not connected");
    else if (u->type == U_CACHE) st = "Reach it with the network";
    else if (u->state != US_IDLE) st = "In flight";
    else if (!u->complete) { snprintf(sb, sizeof(sb), "Building  %d%%", (int)(100 * u->built / fmaxf(1, d->cost))); st = sb; }
    else if (!u->enabled) st = "Disabled";
    else if (!u->connected && u->type != U_LANTERN) st = "Not connected";
    else st = "Online";
    Txt(st, x + 74 * U, y + 26 * U, 17 * U, (!u->connected && u->type != U_LANTERN && u->type != U_CACHE) ? UI_WARN : UI_TEXT);
    float by = y + 50 * U;
    if (d->cat != CAT_NEUTRAL) { Bar(x + 74 * U, by, 180 * U, 6 * U, u->hp / d->hp, u->hp < d->hp * 0.35f ? UI_WARN : UI_GOOD); by += 10 * U; }
    if (d->ammoMax > 0 && u->complete) { Bar(x + 74 * U, by, 180 * U, 6 * U, u->ammo / d->ammoMax, d->ammoType == AM_LUMEN ? UI_GOLDC : UI_ACC); by += 10 * U; }
    if (u->type == U_LANTERN) {
        snprintf(sb, sizeof(sb), "Packets  %.0f/s    Network %d", 14.0f, 0);
        int conn = 0; for (int i = 0; i < G.unitHi; i++) if (G.units[i].alive && G.units[i].connected) conn++;
        snprintf(sb, sizeof(sb), "Connected structures: %d", conn - 1);
        Txt(sb, x, y + 72 * U, 16 * U, UI_DIM);
    } else if (u->type == U_UPLINK && u->complete) {
        snprintf(sb, sizeof(sb), "Lance charge %d%%", (int)(100 * u->ammo / d->ammoMax));
        Txt(sb, x, y + 72 * U, 16 * U, u->ammo >= d->ammoMax - 0.01f ? UI_GOOD : UI_DIM);
    } else if (u->type == U_BEACON) {
        snprintf(sb, sizeof(sb), "Light  %d / %d", (int)u->built, (int)d->cost);
        Txt(sb, x, y + 72 * U, 16 * U, UI_GOLDC);
    } else {
        TxtWrap(d->desc, (Rectangle){x, y + 70 * U, r_info.width - 20 * U, 40 * U}, 15 * U, UI_DIM);
    }
    float bw = 76 * U, bh = 28 * U, bx = x, byy = r_info.y + r_info.height - bh - 10 * U;
    if (u->type == U_LANTERN) {
        if (Btn((Rectangle){bx, byy, bw * 1.4f, bh}, "Fly  (M)", u->state == US_IDLE, g_tool == TOOL_LANTERN, 16 * U)) DoAction(g_selected, 0);
        return;
    }
    if (d->cat == CAT_NEUTRAL) return;
    if (d->movable) { if (Btn((Rectangle){bx, byy, bw, bh}, "Move (M)", u->state == US_IDLE, g_tool == TOOL_MOVE, 15 * U)) DoAction(g_selected, 0); bx += bw + 6 * U; }
    if (Btn((Rectangle){bx, byy, bw, bh}, u->enabled ? "Off (O)" : "On (O)", true, !u->enabled, 15 * U)) DoAction(g_selected, 1);
    bx += bw + 6 * U;
    if (u->type == U_AERIE || u->type == U_COLOSSUS) {
        if (Btn((Rectangle){bx, byy, bw, bh}, "Target", u->complete, g_tool == TOOL_TARGET, 15 * U)) DoAction(g_selected, 3);
        bx += bw + 6 * U;
        if (u->ftx >= 0 && Btn((Rectangle){bx - bw - 6 * U, byy - bh - 6 * U, bw, bh}, "Clear", true, false, 15 * U)) DoAction(g_selected, 4);
    }
    if (u->type == U_UPLINK) {
        bool ready = u->complete && u->ammo >= d->ammoMax - 0.01f;
        if (Btn((Rectangle){bx, byy, bw, bh}, "FIRE", ready, g_tool == TOOL_TARGET, 15 * U)) DoAction(g_selected, 3);
        bx += bw + 6 * U;
    }
    if (Btn((Rectangle){r_info.x + r_info.width - 10 * U - bw * 0.9f, byy, bw * 0.9f, bh}, "Destroy", true, false, 15 * U)) DoAction(g_selected, 2);
}

static void DrawMinimap(void) {
    Panel((Rectangle){r_mini.x - 4, r_mini.y - 4, r_mini.width + 8, r_mini.height + 8});
    float sc = fminf(r_mini.width / G.w, r_mini.height / G.h);
    float mw = G.w * sc, mh = G.h * sc;
    float ox = r_mini.x + (r_mini.width - mw) / 2, oy = r_mini.y + (r_mini.height - mh) / 2;
    DrawTexturePro(g_minimap, (Rectangle){0, 0, (float)G.w, (float)G.h}, (Rectangle){ox, oy, mw, mh}, (Vector2){0, 0}, 0, WHITE);
    for (int e = 0; e < G.enemyCount; e++) {
        Enemy *en = &G.enemies[e];
        if (!en->alive) continue;
        Color c = en->sealed ? (Color){120, 120, 120, 255} : (en->type == E_VENT ? (Color){230, 90, 255, 255} : (Color){255, 70, 120, 255});
        DrawRectangle((int)(ox + (en->x + 0.5f) * sc - 2), (int)(oy + (en->y + 0.5f) * sc - 2), 5, 5, c);
    }
    for (int i = 0; i < G.unitHi; i++) {
        Unit *u = &G.units[i];
        if (!u->alive) continue;
        Vector2 c = UnitCenter(u);
        Color col = u->type == U_LANTERN ? UI_GOLDC : (u->type == U_BEACON ? (u->complete ? UI_GOLDC : (Color){150, 140, 120, 255}) : (u->type == U_CACHE ? (Color){120, 255, 220, 255} : (u->connected ? (Color){200, 240, 255, 255} : UI_WARN)));
        int s = u->type == U_LANTERN ? 6 : 3;
        DrawRectangle((int)(ox + c.x * sc - s / 2), (int)(oy + c.y * sc - s / 2), s, s, col);
    }
    Vector2 ct = {ox + g_cam.target.x * sc, oy + g_cam.target.z * sc};
    float fov = (C.dist * 0.55f) * sc;
    DrawRectangleLinesEx((Rectangle){ct.x - fov, ct.y - fov * 0.6f, fov * 2, fov * 1.2f}, 1, Fade(WHITE, 0.6f));
    Vector2 m = GetMousePosition();
    Rectangle mr = {ox, oy, mw, mh};
    if (CheckCollisionPointRec(m, mr) && IsMouseButtonDown(MOUSE_BUTTON_LEFT) && !s_boxing) {
        CamFocus((m.x - ox) / sc, (m.y - oy) / sc);
        s_clickUsed = true;
    }
}

static void DrawFloatingBars(void) {
    Vector3 fwd = Vector3Normalize(Vector3Subtract(g_cam.target, g_cam.position));
    for (int i = 0; i < G.unitHi; i++) {
        Unit *u = &G.units[i];
        if (!u->alive) continue;
        const UnitDef *d = &UDEF[u->type];
        bool show = !u->complete || u->hp < d->hp - 0.5f || u->sel || i == s_hoverUnit;
        if (u->type == U_CACHE) show = i == s_hoverUnit;
        if (u->type == U_BEACON) show = !u->complete || i == s_hoverUnit;
        if (!show) continue;
        Vector3 p = UnitPort(u);
        p.y += 0.7f;
        Vector3 dv = Vector3Subtract(p, g_cam.position);
        if (Vector3DotProduct(dv, fwd) < 1) continue;
        float dist = Vector3Length(dv);
        if (dist > 160) continue;
        Vector2 sp = GetWorldToScreen(p, g_cam);
        float w = Clampf(900.0f / dist, 18, 60) * U * (d->size >= 3 ? 1.3f : 1.0f);
        float h = 4 * U;
        float y = sp.y;
        if (!u->complete && d->cat != CAT_NEUTRAL) { Bar(sp.x - w / 2, y, w, h, u->built / fmaxf(1, d->cost), (Color){120, 220, 255, 255}); y += h + 2; }
        if (u->type == U_BEACON && !u->complete) { Bar(sp.x - w / 2, y, w, h, u->built / d->cost, UI_GOLDC); y += h + 2; }
        if (d->cat != CAT_NEUTRAL && u->hp < d->hp - 0.5f) { Bar(sp.x - w / 2, y, w, h, u->hp / d->hp, u->hp < d->hp * 0.35f ? UI_WARN : UI_GOOD); y += h + 2; }
        if ((u->sel || i == s_hoverUnit) && d->ammoMax > 0 && u->complete) { Bar(sp.x - w / 2, y, w, h, u->ammo / d->ammoMax, d->ammoType == AM_LUMEN ? UI_GOLDC : (Color){255, 230, 120, 255}); y += h + 2; }
        if (i == s_hoverUnit && !u->sel) TxtC(d->name, sp.x, sp.y - 18 * U, 15 * U, UI_TEXT);
        if (!u->connected && u->type != U_LANTERN && u->type != U_CACHE && u->state == US_IDLE && d->cat != CAT_NEUTRAL) {
            float a = 0.5f + 0.5f * sinf(g_wallTime * 5);
            DrawCircle((int)sp.x, (int)(sp.y - 10 * U), 5 * U, Fade(UI_WARN, a));
        }
    }
}

static void DrawNotes(void) {
    float W = (float)GetScreenWidth();
    float y = r_top.height + 14 * U;
    for (int i = 0; i < 6; i++) {
        Note *n = &s_notes[i];
        if (n->t <= 0) continue;
        n->t -= GetFrameTime();
        float a = Clampf(n->t, 0, 1);
        float w = TxtW(n->text, 19 * U) + 24 * U;
        Rectangle r = {W / 2 - w / 2, y, w, 28 * U};
        DrawRectangleRounded(r, 0.4f, 6, Fade(UI_BG, a));
        TxtC(n->text, W / 2, y + 4 * U, 19 * U, Fade(UI_TEXT, a));
        y += 32 * U;
    }
}

static void DrawDevPanel(void) {
    Panel(r_dev);
    Txt("DEV  2323", r_dev.x + 10 * U, r_dev.y + 6 * U, 16 * U, UI_VIO);
    float x = r_dev.x + 10 * U, y = r_dev.y + 30 * U, w = r_dev.width - 20 * U, h = 28 * U;
    if (Btn((Rectangle){x, y, w, h}, "Fill resources", true, false, 15 * U)) { G.energy = G.energyMax + 2000; G.ore_ = G.oreMax + 1000; G.lumen = G.lumenMax + 1000; }
    y += h + 5 * U;
    if (Btn((Rectangle){x, y, w, h}, g_instant ? "Instant build: ON" : "Instant build: OFF", true, g_instant, 15 * U)) g_instant = !g_instant;
    y += h + 5 * U;
    if (Btn((Rectangle){x, y, w, h}, g_god ? "Invulnerable: ON" : "Invulnerable: OFF", true, g_god, 15 * U)) g_god = !g_god;
    y += h + 5 * U;
    if (Btn((Rectangle){x, y, w, h}, "Clear all gloam", true, false, 15 * U)) { for (int i = 0; i < G.w * G.h; i++) if (G.fl[i] > 0) G.fl[i] = 0; }
    y += h + 5 * U;
    if (Btn((Rectangle){x, y, w, h}, "Seal everything", true, false, 15 * U)) {
        for (int e = 0; e < G.enemyCount; e++) SeverEnemy(e);
        for (int i = 0; i < G.unitHi; i++) { Unit *u = &G.units[i]; if (u->alive && u->type == U_BEACON) { u->complete = 1; u->built = UDEF[U_BEACON].cost; } }
    }
    y += h + 5 * U;
    if (Btn((Rectangle){x, y, w, h}, "Unlock all worlds", true, false, 15 * U)) { PR.unlocked = MISSION_COUNT; ProgressSave(); Notify("All worlds unlocked"); }
    y += h + 5 * U;
    r_dev.height = y - r_dev.y + 4 * U;
}

/* ---------- modal panels ---------- */

static bool SettingsPanel(Rectangle r) {
    Panel(r);
    BigC("SETTINGS", r.x + r.width / 2, r.y + 14 * U, 40 * U, UI_TEXT);
    float x = r.x + 30 * U, w = r.width - 60 * U, y = r.y + 76 * U, h = 30 * U;
    bool changed = false;
    changed |= Slider((Rectangle){x, y, w, h}, &S.master, "Master volume"); y += h + 8 * U;
    changed |= Slider((Rectangle){x, y, w, h}, &S.music, "Music"); y += h + 8 * U;
    changed |= Slider((Rectangle){x, y, w, h}, &S.sfx, "Sound effects"); y += h + 8 * U;
    float cs = (S.camSpeed - 0.3f) / 1.7f;
    if (Slider((Rectangle){x, y, w, h}, &cs, "Camera speed")) { S.camSpeed = 0.3f + cs * 1.7f; changed = true; }
    y += h + 14 * U;
    changed |= Toggle((Rectangle){x, y, w, h}, "Shadows", &S.shadows); y += h + 6 * U;
    changed |= Toggle((Rectangle){x, y, w, h}, "Bloom & glow", &S.bloom); y += h + 6 * U;
    changed |= Toggle((Rectangle){x, y, w, h}, "Ground grid", &S.grid); y += h + 6 * U;
    changed |= Toggle((Rectangle){x, y, w, h}, "Edge scrolling", &S.edgePan); y += h + 6 * U;
    if (Toggle((Rectangle){x, y, w, h}, "Fullscreen", &S.fullscreen)) {
        changed = true;
        if (S.fullscreen != IsWindowFullscreen()) {
            if (S.fullscreen) { int mon = GetCurrentMonitor(); SetWindowSize(GetMonitorWidth(mon), GetMonitorHeight(mon)); ToggleFullscreen(); }
            else { ToggleFullscreen(); SetWindowSize(1600, 900); }
        }
    }
    y += h + 10 * U;
    static const char *dn[3] = {"Relaxed", "Standard", "Brutal"};
    int dd = Selector((Rectangle){x, y, w, h}, "Difficulty (next world)", dn[S.difficulty]);
    if (dd) { S.difficulty = (S.difficulty + dd + 3) % 3; changed = true; }
    y += h + 18 * U;
    if (changed) SettingsSave();
    return Btn((Rectangle){r.x + r.width / 2 - 80 * U, r.y + r.height - 50 * U, 160 * U, 36 * U}, "Back", true, false, 19 * U);
}

static int SlotsPanel(Rectangle r, bool saving) {
    Panel(r);
    BigC(saving ? "SAVE" : "LOAD", r.x + r.width / 2, r.y + 14 * U, 40 * U, UI_TEXT);
    float y = r.y + 76 * U;
    int res = -2;
    for (int s = 0; s < 5; s++) {
        char info[128], label[160];
        bool has = SaveSlotInfo(s, info, sizeof(info));
        snprintf(label, sizeof(label), "%s  %s", s == 0 ? "Quick" : TextFormat("Slot %d", s), has ? info : "- empty -");
        if (Btn((Rectangle){r.x + 30 * U, y, r.width - 60 * U, 40 * U}, label, saving || has, false, 17 * U)) res = s;
        y += 48 * U;
    }
    if (Btn((Rectangle){r.x + r.width / 2 - 80 * U, r.y + r.height - 50 * U, 160 * U, 36 * U}, "Back", true, false, 19 * U)) res = -1;
    return res;
}

static void DimScreen(float a) { DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, a)); }

static void DrawModals(void) {
    float W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
    if (G.status != 0 && s_modal != MD_END && G.statusT > 1.2f) { s_modal = MD_END; }
    switch (s_modal) {
    case MD_BRIEF: {
        DimScreen(0.55f);
        Rectangle r = {W / 2 - 330 * U, H / 2 - 250 * U, 660 * U, 500 * U};
        Panel(r);
        Txt(G.missionId >= 0 ? TextFormat("WORLD %d", G.missionId + 1) : "SKIRMISH", r.x + 30 * U, r.y + 22 * U, 17 * U, UI_DIM);
        DrawTextEx(g_fontBig, G.md.name, (Vector2){r.x + 28 * U, r.y + 40 * U}, 48 * U, 3 * U, UI_TEXT);
        Txt(G.md.sub, r.x + 30 * U, r.y + 94 * U, 19 * U, UI_ACC);
        float hh = TxtWrap(G.md.brief, (Rectangle){r.x + 30 * U, r.y + 130 * U, r.width - 60 * U, 200 * U}, 19 * U, UI_TEXT);
        float y = r.y + 140 * U + hh;
        Txt("TIP", r.x + 30 * U, y, 15 * U, UI_GOLDC);
        hh = TxtWrap(G.md.tip, (Rectangle){r.x + 70 * U, y, r.width - 100 * U, 80 * U}, 17 * U, UI_GOLDC);
        y += hh + 14 * U;
        for (int i = 0; i < 5; i++) {
            bool d, e;
            const char *s = ObjectiveLine(i, &d, &e);
            if (!e) continue;
            Txt(TextFormat("-  %s", s), r.x + 30 * U, y, 18 * U, UI_TEXT);
            y += 24 * U;
        }
        if (Btn((Rectangle){r.x + r.width / 2 - 90 * U, r.y + r.height - 60 * U, 180 * U, 42 * U}, "Begin", true, true, 22 * U) || IsKeyPressed(KEY_ENTER)) { s_modal = MD_NONE; g_paused = false; }
    } break;
    case MD_PAUSE: {
        DimScreen(0.5f);
        Rectangle r = {W / 2 - 170 * U, H / 2 - 210 * U, 340 * U, 420 * U};
        Panel(r);
        BigC("PAUSED", W / 2, r.y + 16 * U, 40 * U, UI_TEXT);
        float y = r.y + 80 * U, bw = 240 * U, bh = 40 * U, bx = W / 2 - bw / 2;
        if (Btn((Rectangle){bx, y, bw, bh}, "Resume", true, false, 20 * U) || EscNow()) s_modal = MD_NONE;
        y += bh + 8 * U;
        if (Btn((Rectangle){bx, y, bw, bh}, "Save", G.status == 0, false, 20 * U)) s_modal = MD_SAVE;
        y += bh + 8 * U;
        if (Btn((Rectangle){bx, y, bw, bh}, "Load", true, false, 20 * U)) s_modal = MD_LOAD;
        y += bh + 8 * U;
        if (Btn((Rectangle){bx, y, bw, bh}, "Settings", true, false, 20 * U)) s_modal = MD_SETTINGS;
        y += bh + 8 * U;
        if (Btn((Rectangle){bx, y, bw, bh}, "Restart world", true, false, 20 * U)) {
            if (G.missionId >= 0) StartMission(G.missionId); else { MissionDef m = G.md; AutoSaveClear(); StartSkirmish(&m); }
            s_modal = MD_BRIEF; g_paused = true;
        }
        y += bh + 8 * U;
        if (Btn((Rectangle){bx, y, bw, bh}, "Quit to title", true, false, 20 * U)) { if (G.status == 0) AutoSave(); s_modal = MD_NONE; g_screen = SCR_TITLE; extern void TitleEnter(void); TitleEnter(); }
    } break;
    case MD_SAVE:
    case MD_LOAD: {
        DimScreen(0.5f);
        Rectangle r = {W / 2 - 260 * U, H / 2 - 220 * U, 520 * U, 440 * U};
        int s = SlotsPanel(r, s_modal == MD_SAVE);
        if (s == -1 || EscNow()) s_modal = MD_PAUSE;
        else if (s >= 0) {
            if (s_modal == MD_SAVE) { if (SaveGame(s)) Notify("Saved"); else Notify("Save failed"); s_modal = MD_PAUSE; }
            else { if (LoadGame(s)) { Notify("Loaded"); s_modal = MD_NONE; } else Notify("Load failed"); }
        }
    } break;
    case MD_SETTINGS: {
        DimScreen(0.5f);
        Rectangle r = {W / 2 - 280 * U, H / 2 - 330 * U, 560 * U, 660 * U};
        if (SettingsPanel(r) || EscNow()) s_modal = MD_PAUSE;
    } break;
    case MD_HELP: {
        DimScreen(0.6f);
        Rectangle r = {W / 2 - 360 * U, H / 2 - 290 * U, 720 * U, 580 * U};
        Panel(r);
        BigC("CONTROLS", W / 2, r.y + 14 * U, 40 * U, UI_TEXT);
        const char *lines[] = {
            "WASD / arrows  pan        Q / E  rotate        R / F  tilt        Wheel  zoom",
            "Right-drag or middle-drag  orbit camera        Space  jump to the Lantern",
            "Left-click  select / place        Drag  box-select weapons        Shift  add to selection",
            "Right-click  move selected weapons / set target / cancel tool",
            "1-6  network & power        Z X C V B N  weapons & Shaper        F G H J  special",
            "M  move or fly selected        O  toggle on/off        Delete  destroy selected",
            "T  terraform brush        [ ]  brush height        Alt+click  sample height",
            "P  pause        - / =  game speed        Tab  1x / 3x        F5 / F9  quick save / load",
            "",
            "Gloam damages anything it touches. Packets travel from the Lantern along the network,",
            "building structures and refilling ammo. Seal vents with Severers to win.",
        };
        float y = r.y + 80 * U;
        for (int i = 0; i < (int)(sizeof(lines) / sizeof(lines[0])); i++) { Txt(lines[i], r.x + 30 * U, y, 17 * U, i >= 9 ? UI_ACC : UI_TEXT); y += 30 * U; }
        if (Btn((Rectangle){W / 2 - 80 * U, r.y + r.height - 54 * U, 160 * U, 38 * U}, "Close", true, false, 19 * U) || EscNow()) s_modal = MD_NONE;
    } break;
    case MD_END: {
        DimScreen(0.45f);
        Rectangle r = {W / 2 - 300 * U, H / 2 - 220 * U, 600 * U, 440 * U};
        Panel(r);
        bool won = G.status == 1;
        BigC(won ? "WORLD CLEANSED" : "THE LANTERN HAS FALLEN", W / 2, r.y + 26 * U, 44 * U, won ? UI_GOLDC : UI_WARN);
        int t = (int)G.time;
        float y = r.y + 110 * U;
        const char *rows[5][2] = {
            {"Time", TextFormat("%d:%02d", t / 60, t % 60)},
            {"Gloam dissolved", TextFormat("%d", (int)G.gloamKilled)},
            {"Structures built", TextFormat("%d", G.built)},
            {"Structures lost", TextFormat("%d", G.lost)},
            {"Vents sealed", TextFormat("%d", G.sealedCount)},
        };
        for (int i = 0; i < 5; i++) {
            Txt(rows[i][0], r.x + 80 * U, y, 20 * U, UI_DIM);
            char tmp[64]; snprintf(tmp, sizeof(tmp), "%s", rows[i][1]);
            TxtR(tmp, r.x + r.width - 80 * U, y, 20 * U, UI_TEXT);
            y += 32 * U;
        }
        float bw = 160 * U, bh = 42 * U, by = r.y + r.height - 66 * U;
        if (won && G.missionId >= 0 && G.missionId + 1 < MISSION_COUNT) {
            if (Btn((Rectangle){W / 2 - bw * 1.5f - 10 * U, by, bw, bh}, "Next world", true, true, 20 * U)) { StartMission(G.missionId + 1); s_modal = MD_BRIEF; g_paused = true; break; }
        } else if (!won) {
            if (Btn((Rectangle){W / 2 - bw * 1.5f - 10 * U, by, bw, bh}, "Retry", true, true, 20 * U)) {
                if (G.missionId >= 0) StartMission(G.missionId); else { MissionDef m = G.md; AutoSaveClear(); StartSkirmish(&m); }
                s_modal = MD_BRIEF; g_paused = true; break;
            }
        }
        if (Btn((Rectangle){W / 2 - bw / 2, by, bw, bh}, "Keep watching", G.status == 1, false, 20 * U)) { s_modal = MD_NONE; G.statusT = -1e9f; }
        if (Btn((Rectangle){W / 2 + bw / 2 + 10 * U, by, bw, bh}, "Title", true, false, 20 * U)) { s_modal = MD_NONE; g_screen = SCR_TITLE; extern void TitleEnter(void); TitleEnter(); }
    } break;
    default: break;
    }
}

void UiGame(void) {
    s_clickUsed = s_clickUsed && false;
    DrawFloatingBars();
    if (s_boxing) {
        Vector2 m = GetMousePosition();
        Rectangle b = {fminf(m.x, s_boxStart.x), fminf(m.y, s_boxStart.y), fabsf(m.x - s_boxStart.x), fabsf(m.y - s_boxStart.y)};
        DrawRectangleRec(b, (Color){100, 220, 255, 30});
        DrawRectangleLinesEx(b, 1, UI_ACC);
    }
    DrawTopBar();
    if (!s_modal || s_modal == MD_BRIEF) {
        DrawObjectives();
        DrawBuildBar();
        DrawInfo();
        DrawMinimap();
        if (g_devMode) DrawDevPanel();
    }
    DrawNotes();
    if (g_paused && !s_modal) {
        float W = (float)GetScreenWidth();
        BigC("PAUSED", W / 2, r_top.height + 60 * U, 36 * U, Fade(UI_TEXT, 0.8f));
    }
    if (g_tool == TOOL_PLACE && g_hoverValid && !g_placeOk && !s_overUi) {
        Vector2 m = GetMousePosition();
        const char *why = G.ore_ < UDEF[g_placeType].oreCost ? "Not enough ore" : s_why;
        Txt(why, m.x + 18, m.y + 10, 16 * U, UI_WARN);
    }
    if (g_tool == TOOL_TARGET) { Vector2 m = GetMousePosition(); Txt("Pick a target", m.x + 18, m.y + 10, 16 * U, UI_WARN); }
    if (g_tool == TOOL_LANTERN) { Vector2 m = GetMousePosition(); Txt("Pick a landing site", m.x + 18, m.y + 10, 16 * U, UI_ACC); }
    if (g_tool == TOOL_TERRA && g_hoverValid && !s_overUi) {
        Vector2 m = GetMousePosition();
        Txt(TextFormat("height %d -> %d", G.hgt[Idx(g_hoverX, g_hoverY)], g_terraLevel), m.x + 18, m.y + 10, 16 * U, (Color){150, 255, 210, 255});
    }
    if (G.units[G.lantern].alive && G.units[G.lantern].hurtT < 0.5f && G.status == 0) {
        float a = 0.4f + 0.4f * sinf(g_wallTime * 10);
        float W = (float)GetScreenWidth();
        TxtC("THE LANTERN IS UNDER ATTACK", W / 2, r_top.height + 4 * U + 170 * U, 22 * U, Fade(UI_WARN, a));
    }
    DrawModals();
}

/* ---------- title & menus ---------- */

static void Logo(float cx, float y, float sz) {
    float t = g_wallTime;
    for (int i = 4; i >= 1; i--) {
        Color c = {(unsigned char)(120), (unsigned char)(60 + i * 10), (unsigned char)(255), (unsigned char)(28 + 6 * sinf(t + i))};
        BigC("GLOAM", cx + i * 0.6f, y + i * 0.6f, sz + i * 2.5f, c);
    }
    BigC("GLOAM", cx, y, sz, (Color){235, 228, 255, 255});
    TxtC("HOLD  THE  LIGHT", cx, y + sz * 0.98f, sz * 0.22f, (Color){255, 205, 120, 230});
}

static void Footer(void) {
    float H = (float)GetScreenHeight(), W = (float)GetScreenWidth();
    char b[200];
    snprintf(b, sizeof(b), "v%s   %s", GAME_VERSION, UpdaterMessage());
    Txt(b, 14 * U, H - 26 * U, 15 * U, UI_DIM);
    if (g_nowPlaying && g_nowPlaying[0]) TxtR(TextFormat("Now playing: %s", g_nowPlaying), W - 14 * U, H - 26 * U, 15 * U, UI_DIM);
}

static void TitleMain(void) {
    float W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
    DrawRectangleGradientH(0, 0, (int)(W * 0.45f), (int)H, Fade(BLACK, 0.65f), Fade(BLACK, 0.0f));
    Logo(W * 0.22f, H * 0.14f, 120 * U);
    float bw = 280 * U, bh = 46 * U, x = W * 0.22f - bw / 2, y = H * 0.42f;
    int next = 0;
    for (int i = 0; i < MISSION_COUNT; i++) if (!PR.done[i]) { next = i; break; }
    if (next >= PR.unlocked) next = PR.unlocked - 1;
    if (next < 0) next = 0;
    bool any = false; for (int i = 0; i < MISSION_COUNT; i++) any |= PR.done[i];
    static char resumeInfo[128];
    static float resumeChk = 0;
    static bool hasResume = false;
    resumeChk -= GetFrameTime();
    if (resumeChk <= 0) { hasResume = SaveSlotInfo(AUTOSAVE_SLOT, resumeInfo, sizeof(resumeInfo)); resumeChk = 1.0f; }
    if (hasResume) {
        char lbl[160];
        char *paren = strstr(resumeInfo, "   (");
        int n = paren ? (int)(paren - resumeInfo) : (int)strlen(resumeInfo);
        snprintf(lbl, sizeof(lbl), "Resume: %.*s", n, resumeInfo);
        if (Btn((Rectangle){x, y, bw, bh}, lbl, true, true, 20 * U)) { if (!LoadGame(AUTOSAVE_SLOT)) { hasResume = false; Notify("Couldn't load the autosave"); } }
        y += bh + 10 * U;
    }
    if (Btn((Rectangle){x, y, bw, bh}, any ? TextFormat("Next world: %s", MISSIONS[next].name) : "New campaign", true, !hasResume, 21 * U)) { StartMission(next); g_screen = SCR_GAME; UiOpenBriefing(); }
    y += bh + 10 * U;
    if (Btn((Rectangle){x, y, bw, bh}, "Campaign", true, false, 21 * U)) { g_screen = SCR_CAMPAIGN; s_selMission = next; }
    y += bh + 10 * U;
    if (Btn((Rectangle){x, y, bw, bh}, "Skirmish", true, false, 21 * U)) g_screen = SCR_SKIRMISH;
    y += bh + 10 * U;
    if (Btn((Rectangle){x, y, bw, bh}, "Load game", true, false, 21 * U)) g_screen = SCR_LOAD;
    y += bh + 10 * U;
    if (Btn((Rectangle){x, y, bw, bh}, "Settings", true, false, 21 * U)) g_screen = SCR_SETTINGS;
    y += bh + 10 * U;
    if (Btn((Rectangle){x, y, bw, bh}, "Credits", true, false, 21 * U)) { g_screen = SCR_CREDITS; s_scroll = 0; }
    y += bh + 10 * U;
    if (Btn((Rectangle){x, y, bw, bh}, "Quit", true, false, 21 * U)) { extern bool g_quit; g_quit = true; }
    (void)s_titleMenuSel;
}

static void TitleCampaign(void) {
    float W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
    DimScreen(0.35f);
    Rectangle l = {40 * U, 80 * U, 360 * U, H - 160 * U};
    Panel(l);
    Txt("CAMPAIGN", l.x + 20 * U, l.y + 12 * U, 20 * U, UI_DIM);
    float y = l.y + 44 * U, bh = (l.height - 60 * U) / MISSION_COUNT - 4 * U;
    if (bh > 44 * U) bh = 44 * U;
    for (int i = 0; i < MISSION_COUNT; i++) {
        bool open = i < PR.unlocked || g_devMode;
        char lb[96];
        snprintf(lb, sizeof(lb), "%2d   %s%s", i + 1, open ? MISSIONS[i].name : "Locked", PR.done[i] ? "   *" : "");
        Rectangle r = {l.x + 16 * U, y, l.width - 32 * U, bh};
        if (Btn(r, lb, open, s_selMission == i, 18 * U)) s_selMission = i;
        y += bh + 4 * U;
    }
    Rectangle d = {l.x + l.width + 24 * U, 80 * U, W - l.width - 100 * U, H - 160 * U};
    Panel(d);
    const MissionDef *m = &MISSIONS[s_selMission];
    Txt(TextFormat("WORLD %d   %s", s_selMission + 1, m->sub), d.x + 30 * U, d.y + 22 * U, 18 * U, UI_DIM);
    DrawTextEx(g_fontBig, m->name, (Vector2){d.x + 28 * U, d.y + 44 * U}, 56 * U, 3 * U, UI_TEXT);
    float hh = TxtWrap(m->brief, (Rectangle){d.x + 30 * U, d.y + 120 * U, d.width - 60 * U, 200 * U}, 20 * U, UI_TEXT);
    float yy = d.y + 136 * U + hh;
    Txt("NEW HERE", d.x + 30 * U, yy, 15 * U, UI_GOLDC);
    yy += 22 * U;
    float xx = d.x + 30 * U;
    uint32_t prev = s_selMission > 0 ? MISSIONS[s_selMission - 1].unlock : 0;
    for (int t = U_LINK; t < U_BEACON; t++) {
        if (!((m->unlock >> t) & 1u) || ((prev >> t) & 1u)) continue;
        if (s_iconsOk) DrawTexturePro(s_icons[t], (Rectangle){0, 0, 96, 96}, (Rectangle){xx, yy, 64 * U, 64 * U}, (Vector2){0, 0}, 0, WHITE);
        TxtC(UDEF[t].name, xx + 32 * U, yy + 66 * U, 15 * U, UI_TEXT);
        xx += 90 * U;
    }
    yy += 100 * U;
    if (PR.best[s_selMission] > 0) { int t = (int)PR.best[s_selMission]; Txt(TextFormat("Best time  %d:%02d", t / 60, t % 60), d.x + 30 * U, yy, 18 * U, UI_GOOD); }
    bool open = s_selMission < PR.unlocked || g_devMode;
    if (Btn((Rectangle){d.x + d.width - 230 * U, d.y + d.height - 70 * U, 200 * U, 48 * U}, "Launch", open, true, 22 * U)) { StartMission(s_selMission); g_screen = SCR_GAME; UiOpenBriefing(); }
    if (Btn((Rectangle){d.x + 30 * U, d.y + d.height - 70 * U, 140 * U, 48 * U}, "Back", true, false, 20 * U) || EscNow()) g_screen = SCR_TITLE;
}

static void TitleSkirmish(void) {
    float W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
    DimScreen(0.35f);
    Rectangle r = {W / 2 - 330 * U, H / 2 - 300 * U, 660 * U, 600 * U};
    Panel(r);
    BigC("SKIRMISH", W / 2, r.y + 14 * U, 42 * U, UI_TEXT);
    static const char *sizes[3] = {"Small", "Medium", "Large"};
    static const char *styles[ST_COUNT] = {"Highlands", "Canyons", "Islands", "Mesas", "River valley", "Crater"};
    static const char *themes[TH_COUNT] = {"Verdant", "Dust", "Frost", "Ember", "Abyss"};
    static const char *ints[3] = {"Calm", "Steady", "Fierce"};
    static const char *objs[5] = {"Seal vents", "Seal + light Beacons", "Seal + destroy nests", "Hold out 15 minutes", "Everything"};
    float x = r.x + 40 * U, w = r.width - 80 * U, y = r.y + 80 * U, h = 32 * U;
    int d;
    if ((d = Selector((Rectangle){x, y, w, h}, "World size", sizes[sk_size]))) sk_size = (sk_size + d + 3) % 3;
    y += h + 10 * U;
    if ((d = Selector((Rectangle){x, y, w, h}, "Terrain", styles[sk_style]))) sk_style = (sk_style + d + ST_COUNT) % ST_COUNT;
    y += h + 10 * U;
    if ((d = Selector((Rectangle){x, y, w, h}, "Look", themes[sk_theme]))) sk_theme = (sk_theme + d + TH_COUNT) % TH_COUNT;
    y += h + 10 * U;
    if ((d = Selector((Rectangle){x, y, w, h}, "Vents", TextFormat("%d", sk_vents)))) sk_vents = (int)Clampf(sk_vents + d, 1, 10);
    y += h + 10 * U;
    if ((d = Selector((Rectangle){x, y, w, h}, "Vent strength", ints[sk_int]))) sk_int = (sk_int + d + 3) % 3;
    y += h + 10 * U;
    if ((d = Selector((Rectangle){x, y, w, h}, "Spires", sk_spires ? "Yes" : "No"))) sk_spires = !sk_spires;
    y += h + 10 * U;
    if ((d = Selector((Rectangle){x, y, w, h}, "Hives", sk_hives ? "Yes" : "No"))) sk_hives = !sk_hives;
    y += h + 10 * U;
    if ((d = Selector((Rectangle){x, y, w, h}, "Objective", objs[sk_obj]))) sk_obj = (sk_obj + d + 5) % 5;
    y += h + 10 * U;
    if ((d = Selector((Rectangle){x, y, w, h}, "Seed", TextFormat("%u", sk_seed)))) sk_seed = (unsigned)GetRandomValue(1, 999999);
    y += h + 10 * U;
    if (Btn((Rectangle){r.x + r.width - 240 * U, r.y + r.height - 66 * U, 200 * U, 46 * U}, "Start", true, true, 22 * U)) {
        static const int om[5] = {OBJ_SEAL, OBJ_SEAL | OBJ_KINDLE, OBJ_SEAL | OBJ_PURGE, OBJ_SURVIVE, OBJ_SEAL | OBJ_KINDLE | OBJ_PURGE};
        int o = om[sk_obj];
        bool sp = sk_spires || (o & OBJ_PURGE);
        MissionDef m = SkirmishDef(sk_size, sk_style, sk_theme, sk_vents, sk_int, sp, sk_hives, o, sk_seed);
        AutoSaveClear();
        StartSkirmish(&m);
        g_screen = SCR_GAME;
        UiOpenBriefing();
    }
    if (Btn((Rectangle){r.x + 40 * U, r.y + r.height - 66 * U, 140 * U, 46 * U}, "Back", true, false, 20 * U) || EscNow()) g_screen = SCR_TITLE;
}

static void TitleCredits(void) {
    float W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
    DimScreen(0.55f);
    Rectangle r = {W / 2 - 380 * U, 60 * U, 760 * U, H - 120 * U};
    Panel(r);
    BigC("CREDITS", W / 2, r.y + 14 * U, 42 * U, UI_TEXT);
    const char *lines[] = {
        "#GLOAM",
        "Game design, code, models and effects made for Binjin",
        "Built in C with raylib (zlib license)",
        "",
        "#MUSIC",
        "'Floating Cities', 'Dreamer', 'Deep Haze', 'Ossuary 6 - Air', 'Frozen Star' and 'Ether Vox'",
        "by Kevin MacLeod (incompetech.com) - Licensed under Creative Commons: By Attribution 4.0",
        "'Machina' by Scott Buckley - released under CC-BY 4.0. www.scottbuckley.com.au",
        "'Space' by Alexandr Zhelanov - CC-BY 3.0 - soundcloud.com/alexandr-zhelanov",
        "'Another Space Background Track' and 'Galactic Temple' by yd - CC0",
        "'Calm Ambient 1 (Synthwave 4k)' by cynicmusic - CC0",
        "'Singularity' by Vitalezzz - CC0",
        "'Pondering the Cosmos' by Ruskerdax - CC0",
        "",
        "#SOUND",
        "Sci-fi Sounds, Interface Sounds and Digital SFX by Kenney (www.kenney.nl) - CC0",
        "",
        "#TYPE",
        "Rajdhani by Indian Type Foundry - SIL Open Font License 1.1",
        "",
        "#THANKS",
        "To everyone who shares their work under open licenses.",
    };
    float y = r.y + 80 * U;
    for (int i = 0; i < (int)(sizeof(lines) / sizeof(lines[0])); i++) {
        const char *s = lines[i];
        if (s[0] == '#') { TxtC(s + 1, W / 2, y, 18 * U, UI_GOLDC); y += 26 * U; }
        else { TxtC(s, W / 2, y, 18 * U, UI_TEXT); y += 25 * U; }
    }
    if (Btn((Rectangle){W / 2 - 80 * U, r.y + r.height - 60 * U, 160 * U, 42 * U}, "Back", true, false, 20 * U) || EscNow()) g_screen = SCR_TITLE;
}

void UiTitle(void) {
    s_escEaten = false;
    s_overUi = false;
    s_clickUsed = false;
    Layout();
    float W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
    switch (g_screen) {
    case SCR_TITLE: TitleMain(); break;
    case SCR_CAMPAIGN: TitleCampaign(); break;
    case SCR_SKIRMISH: TitleSkirmish(); break;
    case SCR_CREDITS: TitleCredits(); break;
    case SCR_SETTINGS: {
        DimScreen(0.35f);
        Rectangle r = {W / 2 - 280 * U, H / 2 - 330 * U, 560 * U, 660 * U};
        if (SettingsPanel(r) || EscNow()) g_screen = SCR_TITLE;
    } break;
    case SCR_LOAD: {
        DimScreen(0.35f);
        Rectangle r = {W / 2 - 260 * U, H / 2 - 220 * U, 520 * U, 440 * U};
        int s = SlotsPanel(r, false);
        if (s == -1 || EscNow()) g_screen = SCR_TITLE;
        else if (s >= 0 && LoadGame(s)) { g_screen = SCR_GAME; s_modal = MD_NONE; g_paused = false; }
    } break;
    default: break;
    }
    Footer();
    DrawNotes();
}

void UiResetModal(void) { s_modal = MD_NONE; }
