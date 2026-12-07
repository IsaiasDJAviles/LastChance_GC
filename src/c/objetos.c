#include "objetos.h"
#include "rlgl.h"
#include <math.h>
#include <stddef.h>

/* ------------------
 * REGISTRO DE TIPOS DE OBJETO
 * Una fila por tipo. Las hitbox son relativas al área del objeto (0..1).
 * Los valores de tamaño e hitbox son un punto de partida: ajústalos a tus
 * PNG viendo las hitbox en el juego (tecla H).
 * ------------------
*/
static const DefObjeto DEFS_OBJETOS[OBJ_CANTIDAD] = {
    /*                        nombre             textura                                 categoría  tamaño    hitbox                                                                  rotable  vehículo */
    [OBJ_PINCHO]          = { "Pincho",          RUTA_OBSTACULOS "Pincho.png",          OBSTACULO, { 1, 1 }, { HITBOX_RECTANGULO, { 0.40f, 0.35f, 0.20f, 0.50f }, 0.0f  }, true,  VEHICULO_NINGUNO },
    [OBJ_SIERRA]          = { "Sierra",          RUTA_OBSTACULOS "Sierra.png",          OBSTACULO, { 2, 2 }, { HITBOX_CIRCULO,    { 0 },                          0.38f }, true,  VEHICULO_NINGUNO },
    [OBJ_BLOQUE]          = { "Bloque",          RUTA_OBSTACULOS "Bloque.png",          SOLIDO,    { 1, 1 }, { HITBOX_RECTANGULO, { 0.00f, 0.00f, 1.00f, 1.00f }, 0.0f  }, true,  VEHICULO_NINGUNO },
    [OBJ_BLOQUE_DECORADO] = { "Bloque decorado", RUTA_OBSTACULOS "Bloque_decorado.png", SOLIDO,    { 1, 1 }, { HITBOX_RECTANGULO, { 0.00f, 0.00f, 1.00f, 1.00f }, 0.0f  }, true,  VEHICULO_NINGUNO },
    [OBJ_PLATAFORMA]      = { "Plataforma",      RUTA_OBSTACULOS "Plataforma.png",      SOLIDO,    { 1, 1 }, { HITBOX_RECTANGULO, { 0.00f, 0.00f, 1.00f, 0.50f }, 0.0f  }, true,  VEHICULO_NINGUNO },
    [OBJ_ENGRANAJE]       = { "Engranaje",       RUTA_DECO "Engranaje.png",             DECORADO,  { 2, 2 }, { HITBOX_NINGUNA,    { 0 },                          0.0f  }, true,  VEHICULO_NINGUNO },
    [OBJ_ROCAS]           = { "Rocas",           RUTA_DECO "Rocas.png",                 DECORADO,  { 1, 1 }, { HITBOX_NINGUNA,    { 0 },                          0.0f  }, true,  VEHICULO_NINGUNO },
    [OBJ_TECLADO]         = { "Teclado",         RUTA_DECO "Teclado.png",               DECORADO,  { 1, 1 }, { HITBOX_NINGUNA,    { 0 },                          0.0f  }, true,  VEHICULO_NINGUNO },
    [OBJ_PORTAL_CUBO]     = { "Portal cubo",     RUTA_PORTALES "PortalCubo.png",        PORTAL,    { 1, 3 }, { HITBOX_RECTANGULO, { 0.20f, 0.00f, 0.60f, 1.00f }, 0.0f  }, false, VEHICULO_CUBO    },
    [OBJ_PORTAL_NAVE]     = { "Portal nave",     RUTA_PORTALES "PortalNave.png",        PORTAL,    { 1, 3 }, { HITBOX_RECTANGULO, { 0.20f, 0.00f, 0.60f, 1.00f }, 0.0f  }, false, VEHICULO_NAVE    },
    [OBJ_PORTAL_WAVE]     = { "Portal wave",     RUTA_PORTALES "PortalWave.png",        PORTAL,    { 1, 3 }, { HITBOX_RECTANGULO, { 0.20f, 0.00f, 0.60f, 1.00f }, 0.0f  }, false, VEHICULO_WAVE    },
};

