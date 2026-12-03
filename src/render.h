#ifndef RENDER_H
#define RENDER_H

#include "raylib.h"
#include "level.h"

/* Dibujo del mundo compartido por el editor y el juego, para que lo que
 * ves al editar sea exactamente lo que ves al jugar. */

void      Render_Triangle(Vector2 a, Vector2 b, Vector2 c, Color color);
void      Render_TriangleOutline(Vector2 a, Vector2 b, Vector2 c, float thick, Color color);

Rectangle Render_VisibleWorld(Camera2D cam);   /* rectángulo de mundo en pantalla */
void      Render_Background(Camera2D cam);     /* fondo con parallax (espacio pantalla) */
void      Render_Ground(Rectangle view);       /* dentro de BeginMode2D */
void      Render_Grid(Rectangle view);         /* dentro de BeginMode2D */
void      Render_Objects(const Level *level, Rectangle view);

#endif /* RENDER_H */
