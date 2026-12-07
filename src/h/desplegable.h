#ifndef DESPLEGABLE_H
#define DESPLEGABLE_H

#include "raylib.h"
#include "config.h"
#include <stdbool.h>

/*
 * MENÚ DESPLEGABLE
 */
typedef struct {
    Rectangle caja;       /* botón cerrado; las opciones salen debajo (o arriba si no caben) */
    int seleccion;  /* índice de la opción elegid*/
    bool abierto;
    int hover; 
    bool usoMouse;
} Desplegable;

Desplegable Desplegable_Crear(float x, float y, float ancho, int seleccion);

/* ------------------
 * Procesa el mouse. Devuelve true si la selección cambió en este frame.
 * ------------------
*/
bool Desplegable_Actualizar(Desplegable *desplegable, int cantidad);

/* ------------------
 * Dibujar después del resto de la interfaz, para que la lista quede encima.
 * ------------------
*/
void Desplegable_Dibujar(const Desplegable *desplegable, const char *const *opciones, int cantidad);

#endif
