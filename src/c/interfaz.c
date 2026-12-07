#include "interfaz.h"
#include "config.h"
#include "escenario.h"
#include <math.h>

/* ------------------
 * UTILIDADES DE COLOR
 * ------------------
*/
static unsigned char AcotarByte(float valor)
{
    return (unsigned char)(valor < 0.0f ? 0.0f : (valor > 255.0f ? 255.0f : valor));
}

/* ------------------
 * Oscurece (factor < 1) o aclara (factor > 1) un color sin tocar su transparencia
 * ------------------
*/
static Color Sombrear(Color color, float factor)
{
    return (Color){ AcotarByte(color.r * factor), AcotarByte(color.g * factor), AcotarByte(color.b * factor), color.a };
}

/* ------------------
 * Versión gris y apagada de un color, para botones deshabilitados
 * ------------------
*/
static Color Deshabilitado(Color color)
{
    float gris = (color.r + color.g + color.b) / 3.0f * 0.55f;
    return (Color){ AcotarByte(gris), AcotarByte(gris), AcotarByte(gris + 8), color.a };
}

/* ------------------
 * Rectángulo reducido "d" píxeles por cada lado
 * ------------------
*/
static Rectangle Encoger(Rectangle r, float d)
{
    return (Rectangle){ r.x + d, r.y + d, r.width - 2 * d, r.height - 2 * d };
}

/* ------------------
 * ICONOS VECTORIALES
 * Coordenadas normalizadas en [-1, 1] escaladas por "escala". Cada icono se
 * dibuja dos veces: primero engrosado (contorno) y luego normal (relleno).
 * ------------------
*/
typedef struct {
    Vector2 centro;
    float escala;
    float rotacion;
    bool espejo;
    float engrosar;
    Color   color;
} Lapiz;

/* ------------------
 * Convierte un punto normalizado del icono a coordenadas de pantalla
 * ------------------
*/
static Vector2 LapizPunto(const Lapiz *lapiz, float x, float y)
{
    if (lapiz->espejo) x = -x;
    float c = cosf(lapiz->rotacion), s = sinf(lapiz->rotacion);
    float rx = x * c - y * s, ry = x * s + y * c;
    return (Vector2){ lapiz->centro.x + rx * lapiz->escala, lapiz->centro.y + ry * lapiz->escala };
}

/* ------------------
 * Línea con extremos redondeados (el grosor escala con el icono)
 * ------------------
*/
static void LapizLinea(const Lapiz *lapiz, float x0, float y0, float x1, float y1, float grosor)
{
    Vector2 a = LapizPunto(lapiz, x0, y0), b = LapizPunto(lapiz, x1, y1);
    float g = grosor * lapiz->escala + lapiz->engrosar;
    DrawLineEx(a, b, g, lapiz->color);
    DrawCircleV(a, g * 0.5f, lapiz->color);
    DrawCircleV(b, g * 0.5f, lapiz->color);
}

/* ------------------
 * Arco con ángulos en grados; creciente = horario en pantalla.
 * ------------------
*/
static void LapizArco(const Lapiz *lapiz, float cx, float cy, float radio, float ang0, float ang1, float grosor)
{
    const int segmentos = 18;
    float g = grosor * lapiz->escala + lapiz->engrosar;
    Vector2 previo = { 0 };
    for (int i = 0; i <= segmentos; i++) {
        float ang = (ang0 + (ang1 - ang0) * (float)i / segmentos) * DEG2RAD;
        Vector2 q = LapizPunto(lapiz, cx + cosf(ang) * radio, cy + sinf(ang) * radio);
        DrawCircleV(q, g * 0.5f, lapiz->color);
        if (i > 0) DrawLineEx(previo, q, g, lapiz->color);
        previo = q;
    }
}

