#include "gloam.h"

typedef struct { char path[128]; uint32_t size, crc; } ManEntry;

static volatile int s_state = UPD_IDLE;
static volatile float s_prog;
static volatile int s_pending;
static char s_msg[200] = "";
static char s_remoteVer[32] = "";
static ManEntry s_exe;
static ManEntry s_assets[48];
static int s_assetN;

static int VerNum(const char *v) {
    int a = 0, b = 0, c = 0;
    sscanf(v, "%d.%d.%d", &a, &b, &c);
    return a * 10000 + b * 100 + c;
}

int UpdaterState(void) { return s_state; }
float UpdaterProgress(void) { return s_prog; }
const char *UpdaterMessage(void) { return s_msg; }
int UpdaterAssetsPending(void) { return s_pending; }

static void ParseManifest(const char *txt) {
    s_assetN = 0;
    memset(&s_exe, 0, sizeof(s_exe));
    const char *p = txt;
    while (*p) {
        char line[300]; int n = 0;
        while (*p && *p != '\n' && n < 299) line[n++] = *p++;
        line[n] = 0;
        if (*p == '\n') p++;
        char kind[16], path[128]; unsigned size = 0, crc = 0;
        if (sscanf(line, "version %31s", s_remoteVer) == 1) continue;
        if (sscanf(line, "%15s %127s %u %x", kind, path, &size, &crc) == 4) {
            if (!strcmp(kind, "exe")) { snprintf(s_exe.path, sizeof(s_exe.path), "%s", path); s_exe.size = size; s_exe.crc = crc; }
            else if (!strcmp(kind, "asset") && s_assetN < 48) {
                ManEntry *e = &s_assets[s_assetN++];
                snprintf(e->path, sizeof(e->path), "%s", path); e->size = size; e->crc = crc;
            }
        }
    }
}

static long FileSizeOf(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    long s = ftell(f);
    fclose(f);
    return s;
}

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOGDI
#define NOUSER
#define CloseWindow CloseWindowWin
#define ShowCursor ShowCursorWin
#define Rectangle RectangleWin
#define DrawText DrawTextWin
#define DrawTextEx DrawTextExWin
#define LoadImage LoadImageWin
#define PlaySound PlaySoundWin
#include <windows.h>
#include <wininet.h>
#undef CloseWindow
#undef ShowCursor
#undef Rectangle
#undef DrawText
#undef DrawTextEx
#undef LoadImage
#undef PlaySound

static char s_base[320] = REPO_RAW;

static bool HttpGetEx(const char *url, const char *headers, bool bust, uint8_t **out, uint32_t *outLen, volatile float *prog);
static bool HttpGet(const char *url, uint8_t **out, uint32_t *outLen, volatile float *prog) { return HttpGetEx(url, NULL, false, out, outLen, prog); }

static bool HttpGetEx(const char *url, const char *headers, bool bust, uint8_t **out, uint32_t *outLen, volatile float *prog) {
    *out = NULL; *outLen = 0;
    HINTERNET net = InternetOpenA("GloamUpdater/1.0", INTERNET_OPEN_TYPE_PRECONFIG, NULL, NULL, 0);
    if (!net) return false;
    DWORD timeout = 15000;
    InternetSetOptionA(net, INTERNET_OPTION_CONNECT_TIMEOUT, &timeout, sizeof(timeout));
    InternetSetOptionA(net, INTERNET_OPTION_RECEIVE_TIMEOUT, &timeout, sizeof(timeout));
    char full[1024];
    if (bust) snprintf(full, sizeof(full), "%s%sv=%lu", url, strchr(url, '?') ? "&" : "?", (unsigned long)GetTickCount());
    else snprintf(full, sizeof(full), "%s", url);
    HINTERNET h = InternetOpenUrlA(net, full, headers, headers ? (DWORD)-1L : 0, INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_PRAGMA_NOCACHE | INTERNET_FLAG_SECURE, 0);
    if (!h) { InternetCloseHandle(net); return false; }
    DWORD status = 0, sl = sizeof(status);
    HttpQueryInfoA(h, HTTP_QUERY_STATUS_CODE | HTTP_QUERY_FLAG_NUMBER, &status, &sl, NULL);
    if (status != 200) { InternetCloseHandle(h); InternetCloseHandle(net); return false; }
    DWORD total = 0; sl = sizeof(total);
    if (!HttpQueryInfoA(h, HTTP_QUERY_CONTENT_LENGTH | HTTP_QUERY_FLAG_NUMBER, &total, &sl, NULL)) total = 0;
    uint32_t cap = total ? total + 1 : 1 << 20, len = 0;
    uint8_t *buf = (uint8_t *)malloc(cap);
    if (!buf) { InternetCloseHandle(h); InternetCloseHandle(net); return false; }
    for (;;) {
        DWORD got = 0;
        if (len + 65536 > cap) { cap = cap * 2 + 65536; uint8_t *nb = (uint8_t *)realloc(buf, cap); if (!nb) { free(buf); InternetCloseHandle(h); InternetCloseHandle(net); return false; } buf = nb; }
        if (!InternetReadFile(h, buf + len, 65536, &got)) { free(buf); InternetCloseHandle(h); InternetCloseHandle(net); return false; }
        if (got == 0) break;
        len += got;
        if (prog && total) *prog = (float)len / (float)total;
    }
    InternetCloseHandle(h);
    InternetCloseHandle(net);
    *out = buf; *outLen = len;
    return true;
}

