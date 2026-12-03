#include "ui.h"
#include "config.h"
#include "render.h"
#include <math.h>

/* ------------------------------------------------------------------------- */
/* Utilidades de color                                                        */
/* ------------------------------------------------------------------------- */
static unsigned char ClampByte(float v)
{
    return (unsigned char)(v < 0.0f ? 0.0f : (v > 255.0f ? 255.0f : v));
}

static Color Shade(Color c, float f)
{
    return (Color){ ClampByte(c.r * f), ClampByte(c.g * f), ClampByte(c.b * f), c.a };
}

static Color Disabled(Color c)
{
    float g = (c.r + c.g + c.b) / 3.0f * 0.55f;
    return (Color){ ClampByte(g), ClampByte(g), ClampByte(g + 8), c.a };
}

static Rectangle Inset(Rectangle r, float d)
{
    return (Rectangle){ r.x + d, r.y + d, r.width - 2 * d, r.height - 2 * d };
}

/* ------------------------------------------------------------------------- */
/* Iconos vectoriales                                                         */
/*  Coordenadas normalizadas en [-1, 1] escaladas por "size". Cada icono se  */
/*  dibuja dos veces: primero engrosado (contorno) y luego normal (relleno). */
/* ------------------------------------------------------------------------- */
typedef struct {
    Vector2 c;      /* centro                           */
    float   s;      /* escala (radio aproximado)        */
    float   rot;    /* radianes                         */
    bool    mirror; /* espejo horizontal                */
    float   grow;   /* px extra (pasada de contorno)    */
    Color   col;
} Pen;

static Vector2 PenPt(const Pen *p, float x, float y)
{
    if (p->mirror) x = -x;
    float cs = cosf(p->rot), sn = sinf(p->rot);
    float rx = x * cs - y * sn, ry = x * sn + y * cs;
    return (Vector2){ p->c.x + rx * p->s, p->c.y + ry * p->s };
}

static void PenLine(const Pen *p, float x0, float y0, float x1, float y1, float t)
{
    Vector2 a = PenPt(p, x0, y0), b = PenPt(p, x1, y1);
    float th = t * p->s + p->grow;
    DrawLineEx(a, b, th, p->col);
    DrawCircleV(a, th * 0.5f, p->col);
    DrawCircleV(b, th * 0.5f, p->col);
}

/* Arco con ángulos en grados; creciente = horario en pantalla. */
static void PenArc(const Pen *p, float cx, float cy, float r, float a0, float a1, float t)
{
    const int seg = 18;
    float th = t * p->s + p->grow;
    Vector2 prev = { 0 };
    for (int i = 0; i <= seg; i++) {
        float a = (a0 + (a1 - a0) * (float)i / seg) * DEG2RAD;
        Vector2 q = PenPt(p, cx + cosf(a) * r, cy + sinf(a) * r);
        DrawCircleV(q, th * 0.5f, p->col);
        if (i > 0) DrawLineEx(prev, q, th, p->col);
        prev = q;
    }
}

static void PenTri(const Pen *p, float x0, float y0, float x1, float y1, float x2, float y2)
{
    Vector2 v[3] = { PenPt(p, x0, y0), PenPt(p, x1, y1), PenPt(p, x2, y2) };
    if (p->grow > 0.0f) {
        Vector2 g = { (v[0].x + v[1].x + v[2].x) / 3.0f, (v[0].y + v[1].y + v[2].y) / 3.0f };
        for (int k = 0; k < 3; k++) {
            float dx = v[k].x - g.x, dy = v[k].y - g.y;
            float len = sqrtf(dx * dx + dy * dy);
            if (len > 0.001f) {
                v[k].x += dx / len * p->grow * 1.4f;
                v[k].y += dy / len * p->grow * 1.4f;
            }
        }
    }
    Render_Triangle(v[0], v[1], v[2], p->col);
}

/* Rectángulo alineado a ejes (solo para iconos sin rotación). */
static void PenRect(const Pen *p, float x, float y, float w, float h)
{
    Vector2 a = PenPt(p, x, y), b = PenPt(p, x + w, y + h);
    float g = p->grow * 0.5f;
    Rectangle r = { fminf(a.x, b.x) - g, fminf(a.y, b.y) - g,
                    fabsf(b.x - a.x) + 2 * g, fabsf(b.y - a.y) + 2 * g };
    DrawRectangleRec(r, p->col);
}