/* ------------------
 * Triángulo relleno en coordenadas normalizadas del icono
 * ------------------
*/
static void LapizTriangulo(const Lapiz *lapiz, float x0, float y0, float x1, float y1, float x2, float y2)
{
    Vector2 v[3] = { LapizPunto(lapiz, x0, y0), LapizPunto(lapiz, x1, y1), LapizPunto(lapiz, x2, y2) };
    if (lapiz->engrosar > 0.0f) {
        Vector2 g = { (v[0].x + v[1].x + v[2].x) / 3.0f, (v[0].y + v[1].y + v[2].y) / 3.0f };
        for (int k = 0; k < 3; k++) {
            float dx = v[k].x - g.x, dy = v[k].y - g.y;
            float largo = sqrtf(dx * dx + dy * dy);
            if (largo > 0.001f) {
                v[k].x += dx / largo * lapiz->engrosar * 1.4f;
                v[k].y += dy / largo * lapiz->engrosar * 1.4f;
            }
        }
    }
    Escenario_DibujarTriangulo(v[0], v[1], v[2], lapiz->color);
}

/* ------------------
 * Rectángulo alineado a ejes (solo para iconos sin rotación).
 * ------------------
*/
static void LapizRect(const Lapiz *lapiz, float x, float y, float ancho, float alto)
{
    Vector2 a = LapizPunto(lapiz, x, y), b = LapizPunto(lapiz, x + ancho, y + alto);
    float g = lapiz->engrosar * 0.5f;
    Rectangle r = { fminf(a.x, b.x) - g, fminf(a.y, b.y) - g,
                    fabsf(b.x - a.x) + 2 * g, fabsf(b.y - a.y) + 2 * g };
    DrawRectangleRec(r, lapiz->color);
}

/* ------------------
 * Dibuja la forma de un icono; se llama dos veces (contorno y relleno)
 * ------------------
*/
static void FormaDeIcono(IconoInterfaz icono, const Lapiz *p, bool pasadaRelleno, Color detalle)
{
    Lapiz d = *p;   /* lápiz para detalles internos (solo en la pasada de relleno) */
    d.engrosar = 0.0f;
    d.color = detalle;

    switch (icono) {
    case ICONO_JUGAR:
        LapizTriangulo(p, -0.55f, -0.8f, -0.55f, 0.8f, 0.85f, 0.0f);
        break;

    case ICONO_DESHACER:
    case ICONO_REHACER:   /* REHACER = DESHACER en espejo */
        LapizArco(p, -0.35f, 0.55f, 0.75f, 270.0f, 360.0f, 0.32f);
        LapizTriangulo(p, -0.95f, -0.2f, -0.3f, -0.72f, -0.3f, 0.32f);
        break;

    case ICONO_BASURA:
        LapizRect(p, -0.55f, -0.45f, 1.1f, 1.3f);
        LapizLinea(p, -0.8f, -0.62f, 0.8f, -0.62f, 0.2f);
        LapizRect(p, -0.22f, -0.9f, 0.44f, 0.25f);
        if (pasadaRelleno) {
            LapizLinea(&d, -0.25f, -0.2f, -0.25f, 0.6f, 0.1f);
            LapizLinea(&d,  0.00f, -0.2f,  0.00f, 0.6f, 0.1f);
            LapizLinea(&d,  0.25f, -0.2f,  0.25f, 0.6f, 0.1f);
        }
        break;

    case ICONO_CUADRICULA:
        for (int i = 0; i < 4; i++) {
            float t = -0.8f + i * (1.6f / 3.0f);
            LapizLinea(p, t, -0.8f, t, 0.8f, 0.13f);
            LapizLinea(p, -0.8f, t, 0.8f, t, 0.13f);
        }
        break;

    case ICONO_GUARDAR:   /* disquete */
        LapizRect(p, -0.8f, -0.8f, 1.6f, 1.6f);
        if (pasadaRelleno) {
            LapizRect(&d, -0.45f, -0.8f, 0.85f, 0.55f);
            LapizRect(&d, -0.55f, 0.1f, 1.1f, 0.7f);
        }
        break;

    case ICONO_ACERCAR:
    case ICONO_ALEJAR:
        LapizLinea(p, 0.3f, 0.3f, 0.85f, 0.85f, 0.32f);
        LapizArco(p, -0.18f, -0.18f, 0.55f, 0.0f, 360.0f, 0.2f);
        LapizLinea(p, -0.42f, -0.18f, 0.06f, -0.18f, 0.16f);
        if (icono == ICONO_ACERCAR) LapizLinea(p, -0.18f, -0.42f, -0.18f, 0.06f, 0.16f);
        break;

    case ICONO_FLECHA_IZQ:
    case ICONO_FLECHA_DER:
    case ICONO_FLECHA_ARR:
    case ICONO_FLECHA_ABA:   /* la orientación la da p->rotacion */
        LapizLinea(p, -0.75f, 0.0f, 0.1f, 0.0f, 0.42f);
        LapizTriangulo(p, 0.9f, 0.0f, 0.05f, -0.72f, 0.05f, 0.72f);
        break;

    case ICONO_GIRAR_HORARIO:
    case ICONO_GIRAR_ANTIHORARIO: {   /* ANTIHORARIO = HORARIO en espejo */
        const float radio = 0.6f, cy = 0.05f, fin = 200.0f;
        LapizArco(p, 0.0f, cy, radio, -60.0f, fin, 0.26f);
        float a = fin * DEG2RAD;
        float px = cosf(a) * radio, py = cy + sinf(a) * radio;   /* punto final del arco */
        float tx = -sinf(a), ty = cosf(a);                       /* tangente (horario)   */
        float nx = cosf(a), ny = sinf(a);                        /* normal radial        */
        LapizTriangulo(p, px + tx * 0.5f, py + ty * 0.5f,
                          px + nx * 0.36f - tx * 0.05f, py + ny * 0.36f - ty * 0.05f,
                          px - nx * 0.36f - tx * 0.05f, py - ny * 0.36f - ty * 0.05f);
    } break;

    default:
        break;
    }
}

