#ifndef MUSICA_H
#define MUSICA_H

#include "raylib.h"
#include "config.h"
#include <stdbool.h>

/*
 * MÚSICA DE LOS NIVELES (como en Geometry Dash)
 *
 *   Jugador muere    -> Musica_Pausar()
 *   Jugador reaparece-> Musica_Reiniciar()   (vuelve al segundo 0)
 *   Pausa con P      -> Musica_Pausar() / Musica_Reanudar()
 *   Salir del juego  -> Musica_Detener()
 *
 * Solo hay UNA pista cargada a la vez (un mp3 en streaming), la del nivel
 * que se está editando o jugando. Musica_Actualizar() se llama UNA vez por
 * frame en el ciclo principal: raylib necesita que se le pida rellenar el
 * búfer de audio, si no, la música se corta.
 */

/* Pistas disponibles (carpeta music/). El número es el que se guarda en el
 * .txt del nivel, así que solo agregar al final para no cambiar los demás. */
typedef enum {
    PISTA_NINGUNA = -1,
    PISTA_BADLAND,
    PISTA_INFILTRATION,
    PISTA_THERMODYNAMIX,

    PISTA_CANTIDAD
} PistaId;

/* Ciclo de vida: Musica_Init DESPUÉS de InitWindow; Musica_Cerrar ANTES de CloseWindow. */
void Musica_Init(void);
void Musica_Cerrar(void);

/* Catálogo (para el menú desplegable) */
bool        Musica_PistaValida(int pista);
const char *Musica_Nombre(int pista);   /* PISTA_NINGUNA -> "Sin musica" */

/* Elegir la pista del nivel. Carga el mp3 (descarga el anterior).
 * Devuelve false si el archivo no existe; en ese caso queda sin música. */
bool Musica_Seleccionar(int pista);
int  Musica_Actual(void);

/* Control de reproducción */
void Musica_Reproducir(void);   /* desde el inicio                         */
void Musica_Pausar(void);       /* al morir o al pausar con P              */
void Musica_Reanudar(void);     /* al quitar la pausa                      */
void Musica_Reiniciar(void);    /* al reaparecer: segundo 0 y a sonar      */
void Musica_Detener(void);      /* al salir del nivel o volver al editor   */
void Musica_Actualizar(void);   /* una vez por frame                       */

bool  Musica_Sonando(void);
float Musica_Segundos(void);    /* tiempo reproducido de la pista actual   */

#endif /* MUSICA_H */
