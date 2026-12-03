#include "objects.h"
#include "config.h"
#include "render.h"
#include <math.h>
#include <stddef.h>

/* Rota un punto local (u,v en 0..1) alrededor del centro de la casilla,
 * en pasos de 90° en sentido horario (con y hacia abajo). */
static Vector2 RotateLocal(float u, float v, int rot)
{
    float dx = u - 0.5f, dy = v - 0.5f;
    for (int i = 0; i < (rot & 3); i++) {
        float t = dx;
        dx = -dy;
        dy = t;
    }
    return (Vector2){ dx + 0.5f, dy + 0.5f };
}

static Vector2 CellPoint(Rectangle r, int rot, float u, float v)
{
    Vector2 p = RotateLocal(u, v, rot);
    return (Vector2){ r.x + p.x * r.width, r.y + p.y * r.height };
}

/* ------------------------------------------------------------------------- */
/* Pincho (triángulo)                                                         */
/* ------------------------------------------------------------------------- */
static void DrawSpike(Rectangle r, int rot, ObjDrawStyle style)
{
    Color fill, inner, line;
    switch (style) {
    case DRAW_GHOST:
        fill  = (Color){   0,   0,   0,  90 };
        inner = (Color){ 255, 255, 255,  30 };
        line  = (Color){ 255, 255, 255, 150 };
        break;
    case DRAW_SELECTED:
        fill  = (Color){  10,  70,  10, 255 };
        inner = (Color){  50, 170,  50, 255 };
        line  = (Color){ 140, 255, 140, 255 };
        break;
    case DRAW_DANGER:
        fill  = (Color){  90,  10,  10, 255 };
        inner = (Color){ 190,  40,  40, 255 };
        line  = (Color){ 255, 140, 140, 255 };
        break;
    default:
        fill  = (Color){   6,   6,  12, 255 };
        inner = (Color){  45,  45,  62, 255 };
        line  = WHITE;
        break;
    }

    Vector2 a = CellPoint(r, rot, 0.5f, 0.0f);
    Vector2 b = CellPoint(r, rot, 0.0f, 1.0f);
    Vector2 c = CellPoint(r, rot, 1.0f, 1.0f);

    Render_Triangle(a, b, c, fill);
    Render_Triangle(CellPoint(r, rot, 0.50f, 0.40f),
                    CellPoint(r, rot, 0.22f, 0.92f),
                    CellPoint(r, rot, 0.78f, 0.92f), inner);
    Render_TriangleOutline(a, b, c, r.width * 0.05f, line);
}

/* ------------------------------------------------------------------------- */
/* Registro de tipos                                                          */
/* ------------------------------------------------------------------------- */
static const ObjectDef OBJECT_DEFS[OBJ_TYPE_COUNT] = {
    /* Hitbox pequeña y centrada, como en GD: perdona rozar la punta. */
    [OBJ_SPIKE] = { "Pincho", true, { 0.40f, 0.35f, 0.20f, 0.50f }, DrawSpike },
};

bool Object_TypeValid(int type)
{
    return type >= 0 && type < OBJ_TYPE_COUNT;
}

const ObjectDef *Object_GetDef(int type)
{
    return Object_TypeValid(type) ? &OBJECT_DEFS[type] : NULL;
}

Rectangle Object_CellRect(int gx, int gy)
{
    return (Rectangle){ gx * TILE, -(gy + 1) * TILE, TILE, TILE };
}

Rectangle Object_Hitbox(const LevelObject *o)
{
    Rectangle cell = Object_CellRect(o->gx, o->gy);
    const ObjectDef *d = Object_GetDef(o->type);
    if (!d) return (Rectangle){ cell.x, cell.y, 0, 0 };

    Vector2 p0 = RotateLocal(d->hitbox.x, d->hitbox.y, o->rot);
    Vector2 p1 = RotateLocal(d->hitbox.x + d->hitbox.width,
                             d->hitbox.y + d->hitbox.height, o->rot);
    float x0 = fminf(p0.x, p1.x), x1 = fmaxf(p0.x, p1.x);
    float y0 = fminf(p0.y, p1.y), y1 = fmaxf(p0.y, p1.y);

    return (Rectangle){ cell.x + x0 * TILE, cell.y + y0 * TILE,
                        (x1 - x0) * TILE, (y1 - y0) * TILE };
}

void Object_Draw(const LevelObject *o, ObjDrawStyle style)
{
    const ObjectDef *d = Object_GetDef(o->type);
    if (d) d->draw(Object_CellRect(o->gx, o->gy), o->rot, style);
}

void Object_DrawInRect(int type, int rot, Rectangle r, ObjDrawStyle style)
{
    const ObjectDef *d = Object_GetDef(type);
    if (d) d->draw(r, rot, style);
}
