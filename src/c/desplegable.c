#include "desplegable.h"

Desplegable Desplegable_Crear(float x, float y, int seleccion)
{
    return (Desplegable){
        .caja      = { x, y, DESPLEGABLE_ANCHO, DESPLEGABLE_ALTO },
        .seleccion = seleccion,
        .abierto   = false,
        .hover     = -1,
        .usoMouse  = false,
    };
}

/* 
*Si la lista no cabe hacia abajo en la ventana, se abre hacia arriba */
static Rectangle RectOpcion(const Desplegable *d, int i, int cantidad)
{
    float alto = d->caja.height;
    bool haciaArriba = d->caja.y + d->caja.height + cantidad * alto > (float)GetScreenHeight();
    float y = haciaArriba ? d->caja.y - (cantidad - i) * alto
                          : d->caja.y + (i + 1) * alto;
    return (Rectangle){ d->caja.x, y, d->caja.width, alto };
}

bool Desplegable_Actualizar(Desplegable *d, int cantidad)
{
    Vector2 mouse = GetMousePosition();
    bool clic = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    bool sobreCaja = CheckCollisionPointRec(mouse, d->caja);
    int anterior = d->seleccion;

    d->hover = -1;
    if (d->abierto) {
        for (int i = 0; i < cantidad; i++)
            if (CheckCollisionPointRec(mouse, RectOpcion(d, i, cantidad))) d->hover = i;
    }

    /* Mientras está abierto, todo el mouse es del menú: así un clic fuera
     * solo lo cierra y no coloca un objeto por accidente. 
     
     */
    d->usoMouse = sobreCaja || d->abierto;

    if (clic) {
        if (sobreCaja)            d->abierto = !d->abierto;
        else if (d->abierto) {
            if (d->hover >= 0)    d->seleccion = d->hover;
            d->abierto = false;
        }
    }

    return d->seleccion != anterior;
}

static void TextoCentradoV(const char *texto, Rectangle r, Color color)
{
    int y = (int)(r.y + (r.height - DESPLEGABLE_TEXTO) * 0.5f);
    DrawText(texto, (int)r.x + 12, y, DESPLEGABLE_TEXTO, color);
}

void Desplegable_Dibujar(const Desplegable *d, const char *const *opciones, int cantidad)
{
    Vector2 mouse = GetMousePosition();
    const char *actual = (d->seleccion >= 0 && d->seleccion < cantidad) ? opciones[d->seleccion] : "-";

    /* Caja cerrada: opción actual + flecha */
    bool sobreCaja = CheckCollisionPointRec(mouse, d->caja);
    DrawRectangleRec(d->caja, sobreCaja ? COL_DESPLEGABLE_HOVER : COL_DESPLEGABLE);
    DrawRectangleLinesEx(d->caja, 2.0f, COL_PANEL_EDGE);
    TextoCentradoV(actual, d->caja, RAYWHITE);

    float fx = d->caja.x + d->caja.width - 22.0f;
    float fy = d->caja.y + d->caja.height * 0.5f;
    if (d->abierto) DrawTriangle((Vector2){ fx, fy + 5 }, (Vector2){ fx + 12, fy + 5 }, (Vector2){ fx + 6, fy - 5 }, RAYWHITE);
    else            DrawTriangle((Vector2){ fx, fy - 5 }, (Vector2){ fx + 6, fy + 5 }, (Vector2){ fx + 12, fy - 5 }, RAYWHITE);

    if (!d->abierto) return;

    /* Lista de opciones */
    for (int i = 0; i < cantidad; i++) {
        Rectangle r = RectOpcion(d, i, cantidad);
        Color fondo = (i == d->hover) ? COL_DESPLEGABLE_HOVER : COL_DESPLEGABLE;
        DrawRectangleRec(r, fondo);
        DrawRectangleLinesEx(r, 1.0f, COL_PANEL_EDGE);
        if (i == d->seleccion)
            DrawRectangle((int)r.x, (int)r.y, 6, (int)r.height, COL_DESPLEGABLE_ELEG);
        TextoCentradoV(opciones[i], r, RAYWHITE);
    }
}
