#ifndef CINEMATICA_H
#define CINEMATICA_H

#include "raylib.h"
#include "guion.h"
#include <stdbool.h>

/* ------------------
 * Estado de la animación en curso. Vive en main (estático).
 * ------------------
*/
typedef struct {
    int numeroNivel;             /* nivel que se juega al terminar */
    ColaVinetas cola;            /* la viñeta actual es la del frente */
    int totalVinetas;
    float tiempoVineta;
    float tiempoTotal;           /* no se reinicia entre viñetas: para lo que gira o flota */
    bool textoCompleto;          /* el subtítulo ya se mostró entero */
    bool pausada;

    bool terminada;              /* la escena principal lo consume: empezar el nivel */
    bool salidaSolicitada;       /* la escena principal lo consume: volver al menú   */
} Cinematica;

/* ------------------
 * Recursos compartidos por las tres animaciones (una sola vez en main).
 * Cargar DESPUÉS de Objetos_CargarRecursos y Musica_Iniciar.
 * ------------------
*/
void Cinematica_CargarRecursos(void);
void Cinematica_LiberarRecursos(void);

/* ------------------
 * Cinematica_Iniciar prepara la animación que va antes del nivel indicado.
 * Cinematica_Terminar vacía la cola y detiene la música.
 * ------------------
*/
void Cinematica_Iniciar(Cinematica *cinematica, int numeroNivel);
void Cinematica_Terminar(Cinematica *cinematica);
void Cinematica_Actualizar(Cinematica *cinematica, float tiempoTranscurrido);
void Cinematica_Dibujar(const Cinematica *cinematica);

#endif
