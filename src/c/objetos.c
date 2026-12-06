#include "objetos.h"
#include "config.h"
#include <math.h>
#include <stddef.h>

/* ---------------------------
 * REGISTRO DE TIPOS DE OBJETO
 * ---------------------------
 * Una fila por tipo. Las hitbox son relativas al área del objeto (0..1).
 * Los valores de tamaño e hitbox son un punto de partida
 */
static const ObjectDef OBJECT_DEFS[OBJ_TYPE_COUNT] = {
    /*                        nombre             textura                                categoria   tamanio  hitbox */
    [OBJ_PINCHO]          = { "Pincho",          RUTA_OBSTACULOS "Pincho.png",          OBSTACULO, { 1, 1 }, { HITBOX_RECT,    { 0.40f, 0.35f, 0.20f, 0.50f }, 0.0f  } },
    [OBJ_SIERRA]          = { "Sierra",          RUTA_OBSTACULOS "Sierra.png",          OBSTACULO, { 2, 2 }, { HITBOX_CIRCULO, { 0 },                          0.38f } },
    [OBJ_BLOQUE]          = { "Bloque",          RUTA_OBSTACULOS "Bloque.png",          SOLIDO,    { 1, 1 }, { HITBOX_RECT,    { 0.00f, 0.00f, 1.00f, 1.00f }, 0.0f  } },
    [OBJ_BLOQUE_DECORADO] = { "Bloque decorado", RUTA_OBSTACULOS "Bloque_decorado.png", SOLIDO,    { 1, 1 }, { HITBOX_RECT,    { 0.00f, 0.00f, 1.00f, 1.00f }, 0.0f  } },
    [OBJ_PLATAFORMA]      = { "Plataforma",      RUTA_OBSTACULOS "Plataforma.png",      SOLIDO,    { 1, 1 }, { HITBOX_RECT,    { 0.00f, 0.00f, 1.00f, 0.50f }, 0.0f  } },
    [OBJ_ENGRANAJE]       = { "Engranaje",       RUTA_DECO "Engranaje.png",             DECORADO,  { 2, 2 }, { HITBOX_NONE,    { 0 },                          0.0f  } },
    [OBJ_ROCAS]           = { "Rocas",           RUTA_DECO "Rocas.png",                 DECORADO,  { 1, 1 }, { HITBOX_NONE,    { 0 },                          0.0f  } },
    [OBJ_TECLADO]         = { "Teclado",         RUTA_DECO "Teclado.png",               DECORADO,  { 1, 1 }, { HITBOX_NONE,    { 0 },                          0.0f  } },
};

/* Una textura por TIPO (no por instancia)*/
static Texture2D g_texturas[OBJ_TYPE_COUNT];

/* ---------------------------
 * TEXTURAS
 * ---------------------------
 */
void Objects_LoadAssets(void)
{
    for (int i = 0; i < OBJ_TYPE_COUNT; i++) {
        const char *ruta = OBJECT_DEFS[i].texturePath;
        g_texturas[i] = (Texture2D){ 0 };

        if (ruta == NULL || !FileExists(ruta)) {
            TraceLog(LOG_WARNING, "OBJETOS: no se encontro la textura '%s'", ruta ? ruta : "(sin ruta)");
            continue;
        }

        g_texturas[i] = LoadTexture(ruta);
        if (g_texturas[i].id == 0) continue;

        /* Mipmaps + filtro trilineal: se ve suave al alejar el zoom del editor */
        GenTextureMipmaps(&g_texturas[i]);
        SetTextureFilter(g_texturas[i], TEXTURE_FILTER_TRILINEAR);
    }
}

void Objects_UnloadAssets(void)
{
    for (int i = 0; i < OBJ_TYPE_COUNT; i++) {
        if (g_texturas[i].id != 0) UnloadTexture(g_texturas[i]);
        g_texturas[i] = (Texture2D){ 0 };
    }
}

/* ---------------------------
 * CONSULTAS
 * ---------------------------
 */
bool Object_TypeValid(int tipo)
{
    return tipo >= 0 && tipo < OBJ_TYPE_COUNT;
}

const ObjectDef *Object_GetDef(int tipo)
{
    return Object_TypeValid(tipo) ? &OBJECT_DEFS[tipo] : NULL;
}

