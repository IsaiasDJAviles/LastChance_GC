#include "render.h"
#include "config.h"
#include "objects.h"
#include <math.h>

/* raylib necesita los vértices en sentido antihorario (visto en pantalla);
 * esta función acepta cualquier orden. */
void Render_Triangle(Vector2 a, Vector2 b, Vector2 c, Color color)
{
    float cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    if (cross < 0.0f) DrawTriangle(a, b, c, color);
    else              DrawTriangle(a, c, b, color);
}

void Render_TriangleOutline(Vector2 a, Vector2 b, Vector2 c, float thick, Color color)
{
    DrawLineEx(a, b, thick, color);
    DrawLineEx(b, c, thick, color);
    DrawLineEx(c, a, thick, color);
    float r = thick * 0.5f;
    DrawCircleV(a, r, color);
    DrawCircleV(b, r, color);
    DrawCircleV(c, r, color);
}

Rectangle Render_VisibleWorld(Camera2D cam)
{
    Vector2 a = GetScreenToWorld2D((Vector2){ 0, 0 }, cam);
    Vector2 b = GetScreenToWorld2D((Vector2){ (float)GetScreenWidth(), (float)GetScreenHeight() }, cam);
    return (Rectangle){ a.x, a.y, b.x - a.x, b.y - a.y };
}

void Render_Background(Camera2D cam)
{
    const float cell = 220.0f;     /* tamaño de los cuadros decorativos */
    const float parallax = 0.15f;  /* se mueven más lento que el mundo   */
    const int W = GetScreenWidth(), H = GetScreenHeight();

    ClearBackground(COL_BG);

    float sx = cam.target.x * parallax;
    float sy = cam.target.y * parallax;
    int i0 = (int)floorf(sx / cell);
    int j0 = (int)floorf(sy / cell);
    int cols = (int)(W / cell) + 2;
    int rows = (int)(H / cell) + 2;

    for (int i = 0; i < cols; i++) {
        for (int j = 0; j < rows; j++) {
            int ci = i0 + i, cj = j0 + j;
            Rectangle r = { ci * cell - sx + 5, cj * cell - sy + 5, cell - 10, cell - 10 };
            unsigned h = ((unsigned)ci * 73856093u) ^ ((unsigned)cj * 19349663u);
            if (h % 3u == 0u) DrawRectangleRec(r, COL_BG_SQUARE);
            DrawRectangleLinesEx(r, 3, COL_BG_LINE);
        }
    }
    DrawRectangleGradientV(0, 0, W, H, (Color){ 0, 0, 0, 0 }, (Color){ 0, 0, 30, 90 });
}

void Render_Ground(Rectangle view)
{
    float left   = view.x - TILE;
    float right  = view.x + view.width + TILE;
    float bottom = view.y + view.height + TILE;
    if (bottom <= 0.0f) return;

    DrawRectangleRec((Rectangle){ left, 0, right - left, bottom }, COL_GROUND);

    const float blk = TILE * 4.0f;
    for (float x = floorf(left / blk) * blk; x < right; x += blk) {
        for (float y = 0; y < bottom; y += blk) {
            DrawRectangleLinesEx((Rectangle){ x + 6, y + 6, blk - 12, blk - 12 }, 4, COL_GROUND_LINE);
        }
    }
    DrawRectangleRec((Rectangle){ left, -2, right - left, 4 }, COL_GROUND_TOP);
}

void Render_Grid(Rectangle view)
{
    float top = view.y;
    float bottom = fminf(view.y + view.height, 0.0f); /* solo sobre el suelo */
    if (top >= 0.0f) return;

    float left  = fmaxf(view.x, 0.0f);                 /* solo zona editable */
    float right = view.x + view.width;
    if (right <= left) return;

    int x0 = (int)floorf(left / TILE);
    int x1 = (int)ceilf(right / TILE);
    for (int i = x0; i <= x1; i++) {
        DrawLineV((Vector2){ i * TILE, top }, (Vector2){ i * TILE, bottom }, COL_GRID);
    }
    int y0 = (int)floorf(top / TILE);
    for (int j = y0; j <= 0; j++) {
        DrawLineV((Vector2){ left, j * TILE }, (Vector2){ right, j * TILE }, COL_GRID);
    }
}

void Render_Objects(const Level *level, Rectangle view)
{
    for (int i = 0; i < level->count; i++) {
        const LevelObject *o = &level->objects[i];
        if (CheckCollisionRecs(Object_CellRect(o->gx, o->gy), view)) {
            Object_Draw(o, DRAW_NORMAL);
        }
    }
}