static void IconShape(UiIcon icon, const Pen *p, bool fillPass, Color detail)
{
    Pen d = *p; /* lápiz para detalles internos (solo en la pasada de relleno) */
    d.grow = 0.0f;
    d.col = detail;

    switch (icon) {
    case ICON_PLAY:
        PenTri(p, -0.55f, -0.8f, -0.55f, 0.8f, 0.85f, 0.0f);
        break;

    case ICON_UNDO:
    case ICON_REDO: /* REDO = UNDO en espejo */
        PenArc(p, -0.35f, 0.55f, 0.75f, 270.0f, 360.0f, 0.32f);
        PenTri(p, -0.95f, -0.2f, -0.3f, -0.72f, -0.3f, 0.32f);
        break;

    case ICON_TRASH:
        PenRect(p, -0.55f, -0.45f, 1.1f, 1.3f);
        PenLine(p, -0.8f, -0.62f, 0.8f, -0.62f, 0.2f);
        PenRect(p, -0.22f, -0.9f, 0.44f, 0.25f);
        if (fillPass) {
            PenLine(&d, -0.25f, -0.2f, -0.25f, 0.6f, 0.1f);
            PenLine(&d,  0.00f, -0.2f,  0.00f, 0.6f, 0.1f);
            PenLine(&d,  0.25f, -0.2f,  0.25f, 0.6f, 0.1f);
        }
        break;

    case ICON_GRID:
        for (int i = 0; i < 4; i++) {
            float t = -0.8f + i * (1.6f / 3.0f);
            PenLine(p, t, -0.8f, t, 0.8f, 0.13f);
            PenLine(p, -0.8f, t, 0.8f, t, 0.13f);
        }
        break;

    case ICON_SAVE: /* disquete */
        PenRect(p, -0.8f, -0.8f, 1.6f, 1.6f);
        if (fillPass) {
            PenRect(&d, -0.45f, -0.8f, 0.85f, 0.55f);
            PenRect(&d, -0.55f, 0.1f, 1.1f, 0.7f);
        }
        break;

    case ICON_ZOOM_IN:
    case ICON_ZOOM_OUT:
        PenLine(p, 0.3f, 0.3f, 0.85f, 0.85f, 0.32f);
        PenArc(p, -0.18f, -0.18f, 0.55f, 0.0f, 360.0f, 0.2f);
        PenLine(p, -0.42f, -0.18f, 0.06f, -0.18f, 0.16f);
        if (icon == ICON_ZOOM_IN) PenLine(p, -0.18f, -0.42f, -0.18f, 0.06f, 0.16f);
        break;

    case ICON_ARROW_LEFT:
    case ICON_ARROW_RIGHT:
    case ICON_ARROW_UP:
    case ICON_ARROW_DOWN: /* la orientación la da p->rot */
        PenLine(p, -0.75f, 0.0f, 0.1f, 0.0f, 0.42f);
        PenTri(p, 0.9f, 0.0f, 0.05f, -0.72f, 0.05f, 0.72f);
        break;

    case ICON_ROTATE_CW:
    case ICON_ROTATE_CCW: { /* CCW = CW en espejo */
        const float r = 0.6f, cy = 0.05f, end = 200.0f;
        PenArc(p, 0.0f, cy, r, -60.0f, end, 0.26f);
        float a = end * DEG2RAD;
        float px = cosf(a) * r, py = cy + sinf(a) * r;  /* punto final del arco */
        float tx = -sinf(a), ty = cosf(a);              /* tangente (horario)   */
        float nx = cosf(a), ny = sinf(a);               /* normal radial        */
        PenTri(p, px + tx * 0.5f, py + ty * 0.5f,
                  px + nx * 0.36f - tx * 0.05f, py + ny * 0.36f - ty * 0.05f,
                  px - nx * 0.36f - tx * 0.05f, py - ny * 0.36f - ty * 0.05f);
    } break;

    default:
        break;
    }
}

void UI_DrawIcon(UiIcon icon, Vector2 center, float size, Color fill, Color outline)
{
    if (icon == ICON_NONE) return;

    Pen p = { center, size, 0.0f, false, 5.0f, outline };
    switch (icon) {
    case ICON_REDO:
    case ICON_ROTATE_CCW: p.mirror = true;      break;
    case ICON_ARROW_LEFT: p.rot = PI;           break;
    case ICON_ARROW_UP:   p.rot = -PI * 0.5f;   break;
    case ICON_ARROW_DOWN: p.rot =  PI * 0.5f;   break;
    default: break;
    }

    IconShape(icon, &p, false, outline); /* contorno */
    p.grow = 0.0f;
    p.col = fill;
    IconShape(icon, &p, true, outline);  /* relleno  */
}

/* ------------------------------------------------------------------------- */
/* Texto                                                                      */
/* ------------------------------------------------------------------------- */
int UI_FitFontSize(const char *text, float maxWidth, int maxSize, int minSize)
{
    for (int s = maxSize; s > minSize; s--) {
        if (MeasureText(text, s) <= maxWidth) return s;
    }
    return minSize;
}

