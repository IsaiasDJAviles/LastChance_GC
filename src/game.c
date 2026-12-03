#include "game.h"
#include "config.h"
#include "objects.h"
#include "render.h"
#include "ui.h"
#include <math.h>
#include <string.h>

static bool JumpInputDown(void)
{
    return IsKeyDown(KEY_SPACE) || IsKeyDown(KEY_UP) || IsKeyDown(KEY_W) ||
           IsMouseButtonDown(MOUSE_BUTTON_LEFT);
}

static float Progress(const Game *g)
{
    float p = g->player.pos.x / g->endX * 100.0f;
    return p < 0.0f ? 0.0f : (p > 100.0f ? 100.0f : p);
}

/* ------------------------------------------------------------------------- */
/* Cámara                                                                     */
/* ------------------------------------------------------------------------- */
static void UpdateGameCamera(Game *g)
{
    const float W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
    g->cam.zoom = H / (float)SCREEN_H;
    g->cam.rotation = 0.0f;
    g->cam.offset = (Vector2){ W * 0.30f, H * 0.72f };

    float tx = (g->status == GAME_COMPLETE) ? g->endX : g->player.pos.x;
    float ty = fminf(0.0f, g->player.pos.y + 4.0f * TILE); /* sube si el jugador sube mucho */
    g->cam.target = (Vector2){ tx, ty };
}

/* ------------------------------------------------------------------------- */
/* Partículas                                                                 */
/* ------------------------------------------------------------------------- */
static void SpawnDeathParticles(Game *g)
{
    for (int i = 0; i < GAME_MAX_PARTICLES; i++) {
        Particle *p = &g->particles[i];
        float ang = GetRandomValue(0, 359) * DEG2RAD;
        float spd = (float)GetRandomValue(150, 650);
        p->pos = g->player.pos;
        p->vel = (Vector2){ cosf(ang) * spd, sinf(ang) * spd - 200.0f };
        p->life = p->maxLife = GetRandomValue(50, 100) / 100.0f;
        p->size = (float)GetRandomValue(6, 16);
        p->color = (i % 2) ? COL_PLAYER_MAIN : COL_PLAYER_SEC;
    }
}

static void UpdateParticles(Game *g, float dt)
{
    for (int i = 0; i < GAME_MAX_PARTICLES; i++) {
        Particle *p = &g->particles[i];
        if (p->life <= 0.0f) continue;
        p->life -= dt;
        p->vel.y += 900.0f * dt;
        p->pos.x += p->vel.x * dt;
        p->pos.y += p->vel.y * dt;
    }
}

static void DrawParticles(const Game *g)
{
    for (int i = 0; i < GAME_MAX_PARTICLES; i++) {
        const Particle *p = &g->particles[i];
        if (p->life <= 0.0f) continue;
        float a = p->life / p->maxLife;
        DrawRectangleV((Vector2){ p->pos.x - p->size * 0.5f, p->pos.y - p->size * 0.5f },
                       (Vector2){ p->size, p->size }, Fade(p->color, a));
    }
}

/* ------------------------------------------------------------------------- */
/* Reglas                                                                     */
/* ------------------------------------------------------------------------- */
static void ResetRun(Game *g)
{
    Player_Init(&g->player, (Vector2){ PLAYER_SIZE * 0.5f, -PLAYER_SIZE * 0.5f });
    g->status = GAME_PLAYING;
    g->accumulator = 0.0f;
    g->stateTimer = 0.0f;
    g->jumpLocked = JumpInputDown();
    for (int i = 0; i < GAME_MAX_PARTICLES; i++) g->particles[i].life = 0.0f;
    UpdateGameCamera(g);
}

static bool PlayerHitsHazard(const Game *g)
{
    const Rectangle ph = Player_Hitbox(&g->player);
    for (int i = 0; i < g->level->count; i++) {
        const LevelObject *o = &g->level->objects[i];
        float ox = (o->gx + 0.5f) * TILE;
        if (fabsf(ox - g->player.pos.x) > 2.0f * TILE) continue; /* descarte rápido */

        const ObjectDef *d = Object_GetDef(o->type);
        if (d && d->deadly && CheckCollisionRecs(ph, Object_Hitbox(o))) return true;
    }
    return false;
}

static void Kill(Game *g)
{
    g->status = GAME_DEAD;
    g->stateTimer = 0.0f;
    SpawnDeathParticles(g);
}

void Game_Start(Game *g, const Level *level)
{
    memset(g, 0, sizeof *g);
    g->level = level;
    g->endX = Level_EndX(level);
    g->attempts = 1;
    ResetRun(g);
}

