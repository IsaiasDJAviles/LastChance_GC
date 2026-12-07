#ifndef PASILLO_H
#define PASILLO_H

#include "config.h"
#include "objetos.h"
#include "lista.h"
#include <stdbool.h>

/* ------------------
 * PASILLOS: techo y suelo de la nave y del wave.
 * ------------------
*/

/* ------------------
 * Un tramo del plano: desde xInicio hasta el siguiente tramo.
 * ------------------
*/
typedef struct {
    float xInicio;
    TipoVehiculo vehiculo;
    int piso;
    bool hayTecho;
} TramoPasillo;

#define PASILLO_MAX_TRAMOS  512

typedef struct {
    TramoPasillo tramos[PASILLO_MAX_TRAMOS];   /* tramos[0] siempre es el cubo inicial */
    int          cantidad;
} PlanoPasillos;

/* ------------------
 * Límites que usa la física del jugador en cada paso (y del mundo, px).
 * ------------------
*/
typedef struct {
    float pisoY;
    float techoY;
    bool hayTecho;
} LimitesPasillo;

/* ------------------
 * Techo y suelo vivos durante el juego. Los *Objetivo* son a donde se
 * dirigen; los otros se acercan a VELOCIDAD_PASILLO.
 * ------------------
*/
typedef struct {
    float pisoY, techoY;
    float pisoObjetivoY, techoObjetivoY;
    bool  hayTecho;        /* ¿el techo debe estar activo? (false = se retira hacia arriba) */
} EstadoPasillo;

/* ------------------
 * Regla del piso: fila del suelo del pasillo que genera ese portal.
 * Para un portal de cubo siempre es 0.
 * ------------------
*/
int Pasillo_PisoDePortal(const ObjetoNivel *portal);

/* ------------------
 * Plano completo del nivel (para el editor). Los portales se ordenan por x;
 * si dos coinciden gana el que está después en la lista. Con más de
 * PASILLO_MAX_TRAMOS - 1 portales los sobrantes se ignoran.
 * ------------------
*/
void Pasillo_ConstruirPlano(const struct nodo *lista, PlanoPasillos *plano);
const TramoPasillo *Pasillo_TramoEnX(const PlanoPasillos *plano, float x);

/* ------------------
 * Estado vivo (para el juego)
 *  Pasillo_Reiniciar      = cubo sobre el suelo base, sin techo
 *  Pasillo_AplicarPortal  = el jugador tocó un portal
 *  Pasillo_Actualizar     = desliza suelo y techo hacia su objetivo
 *  Pasillo_Limites        = lo que necesita la física del jugador
 * ------------------
*/
void Pasillo_Reiniciar(EstadoPasillo *pasillo);
void Pasillo_AplicarPortal(EstadoPasillo *pasillo, const ObjetoNivel *portal);
void Pasillo_Actualizar(EstadoPasillo *pasillo, float tiempoTranscurrido);
LimitesPasillo Pasillo_Limites(const EstadoPasillo *pasillo);

#endif