static bool WriteFileAtomic(const char *path, const uint8_t *data, uint32_t len) {
    char tmp[1100];
    snprintf(tmp, sizeof(tmp), "%s.part", path);
    FILE *f = fopen(tmp, "wb");
    if (!f) return false;
    bool ok = fwrite(data, 1, len, f) == len;
    fclose(f);
    if (!ok) { DeleteFileA(tmp); return false; }
    return MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING) != 0;
}

static void EnsureParentDirs(const char *path) {
    char tmp[1100];
    snprintf(tmp, sizeof(tmp), "%s", path);
    for (char *p = tmp + 3; *p; p++) {
        if (*p == '/' || *p == '\\') { char c = *p; *p = 0; CreateDirectoryA(tmp, NULL); *p = c; }
    }
}

static DWORD WINAPI UpdThread(LPVOID arg) {
    (void)arg;
    s_state = UPD_CHECKING;
    snprintf(s_msg, sizeof(s_msg), "Checking for updates...");
    uint8_t *data; uint32_t len;
    if (HttpGetEx(REPO_API "commits/main", "Accept: application/vnd.github.sha\r\n", false, &data, &len, NULL)) {
        bool ok = len >= 40;
        for (int i = 0; i < 40 && ok; i++) { char ch = (char)data[i]; ok = (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f'); }
        if (ok) snprintf(s_base, sizeof(s_base), "https://raw.githubusercontent.com/" REPO_SLUG "/%.40s/release/", (const char *)data);
        free(data);
    }
    char murl[400];
    snprintf(murl, sizeof(murl), "%smanifest.txt", s_base);
    bool pinned = strcmp(s_base, REPO_RAW) != 0;
    if (!HttpGetEx(murl, NULL, !pinned, &data, &len, NULL)) {
        s_state = UPD_OFFLINE;
        snprintf(s_msg, sizeof(s_msg), "Offline - couldn't reach the update server");
        return 0;
    }
    char *txt = (char *)malloc(len + 1);
    memcpy(txt, data, len); txt[len] = 0;
    free(data);
    ParseManifest(txt);
    free(txt);
    bool newer = s_remoteVer[0] && VerNum(s_remoteVer) > VerNum(GAME_VERSION) && s_exe.size > 0;
    if (newer) {
        s_state = UPD_DOWNLOADING;
        snprintf(s_msg, sizeof(s_msg), "Downloading update v%s...", s_remoteVer);
        char url[512];
        snprintf(url, sizeof(url), "%s%s", s_base, s_exe.path);
        s_prog = 0;
        if (HttpGet(url, &data, &len, &s_prog) && len == s_exe.size && Crc32(data, len, 0) == s_exe.crc) {
            char nw[1100];
            snprintf(nw, sizeof(nw), "%s.new", g_exePath);
            if (WriteFileAtomic(nw, data, len)) {
                s_state = UPD_READY;
                snprintf(s_msg, sizeof(s_msg), "Update v%s ready", s_remoteVer);
            } else { s_state = UPD_FAILED; snprintf(s_msg, sizeof(s_msg), "Update failed: can't write next to the game"); }
            free(data);
        } else {
            if (data) free(data);
            s_state = UPD_FAILED;
            snprintf(s_msg, sizeof(s_msg), "Update download failed - will retry next launch");
        }
    } else {
        s_state = UPD_UPTODATE;
        snprintf(s_msg, sizeof(s_msg), "Up to date");
    }
    int pending = 0;
    for (int i = 0; i < s_assetN; i++) {
        char lp[1100];
        DataPath(lp, sizeof(lp), s_assets[i].path);
        if (FileSizeOf(lp) != (long)s_assets[i].size) pending++;
    }
    s_pending = pending;
    for (int i = 0; i < s_assetN; i++) {
        char lp[1100];
        DataPath(lp, sizeof(lp), s_assets[i].path);
        if (FileSizeOf(lp) == (long)s_assets[i].size) continue;
        char url[512];
        snprintf(url, sizeof(url), "%s%s", s_base, s_assets[i].path);
        if (s_state != UPD_READY) snprintf(s_msg, sizeof(s_msg), "Downloading music (%d left)", s_pending);
        if (HttpGet(url, &data, &len, NULL)) {
            if (len == s_assets[i].size && Crc32(data, len, 0) == s_assets[i].crc) {
                EnsureParentDirs(lp);
                WriteFileAtomic(lp, data, len);
            }
            free(data);
        }
        s_pending--;
    }
    if (s_state == UPD_UPTODATE) snprintf(s_msg, sizeof(s_msg), "Up to date");
    return 0;
}

void UpdaterStart(void) {
    char old[1100];
    snprintf(old, sizeof(old), "%s.old", g_exePath);
    DeleteFileA(old);
    char nw[1100];
    snprintf(nw, sizeof(nw), "%s.new", g_exePath);
    DeleteFileA(nw);
    HANDLE th = CreateThread(NULL, 0, UpdThread, NULL, 0, NULL);
    if (th) CloseHandle(th);
    else { s_state = UPD_FAILED; snprintf(s_msg, sizeof(s_msg), "Updater unavailable"); }
}

void UpdaterApplyAndRestart(void) {
    if (s_state != UPD_READY) return;
    char old[1100], nw[1100];
    snprintf(old, sizeof(old), "%s.old", g_exePath);
    snprintf(nw, sizeof(nw), "%s.new", g_exePath);
    DeleteFileA(old);
    if (!MoveFileExA(g_exePath, old, MOVEFILE_REPLACE_EXISTING)) { s_state = UPD_FAILED; snprintf(s_msg, sizeof(s_msg), "Update failed: game file is locked"); return; }
    if (!MoveFileExA(nw, g_exePath, MOVEFILE_REPLACE_EXISTING)) {
        MoveFileExA(old, g_exePath, MOVEFILE_REPLACE_EXISTING);
        s_state = UPD_FAILED; snprintf(s_msg, sizeof(s_msg), "Update failed: couldn't swap files");
        return;
    }
    STARTUPINFOA si; PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof(si)); si.cb = sizeof(si);
    memset(&pi, 0, sizeof(pi));
    char cmd[1200];
    snprintf(cmd, sizeof(cmd), "\"%s\"", g_exePath);
    if (CreateProcessA(g_exePath, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
        CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
        exit(0);
    }
}

#else
#include <pthread.h>
static void *UpdThreadPosix(void *arg) {
    (void)arg;
    s_state = UPD_UPTODATE;
    snprintf(s_msg, sizeof(s_msg), "Dev build - updates disabled");
    char man[1100];
    DataPath(man, sizeof(man), "manifest.txt");
    char *txt = LoadFileText(man);
    if (txt) { ParseManifest(txt); UnloadFileText(txt); }
    return NULL;
}
void UpdaterStart(void) {
    pthread_t t;
    if (pthread_create(&t, NULL, UpdThreadPosix, NULL) == 0) pthread_detach(t);
}
void UpdaterApplyAndRestart(void) {}
#endif
