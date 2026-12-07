#ifndef ESCENARIO_H
#define ESCENARIO_H

#include "raylib.h"
#include "lista.h"
#include "pasillo.h"

/* ------------------
 * DIBUJO DEL ESCENARIO, compartido por el editor y el juego
 * ------------------
*/

/* ------------------
 * raylib necesita los vértices en sentido antihorario (visto en pantalla);
 * estas funciones aceptan cualquier orden.
 * ------------------
*/
void Escenario_DibujarTriangulo(Vector2 a, Vector2 b, Vector2 c, Color color);
void Escenario_DibujarContornoTriangulo(Vector2 a, Vector2 b, Vector2 c, float grosor, Color color);

Rectangle Escenario_MundoVisible(Camera2D camara);
void Escenario_DibujarFondo(Camera2D camara);

/* ------------------
 * Suelo: ocupa desde pisoY hacia abajo. Techo: desde techoY hacia arriba..
 * ------------------
*/
void Escenario_DibujarSuelo(Rectangle vista, float pisoY);
void Escenario_DibujarTecho(Rectangle vista, float techoY);

void Escenario_DibujarCuadricula(Rectangle vista);   /* solo sobre el suelo base y en la zona editable */
void Escenario_DibujarObjetos(const struct nodo *lista, Rectangle vista);

/* ------------------
 * Vista previa de los pasillos en el EDITOR.
 * ------------------
*/
void Escenario_DibujarPasillos(const PlanoPasillos *plano, Rectangle vista, float finX, float zoom);

#endif