void Game_Update(Game *g, float dt)
{
    if (IsKeyPressed(KEY_ESCAPE)) {
        g->exitRequested = true;
        return;
    }
    if (IsKeyPressed(KEY_H)) g->showHitboxes = !g->showHitboxes;
    if (IsKeyPressed(KEY_R) && g->status != GAME_COMPLETE) {
        g->attempts++;
        ResetRun(g);
    }

    if (dt > 0.05f) dt = 0.05f; /* evita saltos enormes si la ventana se congela */

    bool jump = JumpInputDown();
    if (g->jumpLocked) {
        if (!jump) g->jumpLocked = false;
        jump = false;
    }

    UpdateParticles(g, dt);

    switch (g->status) {
    case GAME_PLAYING:
        /* Paso fijo: la física no depende de los FPS */
        g->accumulator += dt;
        while (g->accumulator >= PHYSICS_DT) {
            g->accumulator -= PHYSICS_DT;
            Player_Step(&g->player, PHYSICS_DT, jump);
            if (PlayerHitsHazard(g)) { Kill(g); break; }
            if (g->player.pos.x >= g->endX) {
                g->status = GAME_COMPLETE;
                g->stateTimer = 0.0f;
                break;
            }
        }
        g->bestProgress = fmaxf(g->bestProgress, Progress(g));
        break;

    case GAME_DEAD:
        g->stateTimer += dt;
        if (g->stateTimer >= RESPAWN_DELAY) {
            g->attempts++;
            ResetRun(g);
        }
        break;

    case GAME_COMPLETE:
        g->stateTimer += dt;
        Player_Step(&g->player, dt, false); /* sigue corriendo fuera de cámara */
        if (g->stateTimer > 0.4f &&
            (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT))) {
            g->attempts = 1;
            g->bestProgress = 0.0f;
            ResetRun(g);
        }
        break;
    }

    UpdateGameCamera(g);
}

/* ------------------------------------------------------------------------- */
/* Dibujo                                                                     */
/* ------------------------------------------------------------------------- */
static void DrawHud(const Game *g)
{
    const float W = (float)GetScreenWidth(), H = (float)GetScreenHeight();

    /* Barra de progreso */
    float pct = Progress(g);
    float bw = W * 0.4f, bh = 16.0f, bx = (W - bw) * 0.5f, by = 18.0f;
    DrawRectangleRounded((Rectangle){ bx - 3, by - 3, bw + 6, bh + 6 }, 1.0f, 8, (Color){ 0, 0, 0, 160 });
    if (pct > 1.0f) {
        DrawRectangleRounded((Rectangle){ bx, by, bw * pct / 100.0f, bh }, 1.0f, 8, COL_BTN_GREEN);
    }
    UI_DrawTextOutlined(TextFormat("%d%%", (int)pct), bx + bw + 14, by - 3, 22, WHITE, COL_TEXT_OUTLINE);
    UI_DrawTextOutlined(TextFormat("Mejor: %d%%", (int)g->bestProgress), bx, by + bh + 8, 16,
                        (Color){ 210, 225, 255, 255 }, COL_TEXT_OUTLINE);

    UI_DrawTextOutlined("ESC: volver al editor   R: reiniciar   H: hitboxes   Espacio / clic: saltar",
                        16, H - 30, 18, WHITE, COL_TEXT_OUTLINE);

    if (g->level->count == 0) {
        UI_DrawTextCentered("El nivel esta vacio: vuelve al editor (ESC) y coloca pinchos",
                            (Vector2){ W * 0.5f, H * 0.18f }, 22, WHITE, COL_TEXT_OUTLINE);
    }

    if (g->status == GAME_COMPLETE) {
        float a = fminf(1.0f, g->stateTimer / 0.4f);
        DrawRectangle(0, 0, (int)W, (int)H, Fade(BLACK, 0.45f * a));
        UI_DrawTextCentered("¡NIVEL COMPLETADO!", (Vector2){ W * 0.5f, H * 0.38f }, 56,
                            Fade(COL_BTN_GREEN, a), Fade(COL_TEXT_OUTLINE, a));
        UI_DrawTextCentered(TextFormat("Intentos: %d", g->attempts), (Vector2){ W * 0.5f, H * 0.38f + 60 }, 28,
                            Fade(WHITE, a), Fade(COL_TEXT_OUTLINE, a));
        UI_DrawTextCentered("ENTER: jugar de nuevo    ESC: volver al editor", (Vector2){ W * 0.5f, H * 0.38f + 110 }, 22,
                            Fade(WHITE, a), Fade(COL_TEXT_OUTLINE, a));
    }
}

void Game_Draw(const Game *g)
{
    Render_Background(g->cam);

    BeginMode2D(g->cam);
    {
        Rectangle view = Render_VisibleWorld(g->cam);
        Render_Ground(view);

        UI_DrawTextOutlined(TextFormat("Intento %d", g->attempts), 2.0f * TILE, -5.0f * TILE, 60,
                            WHITE, COL_TEXT_OUTLINE);

        /* Meta: brillo vertical */
        DrawRectangleGradientH((int)(g->endX - 60), (int)view.y, 60, (int)(-view.y),
                               (Color){ 255, 255, 255, 0 }, (Color){ 255, 255, 255, 110 });

        Render_Objects(g->level, view);

        if (g->status != GAME_DEAD) Player_Draw(&g->player);

        if (g->status == GAME_DEAD) {
            float t = g->stateTimer;
            float r = 20.0f + t * 420.0f;
            unsigned char a = (unsigned char)(255.0f * fmaxf(0.0f, 1.0f - t / 0.5f));
            if (a > 0) DrawRing(g->player.pos, r - 6.0f, r, 0.0f, 360.0f, 48, (Color){ 255, 255, 255, a });
        }
        DrawParticles(g);

        if (g->showHitboxes) {
            DrawRectangleLinesEx(Player_Hitbox(&g->player), 2.0f, RED);
            for (int i = 0; i < g->level->count; i++) {
                Rectangle hb = Object_Hitbox(&g->level->objects[i]);
                if (CheckCollisionRecs(hb, view)) DrawRectangleLinesEx(hb, 2.0f, (Color){ 255, 60, 60, 255 });
            }
        }
    }
    EndMode2D();

    DrawHud(g);
}
