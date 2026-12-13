#include "gloam.h"

static uint16_t s_cd[MAXCELLS];
static int s_cq[MAXCELLS];

float TerrainY(float x, float y) {
    int ix = (int)floorf(x), iy = (int)floorf(y);
    if (ix < 0) ix = 0;
    if (iy < 0) iy = 0;
    if (ix >= G.w) ix = G.w - 1;
    if (iy >= G.h) iy = G.h - 1;
    return G.hgt[Idx(ix, iy)] * HU;
}

int EnemyCreate(int type, int x, int y, float amount, float interval) {
    if (G.enemyCount >= MAX_ENEMIES) return -1;
    int e = G.enemyCount++;
    Enemy *en = &G.enemies[e];
    memset(en, 0, sizeof(*en));
    en->type = (uint8_t)type;
    en->alive = 1;
    en->x = (int16_t)x; en->y = (int16_t)y;
    en->amount = amount;
    en->interval = interval;
    en->timer = interval * 0.5f;
    en->hp = 100;
    en->spawnT = type == E_SPIRE ? 20 : 10;
    for (int yy = y; yy < y + 2; yy++)
        for (int xx = x; xx < x + 2; xx++)
            if (InMap(xx, yy)) G.occ[Idx(xx, yy)] = (int16_t)(-2 - e);
    return e;
}

int EnemiesAlive(int type) {
    int n = 0;
    for (int e = 0; e < G.enemyCount; e++)
        if (G.enemies[e].alive && !G.enemies[e].sealed && G.enemies[e].type == type) n++;
    return n;
}

static Vector3 EnemyTop(const Enemy *en, float h) {
    return (Vector3){en->x + 1.0f, G.hgt[Idx(en->x, en->y)] * HU + h, en->y + 1.0f};
}

void SeverEnemy(int e) {
    Enemy *en = &G.enemies[e];
    if (!en->alive || en->sealed) return;
    Vector3 p = EnemyTop(en, 0.5f);
    if (en->type == E_VENT) {
        en->sealed = 1;
        G.sealedCount++;
        Notify("Vent sealed");
    } else {
        en->alive = 0;
        for (int yy = en->y; yy < en->y + 2; yy++)
            for (int xx = en->x; xx < en->x + 2; xx++)
                if (InMap(xx, yy)) G.occ[Idx(xx, yy)] = -1;
        Notify(en->type == E_SPIRE ? "Spire destroyed" : "Hive destroyed");
    }
    FxExplosion(p, 2.0f);
    FxRing(p, (Color){220, 150, 255, 255}, 7, 1.2f);
}

void DamageEnemyRadius(float cx, float cy, float r, float dmg, bool allowVents) {
    for (int e = 0; e < G.enemyCount; e++) {
        Enemy *en = &G.enemies[e];
        if (!en->alive || en->sealed) continue;
        if (en->type == E_VENT && !allowVents) continue;
        float dx = en->x + 1.0f - cx, dy = en->y + 1.0f - cy;
        if (dx * dx + dy * dy > (r + 1) * (r + 1)) continue;
        en->hp -= dmg;
        if (en->hp <= 0) SeverEnemy(e);
    }
}

void KillCrawlersRadius(float cx, float cy, float r) {
    for (int k = 0; k < MAX_CRAWLERS; k++) {
        Crawler *c = &G.crawlers[k];
        if (!c->alive) continue;
        float dx = c->x - cx, dy = c->y - cy;
        if (dx * dx + dy * dy <= r * r) c->hp = -1;
    }
}

void KillSporesRadius(Vector3 p, float r) {
    for (int k = 0; k < MAX_SPORES; k++) {
        Spore *s = &G.spores[k];
        if (!s->alive) continue;
        if (Vector3Distance(s->p, p) <= r) { s->alive = 0; FxBurst(s->p, (Color){200, 90, 255, 255}, 8, 3, 0.3f, 0.4f); }
    }
}

