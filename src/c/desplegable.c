#include "desplegable.h"

Desplegable Desplegable_Crear(float x, float y, float ancho, int seleccion)
{
    return (Desplegable){
        .caja      = { x, y, ancho, DESPLEGABLE_ALTO },
        .seleccion = seleccion,
        .abierto   = false,
        .hover     = -1,
        .usoMouse  = false,
    };
}

/* ------------------
 * Rectángulo de la opción i. Si la lista no cabe hacia abajo en la ventana,
 * se abre hacia arriba (por ejemplo, si el menú está en el panel inferior).
 * ------------------
*/
static Rectangle RectOpcion(const Desplegable *desplegable, int i, int cantidad)
{
    float alto = desplegable->caja.height;
    bool haciaArriba = desplegable->caja.y + desplegable->caja.height + cantidad * alto > (float)GetScreenHeight();
    float y = haciaArriba ? desplegable->caja.y - (cantidad - i) * alto
                          : desplegable->caja.y + (i + 1) * alto;
    return (Rectangle){ desplegable->caja.x, y, desplegable->caja.width, alto };
}

bool Desplegable_Actualizar(Desplegable *desplegable, int cantidad)
{
    Vector2 mouse = GetMousePosition();
    bool clic = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    bool sobreCaja = CheckCollisionPointRec(mouse, desplegable->caja);
    int anterior = desplegable->seleccion;

    desplegable->hover = -1;
    if (desplegable->abierto) {
        for (int i = 0; i < cantidad; i++)
            if (CheckCollisionPointRec(mouse, RectOpcion(desplegable, i, cantidad))) desplegable->hover = i;
    }

    /* Mientras está abierto, todo el mouse es del menú: así un clic fuera
     * solo lo cierra y no coloca un objeto por accidente. */
    desplegable->usoMouse = sobreCaja || desplegable->abierto;

    if (clic) {
        if (sobreCaja)                     desplegable->abierto = !desplegable->abierto;
        else if (desplegable->abierto) {
            if (desplegable->hover >= 0)   desplegable->seleccion = desplegable->hover;
            desplegable->abierto = false;
        }
    }

    return desplegable->seleccion != anterior;
}

/* ------------------
 * Escribe el texto alineado a la izquierda y centrado verticalmente dentro de "r"
 * ------------------
*/
static void TextoCentradoVertical(const char *texto, Rectangle r, Color color)
{
    int y = (int)(r.y + (r.height - DESPLEGABLE_TEXTO) * 0.5f);
    DrawText(texto, (int)r.x + 12, y, DESPLEGABLE_TEXTO, color);
}

void Desplegable_Dibujar(const Desplegable *desplegable, const char *const *opciones, int cantidad)
{
    Vector2 mouse = GetMousePosition();
    const char *actual = (desplegable->seleccion >= 0 && desplegable->seleccion < cantidad)
                         ? opciones[desplegable->seleccion] : "-";

    /* Caja cerrada: opción actual + flecha */
    bool sobreCaja = CheckCollisionPointRec(mouse, desplegable->caja);
    DrawRectangleRec(desplegable->caja, sobreCaja ? COL_DESPLEGABLE_HOVER : COL_DESPLEGABLE);
    DrawRectangleLinesEx(desplegable->caja, 2.0f, COL_PANEL_BORDE);
    TextoCentradoVertical(actual, desplegable->caja, RAYWHITE);

    float fx = desplegable->caja.x + desplegable->caja.width - 22.0f;
    float fy = desplegable->caja.y + desplegable->caja.height * 0.5f;
    if (desplegable->abierto) DrawTriangle((Vector2){ fx, fy + 5 }, (Vector2){ fx + 12, fy + 5 }, (Vector2){ fx + 6, fy - 5 }, RAYWHITE);
    else                      DrawTriangle((Vector2){ fx, fy - 5 }, (Vector2){ fx + 6, fy + 5 }, (Vector2){ fx + 12, fy - 5 }, RAYWHITE);

    if (!desplegable->abierto) return;

    /* Lista de opciones */
    for (int i = 0; i < cantidad; i++) {
        Rectangle r = RectOpcion(desplegable, i, cantidad);
        Color fondo = (i == desplegable->hover) ? COL_DESPLEGABLE_HOVER : COL_DESPLEGABLE;
        DrawRectangleRec(r, fondo);
        DrawRectangleLinesEx(r, 1.0f, COL_PANEL_BORDE);
        if (i == desplegable->seleccion)
            DrawRectangle((int)r.x, (int)r.y, 6, (int)r.height, COL_DESPLEGABLE_ELEG);
        TextoCentradoVertical(opciones[i], r, RAYWHITE);
    }
}