void Interfaz_DibujarIcono(IconoInterfaz icono, Vector2 centro, float tamanio, Color relleno, Color contorno)
{
    if (icono == ICONO_NINGUNO) return;

    Lapiz p = { centro, tamanio, 0.0f, false, 5.0f, contorno };
    switch (icono) {
    case ICONO_REHACER:
    case ICONO_GIRAR_ANTIHORARIO: p.espejo = true;     break;
    case ICONO_FLECHA_IZQ:        p.rotacion = PI;           break;
    case ICONO_FLECHA_ARR:        p.rotacion = -PI * 0.5f;   break;
    case ICONO_FLECHA_ABA:        p.rotacion =  PI * 0.5f;   break;
    default: break;
    }

    FormaDeIcono(icono, &p, false, contorno);   /* contorno */
    p.engrosar = 0.0f;
    p.color = relleno;
    FormaDeIcono(icono, &p, true, contorno);    /* relleno  */
}

/* ------------------
 * TEXTO
 * ------------------
*/
int Interfaz_AjustarTamanioTexto(const char *texto, float anchoMaximo, int tamanioMaximo, int tamanioMinimo)
{
    for (int s = tamanioMaximo; s > tamanioMinimo; s--) {
        if (MeasureText(texto, s) <= anchoMaximo) return s;
    }
    return tamanioMinimo;
}

void Interfaz_DibujarTextoContorno(const char *texto, float x, float y, int tamanio, Color color, Color contorno)
{
    int grosor = tamanio >= 20 ? 2 : 1;
    int ix = (int)x, iy = (int)y;
    for (int dx = -grosor; dx <= grosor; dx++) {
        for (int dy = -grosor; dy <= grosor; dy++) {
            if (dx || dy) DrawText(texto, ix + dx, iy + dy, tamanio, contorno);
        }
    }
    DrawText(texto, ix, iy, tamanio, color);
}

void Interfaz_DibujarTextoCentrado(const char *texto, Vector2 centro, int tamanio, Color color, Color contorno)
{
    int ancho = MeasureText(texto, tamanio);
    Interfaz_DibujarTextoContorno(texto, centro.x - ancho * 0.5f, centro.y - tamanio * 0.5f, tamanio, color, contorno);
}

/* ------------------
 * BOTONES
 * ------------------
*/
bool Interfaz_BotonContiene(const BotonInterfaz *boton, Vector2 punto)
{
    if (boton->forma == FORMA_REDONDO) {
        Vector2 c = { boton->area.x + boton->area.width * 0.5f, boton->area.y + boton->area.height * 0.5f };
        return CheckCollisionPointCircle(punto, c, boton->area.width * 0.5f);
    }
    return CheckCollisionPointRec(punto, boton->area);
}