static void LaunchSpore(const Enemy *en) {
    int cand[MAX_UNITS]; int n = 0;
    float ex = en->x + 1.0f, ey = en->y + 1.0f;
    for (int i = 0; i < G.unitHi; i++) {
        Unit *u = &G.units[i];
        if (!u->alive || u->state != US_IDLE || UDEF[u->type].cat == CAT_NEUTRAL) continue;
        Vector2 c = UnitCenter(u);
        float dx = c.x - ex, dy = c.y - ey;
        if (dx * dx + dy * dy > 95.0f * 95.0f) continue;
        cand[n++] = i;
    }
    if (!n) return;
    int t = cand[RngI(&G.rng, n)];
    for (int k = 0; k < MAX_SPORES; k++) {
        Spore *s = &G.spores[k];
        if (s->alive) continue;
        Unit *u = &G.units[t];
        s->alive = 1; s->target = (int16_t)t;
        s->a = EnemyTop(en, 3.4f);
        s->b = UnitWorld(u);
        s->b.y += 0.4f;
        float dist = Vector3Distance(s->a, s->b);
        s->dur = 1.5f + dist / 4.2f;
        s->arc = 5 + dist * 0.18f;
        s->t = 0; s->hp = 1; s->p = s->a;
        FxBurst(s->a, (Color){210, 80, 255, 255}, 10, 2.5f, 0.35f, 0.6f);
        break;
    }
}

static void SpawnCrawler(const Enemy *en) {
    for (int k = 0; k < MAX_CRAWLERS; k++) {
        Crawler *c = &G.crawlers[k];
        if (c->alive) continue;
        c->alive = 1;
        c->x = en->x + 1.0f + (RngF(&G.rng) - 0.5f);
        c->y = en->y + 1.0f + (RngF(&G.rng) - 0.5f);
        c->hp = 3;
        c->anim = RngF(&G.rng) * 10;
        c->yaw = RngF(&G.rng) * 6.28f;
        return;
    }
}

static void ComputeCrawlField(void) {
    int n = G.w * G.h;
    for (int i = 0; i < n; i++) s_cd[i] = 0xFFFF;
    int qh = 0, qt = 0;
    for (int i = 0; i < n; i++) {
        int o = G.occ[i];
        if (o < 0) continue;
        Unit *u = &G.units[o];
        if (!u->alive || u->state != US_IDLE || UDEF[u->type].cat == CAT_NEUTRAL) continue;
        s_cd[i] = 0;
        s_cq[qt++] = i;
    }
    while (qh < qt) {
        int i = s_cq[qh++];
        int x = i % G.w, y = i / G.w;
        int hh = G.hgt[i];
        uint16_t nd = s_cd[i] + 1;
        int nb[4] = {x > 0 ? i - 1 : -1, x < G.w - 1 ? i + 1 : -1, y > 0 ? i - G.w : -1, y < G.h - 1 ? i + G.w : -1};
        for (int k = 0; k < 4; k++) {
            int j = nb[k];
            if (j < 0 || s_cd[j] <= nd) continue;
            if (abs((int)G.hgt[j] - hh) > 2) continue;
            s_cd[j] = nd;
            s_cq[qt++] = j;
        }
    }
}

