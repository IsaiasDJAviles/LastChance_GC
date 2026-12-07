#include "escenario.h"
#include "config.h"
#include "objetos.h"
#include <math.h>

void Escenario_DibujarTriangulo(Vector2 a, Vector2 b, Vector2 c, Color color)
{
    float cruz = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    if (cruz < 0.0f) DrawTriangle(a, b, c, color);
    else             DrawTriangle(a, c, b, color);
}

void Escenario_DibujarContornoTriangulo(Vector2 a, Vector2 b, Vector2 c, float grosor, Color color)
{
    DrawLineEx(a, b, grosor, color);
    DrawLineEx(b, c, grosor, color);
    DrawLineEx(c, a, grosor, color);
    float radio = grosor * 0.5f;
    DrawCircleV(a, radio, color);
    DrawCircleV(b, radio, color);
    DrawCircleV(c, radio, color);
}

Rectangle Escenario_MundoVisible(Camera2D camara)
{
    Vector2 a = GetScreenToWorld2D((Vector2){ 0, 0 }, camara);
    Vector2 b = GetScreenToWorld2D((Vector2){ (float)GetScreenWidth(), (float)GetScreenHeight() }, camara);
    return (Rectangle){ a.x, a.y, b.x - a.x, b.y - a.y };
}

void Escenario_DibujarFondo(Camera2D camara)
{
    const float celda = 220.0f;      /* tamaño de los cuadros decorativos */
    const float parallax = 0.15f;    /* se mueven más lento que el mundo  */
    const int ancho = GetScreenWidth(), alto = GetScreenHeight();

    ClearBackground(COL_FONDO);

    float sx = camara.target.x * parallax;
    float sy = camara.target.y * parallax;
    int i0 = (int)floorf(sx / celda);
    int j0 = (int)floorf(sy / celda);
    int columnas = (int)(ancho / celda) + 2;
    int filas    = (int)(alto  / celda) + 2;

    for (int i = 0; i < columnas; i++) {
        for (int j = 0; j < filas; j++) {
            int ci = i0 + i, cj = j0 + j;
            Rectangle r = { ci * celda - sx + 5, cj * celda - sy + 5, celda - 10, celda - 10 };
            unsigned hash = ((unsigned)ci * 73856093u) ^ ((unsigned)cj * 19349663u);
            if (hash % 3u == 0u) DrawRectangleRec(r, COL_FONDO_CUADRO);
            DrawRectangleLinesEx(r, 3, COL_FONDO_LINEA);
        }
    }
    DrawRectangleGradientV(0, 0, ancho, alto, (Color){ 0, 0, 0, 0 }, (Color){ 0, 0, 30, 90 });
}

void Escenario_DibujarSuelo(Rectangle vista, float pisoY)
{
    float izquierda = vista.x - CASILLA;
    float derecha   = vista.x + vista.width + CASILLA;
    float fondo     = vista.y + vista.height + CASILLA;
    if (fondo <= pisoY) return;   /* el suelo quedó debajo de la pantalla... o arriba, no se ve */

    DrawRectangleRec((Rectangle){ izquierda, pisoY, derecha - izquierda, fondo - pisoY }, COL_SUELO);

    const float bloque = CASILLA * 4.0f;
    for (float x = floorf(izquierda / bloque) * bloque; x < derecha; x += bloque) {
        for (float y = pisoY; y < fondo; y += bloque) {
            DrawRectangleLinesEx((Rectangle){ x + 6, y + 6, bloque - 12, bloque - 12 }, 4, COL_SUELO_LINEA);
        }
    }
    DrawRectangleRec((Rectangle){ izquierda, pisoY - 2, derecha - izquierda, 4 }, COL_SUELO_BORDE);
}