/* ------------------
 * Botón circular estilo GD: sombra, borde, cuerpo y brillo (dy = desplazamiento al presionarlo)
 * ------------------
*/
static void DibujarBotonRedondo(const BotonInterfaz *boton, Color base, float dy, Color rellenoIcono)
{
    float radio = boton->area.width * 0.5f;
    Vector2 c = { boton->area.x + radio, boton->area.y + boton->area.height * 0.5f + dy };

    DrawCircleV((Vector2){ c.x, c.y + 4 - dy }, radio, (Color){ 0, 0, 0, 90 });   /* sombra */
    DrawCircleV(c, radio, boton->activo ? WHITE : COL_TEXTO_CONTORNO);
    DrawCircleV(c, radio - 4, Sombrear(base, 0.62f));
    DrawCircleV(c, radio - 7, base);
    DrawEllipse((int)c.x, (int)(c.y - radio * 0.38f), radio * 0.55f, radio * 0.26f, (Color){ 255, 255, 255, 55 });

    Interfaz_DibujarIcono(boton->icono, c, radio * 0.5f, rellenoIcono, COL_TEXTO_CONTORNO);
}

/* ------------------
 * Botón rectangular o ranura con texto y/o icono (dy = desplazamiento al presionarlo)
 * ------------------
*/
static void DibujarBotonRectangular(const BotonInterfaz *boton, Color base, float dy, Color rellenoIcono)
{
    Rectangle r = boton->area;
    r.y += dy;
    const float redondeo = (boton->forma == FORMA_RANURA) ? 0.14f : 0.22f;

    DrawRectangleRounded((Rectangle){ r.x, r.y + 4 - dy, r.width, r.height }, redondeo, 8, (Color){ 0, 0, 0, 90 });
    DrawRectangleRounded(r, redondeo, 8, boton->activo ? WHITE : COL_TEXTO_CONTORNO);
    Rectangle interior = Encoger(r, boton->activo ? 4.0f : 3.0f);
    DrawRectangleRounded(interior, redondeo, 8, Sombrear(base, 0.68f));
    Rectangle cara = Encoger(interior, 3.0f);
    cara.height -= 2.0f;   /* borde inferior más oscuro = relieve */
    DrawRectangleRounded(cara, redondeo, 8, base);
    DrawRectangleRounded((Rectangle){ cara.x + 4, cara.y + 3, cara.width - 8, cara.height * 0.4f },
                         0.5f, 8, (Color){ 255, 255, 255, 40 });

    Vector2 c = { r.x + r.width * 0.5f, r.y + r.height * 0.5f };
    float ladoMenor = fminf(r.width, r.height);

    if (boton->icono != ICONO_NINGUNO && boton->etiqueta) {
        Interfaz_DibujarIcono(boton->icono, (Vector2){ c.x, r.y + r.height * 0.36f }, ladoMenor * 0.17f, rellenoIcono, COL_TEXTO_CONTORNO);
        int tamanio = Interfaz_AjustarTamanioTexto(boton->etiqueta, cara.width - 12, 18, 10);
        Interfaz_DibujarTextoCentrado(boton->etiqueta, (Vector2){ c.x, r.y + r.height * 0.76f }, tamanio, WHITE, COL_TEXTO_CONTORNO);
    } else if (boton->icono != ICONO_NINGUNO) {
        Interfaz_DibujarIcono(boton->icono, c, ladoMenor * 0.27f, rellenoIcono, COL_TEXTO_CONTORNO);
    } else if (boton->etiqueta) {
        int tamanio = Interfaz_AjustarTamanioTexto(boton->etiqueta, cara.width - 14, 22, 10);
        Interfaz_DibujarTextoCentrado(boton->etiqueta, c, tamanio, WHITE, COL_TEXTO_CONTORNO);
    }
}

void Interfaz_DibujarBoton(const BotonInterfaz *boton, bool sobreElBoton, bool presionado)
{
    Color base = boton->color;
    if (!boton->habilitado)  base = Deshabilitado(base);
    else if (sobreElBoton)   base = Sombrear(base, 1.15f);

    float dy = (presionado && boton->habilitado) ? 3.0f : 0.0f;
    Color rellenoIcono = boton->habilitado ? WHITE : (Color){ 190, 190, 190, 255 };

    if (boton->forma == FORMA_REDONDO) DibujarBotonRedondo(boton, base, dy, rellenoIcono);
    else                               DibujarBotonRectangular(boton, base, dy, rellenoIcono);
}