void UpdateEnemies(float dt) {
    for (int e = 0; e < G.enemyCount; e++) {
        Enemy *en = &G.enemies[e];
        if (!en->alive) continue;
        en->pulse = fmaxf(0, en->pulse - dt * 1.5f);
        if (en->sealed) continue;
        if (G.time < en->delay) continue;
        switch (en->type) {
        case E_VENT:
            en->timer -= dt;
            if (en->timer <= 0) {
                float a = en->amount * G.diff * 0.25f;
                for (int yy = en->y; yy < en->y + 2; yy++)
                    for (int xx = en->x; xx < en->x + 2; xx++) AddGloam(xx, yy, a);
                en->timer += en->interval;
                en->pulse = 1;
            }
            break;
        case E_SPIRE:
            en->spawnT -= dt;
            if (en->spawnT <= 0) {
                int n = 1 + (int)((G.time - en->delay) / 150.0);
                if (n > 5) n = 5;
                for (int k = 0; k < n; k++) LaunchSpore(en);
                Sfx(SFX_SPORE, EnemyTop(en, 3), 0.8f);
                en->spawnT = 38.0f / fmaxf(0.6f, G.diff);
                en->pulse = 1;
            }
            break;
        case E_HIVE:
            en->spawnT -= dt;
            if (en->spawnT <= 0) {
                en->spawnT = 14.0f / fmaxf(0.6f, G.diff);
                int alive = 0;
                for (int k = 0; k < MAX_CRAWLERS; k++) alive += G.crawlers[k].alive;
                bool wet = false;
                for (int yy = en->y - 2; yy < en->y + 4 && !wet; yy++)
                    for (int xx = en->x - 2; xx < en->x + 4; xx++)
                        if (InMap(xx, yy) && G.fl[Idx(xx, yy)] > 0.2f) { wet = true; break; }
                if (wet && alive < 10 * EnemiesAlive(E_HIVE)) { SpawnCrawler(en); en->pulse = 1; }
            }
            break;
        }
    }

    for (int k = 0; k < MAX_SPORES; k++) {
        Spore *s = &G.spores[k];
        if (!s->alive) continue;
        Unit *u = &G.units[s->target];
        if (u->alive && u->state == US_IDLE) { s->b = UnitWorld(u); s->b.y += 0.4f; }
        s->t += dt / s->dur;
        float t = fminf(1, s->t);
        Vector3 p = Vector3Lerp(s->a, s->b, t);
        p.y += s->arc * 4 * t * (1 - t);
        s->p = p;
        if (s->t >= 1) {
            DamageUnitsRadius(s->b.x, s->b.z, 1.6f, 25);
            AddGloam((int)s->b.x, (int)s->b.z, 6);
            FxExplosion(s->b, 0.9f);
            FxBurst(s->b, (Color){190, 70, 255, 255}, 14, 3, 0.4f, 0.6f);
            Sfx(SFX_IMPACT, s->b, 0.6f);
            s->alive = 0;
        }
    }

    bool any = false;
    for (int k = 0; k < MAX_CRAWLERS; k++) if (G.crawlers[k].alive) { any = true; break; }
    if (any) {
        G.crawlT -= dt;
        if (G.crawlT <= 0) { ComputeCrawlField(); G.crawlT = 1.5f; }
        for (int k = 0; k < MAX_CRAWLERS; k++) {
            Crawler *c = &G.crawlers[k];
            if (!c->alive) continue;
            c->anim += dt;
            int ix = (int)c->x, iy = (int)c->y;
            if (!InMap(ix, iy)) { c->alive = 0; continue; }
            int i = Idx(ix, iy);
            if (G.fl[i] < -0.2f) c->hp -= 3 * dt;
            if (c->hp <= 0) {
                c->alive = 0;
                FxBurst((Vector3){c->x, TerrainY(c->x, c->y) + 0.3f, c->y}, (Color){170, 60, 230, 255}, 8, 2, 0.3f, 0.5f);
                continue;
            }
            if (s_cd[i] <= 1) {
                Vector3 p = {c->x, TerrainY(c->x, c->y) + 0.3f, c->y};
                DamageUnitsRadius(c->x, c->y, 1.5f, 22);
                AddGloam(ix, iy, 5);
                FxExplosion(p, 0.7f);
                Sfx(SFX_IMPACT, p, 0.4f);
                c->alive = 0;
                continue;
            }
            int bx = ix, by = iy; uint16_t bd = s_cd[i];
            int hh = G.hgt[i];
            for (int dy = -1; dy <= 1; dy++)
                for (int dx = -1; dx <= 1; dx++) {
                    if (!dx && !dy) continue;
                    int nx = ix + dx, ny = iy + dy;
                    if (!InMap(nx, ny)) continue;
                    int j = Idx(nx, ny);
                    if (abs((int)G.hgt[j] - hh) > 2) continue;
                    if (s_cd[j] < bd) { bd = s_cd[j]; bx = nx; by = ny; }
                }
            float tx = bx + 0.5f, ty = by + 0.5f;
            if (bd == 0xFFFF) { tx = c->x + sinf(c->yaw); ty = c->y + cosf(c->yaw); c->yaw += (RngF(&G.rng) - 0.5f) * dt * 4; }
            float dx = tx - c->x, dy = ty - c->y;
            float d = sqrtf(dx * dx + dy * dy);
            float sp = G.fl[i] > 0.15f ? 2.4f : 1.3f;
            if (d > 0.01f) {
                c->x += dx / d * sp * dt;
                c->y += dy / d * sp * dt;
                float want = atan2f(dx, dy);
                float df = fmodf(want - c->yaw + PI * 3, PI * 2) - PI;
                c->yaw += df * Clampf(dt * 8, 0, 1);
            }
        }
    }
}