void Escenario_DibujarTecho(Rectangle vista, float techoY)
{
    float izquierda = vista.x - CASILLA;
    float derecha   = vista.x + vista.width + CASILLA;
    float arriba    = vista.y - CASILLA;
    if (techoY <= arriba) return;   /* el techo está por encima de la pantalla */

    DrawRectangleRec((Rectangle){ izquierda, arriba, derecha - izquierda, techoY - arriba }, COL_SUELO);

    const float bloque = CASILLA * 4.0f;
    for (float x = floorf(izquierda / bloque) * bloque; x < derecha; x += bloque) {
        for (float y = techoY - bloque; y + bloque > arriba; y -= bloque) {
            DrawRectangleLinesEx((Rectangle){ x + 6, y + 6, bloque - 12, bloque - 12 }, 4, COL_SUELO_LINEA);
        }
    }
    DrawRectangleRec((Rectangle){ izquierda, techoY - 2, derecha - izquierda, 4 }, COL_SUELO_BORDE);
}

void Escenario_DibujarCuadricula(Rectangle vista)
{
    float arriba = vista.y;
    float abajo  = fminf(vista.y + vista.height, 0.0f);   /* solo sobre el suelo */
    if (arriba >= 0.0f) return;

    float izquierda = fmaxf(vista.x, 0.0f);                /* solo zona editable  */
    float derecha   = vista.x + vista.width;
    if (derecha <= izquierda) return;

    int x0 = (int)floorf(izquierda / CASILLA);
    int x1 = (int)ceilf(derecha / CASILLA);
    for (int i = x0; i <= x1; i++) {
        DrawLineV((Vector2){ i * CASILLA, arriba }, (Vector2){ i * CASILLA, abajo }, COL_CUADRICULA);
    }
    int y0 = (int)floorf(arriba / CASILLA);
    for (int j = y0; j <= 0; j++) {
        DrawLineV((Vector2){ izquierda, j * CASILLA }, (Vector2){ derecha, j * CASILLA }, COL_CUADRICULA);
    }
}

void Escenario_DibujarObjetos(const struct nodo *lista, Rectangle vista)
{
    for (const struct nodo *aux = lista; aux; aux = aux->link) {
        if (CheckCollisionRecs(Objetos_Rect(&aux->dato), vista))
            Objetos_Dibujar(&aux->dato, ESTILO_NORMAL);
    }
}

void Escenario_DibujarPasillos(const PlanoPasillos *plano, Rectangle vista, float finX, float zoom)
{
    const float px = 1.0f / zoom;   /* 1 píxel de pantalla en unidades de mundo */

    for (int i = 1; i < plano->cantidad; i++) {
        const TramoPasillo *tramo = &plano->tramos[i];
        if (!tramo->hayTecho) continue;

        float x0 = tramo->xInicio;
        float x1 = (i + 1 < plano->cantidad) ? plano->tramos[i + 1].xInicio : fmaxf(finX, x0 + CASILLA * 4.0f);
        if (x1 < vista.x || x0 > vista.x + vista.width) continue;

        float pisoY  = -(float)tramo->piso * CASILLA;
        float techoY = pisoY - (float)ALTURA_PASILLO * CASILLA;
        Color color = Objetos_ColorVehiculo(tramo->vehiculo);

        /* Franja translúcida: lo que queda dentro del pasillo */
        DrawRectangleRec((Rectangle){ x0, techoY, x1 - x0, pisoY - techoY }, Fade(color, 0.12f));

        /* Suelo y techo del tramo, y el borde donde empieza */
        DrawLineEx((Vector2){ x0, pisoY },  (Vector2){ x1, pisoY },  4.0f * px, Fade(color, 0.9f));
        DrawLineEx((Vector2){ x0, techoY }, (Vector2){ x1, techoY }, 4.0f * px, Fade(color, 0.9f));
        DrawLineEx((Vector2){ x0, techoY }, (Vector2){ x0, pisoY },  3.0f * px, Fade(color, 0.9f));

        const char *nombre = (tramo->vehiculo == VEHICULO_NAVE) ? "NAVE" : "WAVE";
        int tamanio = (int)(18.0f * px);
        if (tamanio < 12) tamanio = 12;
        DrawText(TextFormat("%s  suelo %d", nombre, tramo->piso), (int)(x0 + 6.0f * px), (int)(techoY + 6.0f * px), tamanio, Fade(WHITE, 0.95f));
    }
}