void UI_DrawTextOutlined(const char *text, float x, float y, int fontSize, Color color, Color outline)
{
    int o = fontSize >= 20 ? 2 : 1;
    int ix = (int)x, iy = (int)y;
    for (int dx = -o; dx <= o; dx++) {
        for (int dy = -o; dy <= o; dy++) {
            if (dx || dy) DrawText(text, ix + dx, iy + dy, fontSize, outline);
        }
    }
    DrawText(text, ix, iy, fontSize, color);
}

void UI_DrawTextCentered(const char *text, Vector2 center, int fontSize, Color color, Color outline)
{
    int w = MeasureText(text, fontSize);
    UI_DrawTextOutlined(text, center.x - w * 0.5f, center.y - fontSize * 0.5f, fontSize, color, outline);
}

/* ------------------------------------------------------------------------- */
/* Botones                                                                    */
/* ------------------------------------------------------------------------- */
bool UI_ButtonContains(const UiButton *b, Vector2 p)
{
    if (b->shape == UI_SHAPE_ROUND) {
        Vector2 c = { b->rect.x + b->rect.width * 0.5f, b->rect.y + b->rect.height * 0.5f };
        return CheckCollisionPointCircle(p, c, b->rect.width * 0.5f);
    }
    return CheckCollisionPointRec(p, b->rect);
}

static void DrawRoundButton(const UiButton *b, Color base, float dy, Color iconFill)
{
    float r = b->rect.width * 0.5f;
    Vector2 c = { b->rect.x + r, b->rect.y + b->rect.height * 0.5f + dy };

    DrawCircleV((Vector2){ c.x, c.y + 4 - dy }, r, (Color){ 0, 0, 0, 90 });   /* sombra */
    DrawCircleV(c, r, b->active ? WHITE : COL_TEXT_OUTLINE);
    DrawCircleV(c, r - 4, Shade(base, 0.62f));
    DrawCircleV(c, r - 7, base);
    DrawEllipse((int)c.x, (int)(c.y - r * 0.38f), r * 0.55f, r * 0.26f, (Color){ 255, 255, 255, 55 });

    UI_DrawIcon(b->icon, c, r * 0.5f, iconFill, COL_TEXT_OUTLINE);
}

static void DrawRectButton(const UiButton *b, Color base, float dy, Color iconFill)
{
    Rectangle r = b->rect;
    r.y += dy;
    const float round = (b->shape == UI_SHAPE_SLOT) ? 0.14f : 0.22f;

    DrawRectangleRounded((Rectangle){ r.x, r.y + 4 - dy, r.width, r.height }, round, 8, (Color){ 0, 0, 0, 90 });
    DrawRectangleRounded(r, round, 8, b->active ? WHITE : COL_TEXT_OUTLINE);
    Rectangle in = Inset(r, b->active ? 4.0f : 3.0f);
    DrawRectangleRounded(in, round, 8, Shade(base, 0.68f));
    Rectangle face = Inset(in, 3.0f);
    face.height -= 2.0f; /* borde inferior más oscuro = relieve */
    DrawRectangleRounded(face, round, 8, base);
    DrawRectangleRounded((Rectangle){ face.x + 4, face.y + 3, face.width - 8, face.height * 0.4f },
                         0.5f, 8, (Color){ 255, 255, 255, 40 });

    Vector2 c = { r.x + r.width * 0.5f, r.y + r.height * 0.5f };
    float minSide = fminf(r.width, r.height);

    if (b->icon != ICON_NONE && b->label) {
        UI_DrawIcon(b->icon, (Vector2){ c.x, r.y + r.height * 0.36f }, minSide * 0.17f, iconFill, COL_TEXT_OUTLINE);
        int fs = UI_FitFontSize(b->label, face.width - 12, 18, 10);
        UI_DrawTextCentered(b->label, (Vector2){ c.x, r.y + r.height * 0.76f }, fs, WHITE, COL_TEXT_OUTLINE);
    } else if (b->icon != ICON_NONE) {
        UI_DrawIcon(b->icon, c, minSide * 0.27f, iconFill, COL_TEXT_OUTLINE);
    } else if (b->label) {
        int fs = UI_FitFontSize(b->label, face.width - 14, 22, 10);
        UI_DrawTextCentered(b->label, c, fs, WHITE, COL_TEXT_OUTLINE);
    }
}

void UI_DrawButton(const UiButton *b, bool hovered, bool pressed)
{
    Color base = b->color;
    if (!b->enabled)  base = Disabled(base);
    else if (hovered) base = Shade(base, 1.15f);

    float dy = (pressed && b->enabled) ? 3.0f : 0.0f;
    Color iconFill = b->enabled ? WHITE : (Color){ 190, 190, 190, 255 };

    if (b->shape == UI_SHAPE_ROUND) DrawRoundButton(b, base, dy, iconFill);
    else                            DrawRectButton(b, base, dy, iconFill);
}