/* ------------------
 * Una textura por TIPO (no por instancia)
 * ------------------
*/
static Texture2D g_texturas[OBJ_CANTIDAD];

/* ------------------
 * TEXTURAS
 * ------------------
*/
void Objetos_CargarRecursos(void)
{
    for (int i = 0; i < OBJ_CANTIDAD; i++) {
        const char *ruta = DEFS_OBJETOS[i].rutaTextura;
        g_texturas[i] = (Texture2D){ 0 };

        if (ruta == NULL || !FileExists(ruta)) {
            if (DEFS_OBJETOS[i].categoria == PORTAL)
                TraceLog(LOG_INFO, "OBJETOS: '%s' aun no existe; el portal se dibuja por codigo", ruta ? ruta : "(sin ruta)");
            else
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

void Objetos_LiberarRecursos(void)
{
    for (int i = 0; i < OBJ_CANTIDAD; i++) {
        if (g_texturas[i].id != 0) UnloadTexture(g_texturas[i]);
        g_texturas[i] = (Texture2D){ 0 };
    }
}

/* ------------------
 * CONSULTAS
 * ------------------
*/
bool Objetos_TipoValido(int tipo)
{
    return tipo >= 0 && tipo < OBJ_CANTIDAD;
}

const DefObjeto *Objetos_ObtenerDef(int tipo)
{
    return Objetos_TipoValido(tipo) ? &DEFS_OBJETOS[tipo] : NULL;
}

Rectangle Objetos_RectCasilla(int px, int py)
{
    return (Rectangle){ px * CASILLA, -(py + 1) * CASILLA, CASILLA, CASILLA };
}

Rectangle Objetos_RectEn(int tipo, int px, int py)
{
    const DefObjeto *def = Objetos_ObtenerDef(tipo);
    if (!def) return Objetos_RectCasilla(px, py);

    /* Anclado por su esquina inferior izquierda en la casilla (px, py) */
    return (Rectangle){ px * CASILLA, -(py + def->tamanio.y) * CASILLA,
                        def->tamanio.x * CASILLA, def->tamanio.y * CASILLA };
}

Rectangle Objetos_Rect(const ObjetoNivel *objeto)
{
    return Objetos_RectEn(objeto->tipo, objeto->px, objeto->py);
}

/* ------------------
 * VALIDACIÓN Y RELACIONES
 * Todo en casillas enteras; no depende de texturas ni de la ventana.
 * ------------------
*/
void Objetos_TamanioCasillas(int tipo, int *ancho, int *alto)
{
    const DefObjeto *def = Objetos_ObtenerDef(tipo);
    *ancho = def ? (int)def->tamanio.x : 1;
    *alto  = def ? (int)def->tamanio.y : 1;
}

bool Objetos_Valido(const ObjetoNivel *objeto)
{
    if (!objeto || !Objetos_TipoValido(objeto->tipo)) return false;
    if (objeto->rotacion < 0 || objeto->rotacion > 3) return false;

    int ancho, alto;
    Objetos_TamanioCasillas(objeto->tipo, &ancho, &alto);
    return objeto->px >= 0 && objeto->px + ancho <= ANCHURA_MAXIMA &&
           objeto->py >= 0 && objeto->py + alto  <= ALTURA_MAXIMA;
}

bool Objetos_Ocupa(const ObjetoNivel *objeto, int px, int py)
{
    int ancho, alto;
    Objetos_TamanioCasillas(objeto->tipo, &ancho, &alto);
    return px >= objeto->px && px < objeto->px + ancho &&
           py >= objeto->py && py < objeto->py + alto;
}

bool Objetos_SeEncima(const ObjetoNivel *a, const ObjetoNivel *b)
{
    int aAncho, aAlto, bAncho, bAlto;
    Objetos_TamanioCasillas(a->tipo, &aAncho, &aAlto);
    Objetos_TamanioCasillas(b->tipo, &bAncho, &bAlto);
    return a->px < b->px + bAncho && b->px < a->px + aAncho &&
           a->py < b->py + bAlto  && b->py < a->py + aAlto;
}

bool Objetos_Iguales(const ObjetoNivel *a, const ObjetoNivel *b)
{
    return a->tipo == b->tipo && a->px == b->px &&
           a->py == b->py && (a->rotacion & 3) == (b->rotacion & 3);
}

void Objetos_AnclarEnCursor(int tipo, int cx, int cy, int *px, int *py)
{
    int ancho, alto;
    Objetos_TamanioCasillas(tipo, &ancho, &alto);
    *px = cx - (ancho - 1) / 2;
    *py = cy - (alto  - 1) / 2;
}

bool Objetos_EsPortal(const ObjetoNivel *objeto)
{
    const DefObjeto *def = Objetos_ObtenerDef(objeto->tipo);
    return def && def->categoria == PORTAL;
}

TipoVehiculo Objetos_VehiculoDePortal(const ObjetoNivel *objeto)
{
    const DefObjeto *def = Objetos_ObtenerDef(objeto->tipo);
    if (!def || def->categoria != PORTAL) return VEHICULO_NINGUNO;
    return (TipoVehiculo)def->vehiculo;
}

Color Objetos_ColorVehiculo(TipoVehiculo vehiculo)
{
    switch (vehiculo) {
    case VEHICULO_NAVE: return COL_VEHICULO_NAVE;
    case VEHICULO_WAVE: return COL_VEHICULO_WAVE;
    default:            return COL_VEHICULO_CUBO;
    }
}

/* ------------------
 * ARCHIVO: una línea por objeto
 * ------------------
*/
bool Objetos_Escribir(FILE *archivo, const ObjetoNivel *objeto)
{
    return fprintf(archivo, "%d %d %d %d\n", objeto->tipo, objeto->px, objeto->py, objeto->rotacion & 3) > 0;
}

bool Objetos_Leer(FILE *archivo, ObjetoNivel *objeto)
{
    if (fscanf(archivo, "%d %d %d %d", &objeto->tipo, &objeto->px, &objeto->py, &objeto->rotacion) != 4)
        return false;   /* fin del archivo o línea dañada */

    objeto->rotacion &= 3;
    return true;        /* quien lee decide qué hacer si !Objetos_Valido(objeto) */
}

/* ------------------
 * HITBOX
 * ------------------
*/

/* ------------------
 * Rota un punto alrededor de "centro" en pasos de 90° en sentido horario
 * (con y hacia abajo), igual que DrawTexturePro con ángulo positivo.
 * ------------------
*/
static Vector2 RotarPunto(Vector2 punto, Vector2 centro, int rotacion)
{
    float dx = punto.x - centro.x, dy = punto.y - centro.y;
    for (int i = 0; i < (rotacion & 3); i++) {
        float temporal = dx;
        dx = -dy;
        dy = temporal;
    }
    return (Vector2){ centro.x + dx, centro.y + dy };
}

bool Objetos_ObtenerHitboxRect(const ObjetoNivel *objeto, Rectangle *salida)
{
    const DefObjeto *def = Objetos_ObtenerDef(objeto->tipo);
    if (!def || def->hitbox.forma != HITBOX_RECTANGULO) return false;

    Rectangle area = Objetos_Rect(objeto);
    Vector2 centro = { area.x + area.width * 0.5f, area.y + area.height * 0.5f };

    /* Esquinas de la hitbox en el mundo, sin rotar... */
    Vector2 a = { area.x + def->hitbox.rectangulo.x * area.width,
                  area.y + def->hitbox.rectangulo.y * area.height };
    Vector2 b = { a.x + def->hitbox.rectangulo.width  * area.width,
                  a.y + def->hitbox.rectangulo.height * area.height };

    a = RotarPunto(a, centro, objeto->rotacion);
    b = RotarPunto(b, centro, objeto->rotacion);

    *salida = (Rectangle){ fminf(a.x, b.x), fminf(a.y, b.y), fabsf(b.x - a.x), fabsf(b.y - a.y) };
    return true;
}

bool Objetos_ObtenerHitboxCirculo(const ObjetoNivel *objeto, Vector2 *centro, float *radio)
{
    const DefObjeto *def = Objetos_ObtenerDef(objeto->tipo);
    if (!def || def->hitbox.forma != HITBOX_CIRCULO) return false;

    Rectangle area = Objetos_Rect(objeto);
    *centro = (Vector2){ area.x + area.width * 0.5f, area.y + area.height * 0.5f };
    *radio  = def->hitbox.radio * area.width;   /* centrado: la rotación no lo cambia */
    return true;
}

bool Objetos_Colisiona(const ObjetoNivel *objeto, Rectangle cajaJugador)
{
    const DefObjeto *def = Objetos_ObtenerDef(objeto->tipo);
    if (!def || def->categoria == DECORADO) return false;

    Rectangle rectangulo;
    Vector2 centro;
    float radio;

    if (Objetos_ObtenerHitboxRect(objeto, &rectangulo))               return CheckCollisionRecs(cajaJugador, rectangulo);
    if (Objetos_ObtenerHitboxCirculo(objeto, &centro, &radio))  return CheckCollisionCircleRec(centro, radio, cajaJugador);
    return false;
}

/* ------------------
 * DIBUJO
 * ------------------
*/

/* ------------------
 * El estilo del editor se aplica como tinte: WHITE deja la imagen original.
 * ------------------
*/
static Color TinteDeEstilo(EstiloDibujo estilo)
{
    switch (estilo) {
    case ESTILO_FANTASMA:      return Fade(WHITE, 0.45f);
    case ESTILO_SELECCIONADO:  return (Color){ 120, 255, 120, 255 };   /* verde, como en GD */
    case ESTILO_PELIGRO:       return (Color){ 255, 110, 110, 255 };
    default:                   return WHITE;
    }
}

/* ------------------
 * Portal: resplandor + anillo elíptico del color del vehículo
 * ------------------
*/
static void DibujarPortalProcedural(int vehiculo, Rectangle r, Color tinte)
{
    Color base = Objetos_ColorVehiculo((TipoVehiculo)vehiculo);
    base = (Color){ (unsigned char)(base.r * tinte.r / 255), (unsigned char)(base.g * tinte.g / 255),
                    (unsigned char)(base.b * tinte.b / 255), tinte.a };
    float alfa = tinte.a / 255.0f;

    Vector2 c = { r.x + r.width * 0.5f, r.y + r.height * 0.5f };
    float rx = r.width * 0.36f, ry = r.height * 0.48f;

    DrawEllipse((int)c.x, (int)c.y, rx, ry, Fade(base, 0.20f * alfa));

    rlPushMatrix();
    rlTranslatef(c.x, c.y, 0.0f);
    rlScalef(rx, ry, 1.0f);
    DrawRing((Vector2){ 0, 0 }, 0.80f, 1.00f, 0.0f, 360.0f, 48, Fade(base, alfa));
    DrawRing((Vector2){ 0, 0 }, 0.56f, 0.64f, 0.0f, 360.0f, 48, Fade(WHITE, 0.55f * alfa));
    rlPopMatrix();

    float u = r.width * 0.12f;                       /* unidad del glifo */
    float grosor = fmaxf(2.0f, r.width * 0.07f);
    Color glifo = Fade(WHITE, alfa);

    switch (vehiculo) {
    case VEHICULO_NAVE:
        DrawLineEx((Vector2){ c.x - u * 1.3f, c.y + u }, (Vector2){ c.x + u * 1.4f, c.y }, grosor, glifo);
        DrawLineEx((Vector2){ c.x + u * 1.4f, c.y }, (Vector2){ c.x - u * 1.3f, c.y - u }, grosor, glifo);
        DrawLineEx((Vector2){ c.x - u * 1.3f, c.y - u }, (Vector2){ c.x - u * 1.3f, c.y + u }, grosor, glifo);
        break;
    case VEHICULO_WAVE:
        DrawLineEx((Vector2){ c.x - u * 1.6f, c.y + u }, (Vector2){ c.x - u * 0.5f, c.y - u }, grosor, glifo);
        DrawLineEx((Vector2){ c.x - u * 0.5f, c.y - u }, (Vector2){ c.x + u * 0.5f, c.y + u }, grosor, glifo);
        DrawLineEx((Vector2){ c.x + u * 0.5f, c.y + u }, (Vector2){ c.x + u * 1.6f, c.y - u }, grosor, glifo);
        break;
    default:
        DrawRectangleLinesEx((Rectangle){ c.x - u * 1.2f, c.y - u * 1.2f, u * 2.4f, u * 2.4f }, grosor, glifo);
        break;
    }
}

/* ------------------
 * Dibuja la textura de un tipo dentro de "r", girada según "rotacion" (0 a 3)
 * ------------------
*/
static void DibujarTextura(int tipo, int rotacion, Rectangle r, Color tinte)
{
    Texture2D textura = g_texturas[tipo];
    const DefObjeto *def = &DEFS_OBJETOS[tipo];

    if (textura.id == 0) {
        if (def->categoria == PORTAL) {   /* todavía sin PNG: dibujo por código */
            DibujarPortalProcedural(def->vehiculo, r, tinte);
            return;
        }
        /* textura faltante: magenta para que se note */
        DrawRectangleRec(r, Fade(MAGENTA, tinte.a / 255.0f));
        DrawRectangleLinesEx(r, 2.0f, BLACK);
        return;
    }

    Rectangle origen = { 0, 0, (float)textura.width, (float)textura.height };
    Rectangle destino = { r.x + r.width * 0.5f, r.y + r.height * 0.5f, r.width, r.height };
    Vector2 pivote = { r.width * 0.5f, r.height * 0.5f };   /* gira sobre su centro */
    DrawTexturePro(textura, origen, destino, pivote, (float)((rotacion & 3) * 90), tinte);
}

void Objetos_Dibujar(const ObjetoNivel *objeto, EstiloDibujo estilo)
{
    if (!Objetos_TipoValido(objeto->tipo)) return;
    DibujarTextura(objeto->tipo, objeto->rotacion, Objetos_Rect(objeto), TinteDeEstilo(estilo));
}

void Objetos_DibujarEnRect(int tipo, int rotacion, Rectangle r, EstiloDibujo estilo)
{
    if (!Objetos_TipoValido(tipo)) return;
    DibujarTextura(tipo, rotacion, r, TinteDeEstilo(estilo));
}

void Objetos_DibujarIcono(int tipo, Rectangle ranura)
{
    const DefObjeto *def = Objetos_ObtenerDef(tipo);
    if (!def) return;

    /* Cabe dentro de la casilla de la paleta sin deformarse */
    float escala = fminf(ranura.width / def->tamanio.x, ranura.height / def->tamanio.y);
    float ancho = def->tamanio.x * escala, alto = def->tamanio.y * escala;
    Rectangle r = { ranura.x + (ranura.width - ancho) * 0.5f, ranura.y + (ranura.height - alto) * 0.5f, ancho, alto };
    DibujarTextura(tipo, 0, r, WHITE);
}

void Objetos_DibujarHitbox(const ObjetoNivel *objeto, Color color)
{
    Rectangle rectangulo;
    Vector2 centro;
    float radio;

    if (Objetos_ObtenerHitboxRect(objeto, &rectangulo))                    DrawRectangleLinesEx(rectangulo, 2.0f, color);
    else if (Objetos_ObtenerHitboxCirculo(objeto, &centro, &radio))  DrawCircleLinesV(centro, radio, color);
}
