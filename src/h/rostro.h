#ifndef ROSTRO_H
#define ROSTRO_H

#include "raylib.h"
#include <stdbool.h>

/* ------------------
 * ROSTRO DEL VILLANO
 * ------------------
*/
typedef enum {
    EXPRESION_NEUTRO,
    EXPRESION_FELIZ,
    EXPRESION_ENOJADO,
    EXPRESION_TRISTE,

    EXPRESION_CANTIDAD
} ExpresionRostro;

/* ------------------
 * Carga ROSTRO_MALLA y ROSTRO_TEXTURA.
 * ------------------
*/
bool Rostro_Cargar(void);
void Rostro_Liberar(void);
bool Rostro_Disponible(void);

/* ------------------
 * Morphing: coloca la malla entre dos expresiones.
 * avance = 0 -> desde, avance = 1 -> hasta.
 * ------------------
*/
void Rostro_Expresar(ExpresionRostro desde, ExpresionRostro hasta, float avance);

/* ------------------
 * Dibuja el rostro en el origen de la pila de matrices, mirando hacia +Z.
 * Mide aproximadamente 1.5 de ancho por 1.8 de alto.
 * ------------------
*/
void Rostro_Dibujar(float tiempo, Color colorPiel, Color colorOjos);

#endif