Rectangle Object_CellRect(int px, int py)
{
    return (Rectangle){ px * CASILLA, -(py + 1) * CASILLA, CASILLA, CASILLA };
}

Rectangle Object_RectAt(int tipo, int px, int py)
{
    const ObjectDef *d = Object_GetDef(tipo);
    if (!d) return Object_CellRect(px, py);

    /* Anclado por su esquina inferior izquierda en la casilla (px, py) */
    return (Rectangle){ px * CASILLA, -(py + d->tamanio.y) * CASILLA,
                        d->tamanio.x * CASILLA, d->tamanio.y * CASILLA };
}

Rectangle Object_Rect(const LevelObject *o)
{
    return Object_RectAt(o->tipo, o->px, o->py);
}

/* ---------------------------
 * VALIDACIÓN Y RELACIONES
 * ---------------------------
 */

/* Ancho y alto del objeto en casillas. Todos los tipos actuales son
 * cuadrados (1x1 o 2x2), por eso la rotación no cambia su área. */
static void TamanioCasillas(int tipo, int *w, int *h)
{
    const ObjectDef *d = Object_GetDef(tipo);
    *w = d ? (int)d->tamanio.x : 1;
    *h = d ? (int)d->tamanio.y : 1;
}

bool Object_Valido(const LevelObject *o)
{
    if (!o || !Object_TypeValid(o->tipo)) return false;
    if (o->rotacion < 0 || o->rotacion > 3) return false;

    int w, h;
    TamanioCasillas(o->tipo, &w, &h);
    return o->px >= 0 && o->px + w <= ANCHURA_MAXIMA &&
           o->py >= 0 && o->py + h <= ALTURA_MAXIMA;
}

bool Object_Ocupa(const LevelObject *o, int px, int py)
{
    int w, h;
    TamanioCasillas(o->tipo, &w, &h);
    return px >= o->px && px < o->px + w &&
           py >= o->py && py < o->py + h;
}

bool Object_SeEnciman(const LevelObject *a, const LevelObject *b)
{
    int aw, ah, bw, bh;
    TamanioCasillas(a->tipo, &aw, &ah);
    TamanioCasillas(b->tipo, &bw, &bh);
    return a->px < b->px + bw && b->px < a->px + aw &&
           a->py < b->py + bh && b->py < a->py + ah;
}

bool Object_Iguales(const LevelObject *a, const LevelObject *b)
{
    return a->tipo == b->tipo && a->px == b->px &&
           a->py == b->py && (a->rotacion & 3) == (b->rotacion & 3);
}

/* ---------------------------
 * ARCHIVO: una línea por objeto
 * ---------------------------
 */
bool Object_Escribir(FILE *archivo, const LevelObject *o)
{
    return fprintf(archivo, "%d %d %d %d\n", o->tipo, o->px, o->py, o->rotacion & 3) > 0;
}

bool Object_Leer(FILE *archivo, LevelObject *o)
{
    if (fscanf(archivo, "%d %d %d %d", &o->tipo, &o->px, &o->py, &o->rotacion) != 4)
        return false;   /* fin del archivo o línea dañada */

    o->rotacion &= 3;
    return true;        /* quien lee decide qué hacer si !Object_Valido(o) */
}

/* ---------------------------
 * HITBOX
 * ---------------------------
 */

/* Rota un punto alrededor de "centro" en pasos de 90° en sentido horario
 * (con y hacia abajo), igual que DrawTexturePro con ángulo positivo. */
static Vector2 RotarPunto(Vector2 p, Vector2 centro, int rotacion)
{
    float dx = p.x - centro.x, dy = p.y - centro.y;
    for (int i = 0; i < (rotacion & 3); i++) {
        float t = dx;
        dx = -dy;
        dy = t;
    }
    return (Vector2){ centro.x + dx, centro.y + dy };
}

bool Object_GetHitboxRect(const LevelObject *o, Rectangle *out)
{
    const ObjectDef *d = Object_GetDef(o->tipo);
    if (!d || d->hitbox.forma != HITBOX_RECT) return false;

    Rectangle area = Object_Rect(o);
    Vector2 centro = { area.x + area.width * 0.5f, area.y + area.height * 0.5f };

    /* Esquinas de la hitbox en el mundo, sin rotar... */
    Vector2 a = { area.x + d->hitbox.rect.x * area.width,
                  area.y + d->hitbox.rect.y * area.height };
    Vector2 b = { a.x + d->hitbox.rect.width  * area.width,
                  a.y + d->hitbox.rect.height * area.height };

    /* ...y rotadas junto con el dibujo. Con giros de 90° sigue siendo un
     * rectángulo alineado a los ejes. */
    a = RotarPunto(a, centro, o->rotacion);
    b = RotarPunto(b, centro, o->rotacion);

    *out = (Rectangle){ fminf(a.x, b.x), fminf(a.y, b.y), fabsf(b.x - a.x), fabsf(b.y - a.y) };
    return true;
}

