#include "gloam.h"
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#endif

uint32_t RngU(uint32_t *s) {
    uint32_t x = *s ? *s : 0x9E3779B9u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    *s = x;
    return x;
}
float RngF(uint32_t *s) { return (RngU(s) >> 8) * (1.0f / 16777216.0f); }
int RngI(uint32_t *s, int n) { return n <= 0 ? 0 : (int)(RngU(s) % (uint32_t)n); }

float Hash2(int x, int y, uint32_t seed) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return (h & 0xFFFFFF) / 16777215.0f;
}

float VNoise(float x, float y, uint32_t seed) {
    int xi = (int)floorf(x), yi = (int)floorf(y);
    float fx = x - xi, fy = y - yi;
    float u = fx * fx * (3 - 2 * fx), v = fy * fy * (3 - 2 * fy);
    float a = Hash2(xi, yi, seed), b = Hash2(xi + 1, yi, seed);
    float c = Hash2(xi, yi + 1, seed), d = Hash2(xi + 1, yi + 1, seed);
    return a + (b - a) * u + (c - a) * v + (a - b - c + d) * u * v;
}

float Fbm(float x, float y, int oct, uint32_t seed) {
    float sum = 0, amp = 0.5f, norm = 0;
    for (int i = 0; i < oct; i++) {
        sum += VNoise(x, y, seed + i * 1013) * amp;
        norm += amp;
        amp *= 0.5f; x *= 2.03f; y *= 2.03f;
    }
    return sum / norm;
}

float Ridged(float x, float y, int oct, uint32_t seed) {
    float sum = 0, amp = 0.5f, norm = 0;
    for (int i = 0; i < oct; i++) {
        float n = 1.0f - fabsf(VNoise(x, y, seed + i * 7919) * 2 - 1);
        sum += n * n * amp;
        norm += amp;
        amp *= 0.5f; x *= 2.1f; y *= 2.1f;
    }
    return sum / norm;
}

float Clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
float Smooth01(float e0, float e1, float x) {
    float t = Clampf((x - e0) / (e1 - e0), 0, 1);
    return t * t * (3 - 2 * t);
}

uint32_t Crc32(const void *data, size_t n, uint32_t crc) {
    static uint32_t table[256];
    static bool init = false;
    if (!init) {
        for (uint32_t i = 0; i < 256; i++) {
            uint32_t c = i;
            for (int k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            table[i] = c;
        }
        init = true;
    }
    const uint8_t *p = (const uint8_t *)data;
    crc = ~crc;
    for (size_t i = 0; i < n; i++) crc = table[(crc ^ p[i]) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

void EnsureDir(const char *path) {
#ifdef _WIN32
    _mkdir(path);
#else
    mkdir(path, 0755);
#endif
}

void DataPath(char *out, int n, const char *rel) {
    snprintf(out, n, "%s/%s", g_dataDir, rel);
}