bool Object_GetHitboxCircle(const LevelObject *o, Vector2 *centro, float *radio)
{
    const ObjectDef *d = Object_GetDef(o->tipo);
    if (!d || d->hitbox.forma != HITBOX_CIRCULO) return false;

    Rectangle area = Object_Rect(o);
    *centro = (Vector2){ area.x + area.width * 0.5f, area.y + area.height * 0.5f };
    *radio  = d->hitbox.radio * area.width; /* centrado: la rotación no lo cambia */
    return true;
}

bool Object_Collides(const LevelObject *o, Rectangle jugador)
{
    const ObjectDef *d = Object_GetDef(o->tipo);
    if (!d || d->categoria == DECORADO) return false;

    Rectangle r;
    Vector2 c;
    float radio;

    if (Object_GetHitboxRect(o, &r))             return CheckCollisionRecs(jugador, r);
    if (Object_GetHitboxCircle(o, &c, &radio))   return CheckCollisionCircleRec(c, radio, jugador);
    return false;
}

/* ---------------------------
 * DIBUJO
 * ---------------------------
 */

/* El estilo del editor se aplica como tinte: WHITE deja la imagen original. */
static Color StyleTint(ObjDrawStyle style)
{
    switch (style) {
    case DRAW_GHOST:    return Fade(WHITE, 0.45f);
    case DRAW_SELECTED: return (Color){ 120, 255, 120, 255 }; /* verde, como en GD */
    case DRAW_DANGER:   return (Color){ 255, 110, 110, 255 };
    default:            return WHITE;
    }
}

static void DibujarTextura(int tipo, int rotacion, Rectangle r, Color tint)
{
    Texture2D t = g_texturas[tipo];

    if (t.id == 0) { /* textura faltante: magenta para que se note */
        DrawRectangleRec(r, Fade(MAGENTA, tint.a / 255.0f));
        DrawRectangleLinesEx(r, 2.0f, BLACK);
        return;
    }

    Rectangle src = { 0, 0, (float)t.width, (float)t.height };
    Rectangle dst = { r.x + r.width * 0.5f, r.y + r.height * 0.5f, r.width, r.height };
    Vector2 origen = { r.width * 0.5f, r.height * 0.5f }; /* gira sobre su centro */
    DrawTexturePro(t, src, dst, origen, (float)((rotacion & 3) * 90), tint);
}

void Object_Draw(const LevelObject *o, ObjDrawStyle style)
{
    if (!Object_TypeValid(o->tipo)) return;
    DibujarTextura(o->tipo, o->rotacion, Object_Rect(o), StyleTint(style));
}

void Object_DrawInRect(int tipo, int rotacion, Rectangle r, ObjDrawStyle style)
{
    if (!Object_TypeValid(tipo)) return;
    DibujarTextura(tipo, rotacion, r, StyleTint(style));
}

void Object_DrawIcon(int tipo, Rectangle slot)
{
    const ObjectDef *d = Object_GetDef(tipo);
    if (!d) return;

    /* Cabe dentro de la casilla de la paleta sin deformarse */
    float escala = fminf(slot.width / d->tamanio.x, slot.height / d->tamanio.y);
    float w = d->tamanio.x * escala, h = d->tamanio.y * escala;
    Rectangle r = { slot.x + (slot.width - w) * 0.5f, slot.y + (slot.height - h) * 0.5f, w, h };
    DibujarTextura(tipo, 0, r, WHITE);
}

void Object_DrawHitbox(const LevelObject *o, Color color)
{
    Rectangle r;
    Vector2 c;
    float radio;

    if (Object_GetHitboxRect(o, &r))           DrawRectangleLinesEx(r, 2.0f, color);
    else if (Object_GetHitboxCircle(o, &c, &radio)) DrawCircleLinesV(c, radio, color);
}
