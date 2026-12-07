#ifndef JUGADOR_H
#define JUGADOR_H

#include "raylib.h"
#include "config.h"
#include "objetos.h"
#include "pasillo.h"
#include <stdbool.h>

/* ------------------
 * JUGADOR con tres vehículos: CUBO, NAVE y WAVE.
 * ------------------
*/
typedef struct {
    Vector2 pos;
    float vy; 
    float rotacion;
    TipoVehiculo vehiculo;
    bool enSuelo; 
    bool pegadoTecho;
    Vector2 estela[WAVE_ESTELA_PUNTOS];
    int estelaCantidad;
    int estelaDireccion;
} Jugador;

/* ------------------
 * Texturas de los vehículos
 * ------------------
*/
void Jugador_CargarRecursos(void);
void Jugador_LiberarRecursos(void);

/* ------------------
 * Pone al jugador en la salida: cubo, sobre el suelo base, en x = media casilla.
 * ------------------
*/
void Jugador_Iniciar(Jugador *jugador);

/* ------------------
 * Cambia de vehículo (al tocar un portal). Si es el mismo no hace nada.
 * ------------------
*/
void Jugador_CambiarVehiculo(Jugador *jugador, TipoVehiculo vehiculo);

/* ------------------
 * Avanza UN paso fijo de física
 * Devuelve false si el jugador murió en este paso.
 * ------------------
*/
bool Jugador_Paso(Jugador *jugador, float tiempoTranscurrido, bool mantenido, LimitesPasillo limites, const ObjetoNivel *const *cercanos, int cantidad);

/* ------------------
 * Cajas de colisión en el mundo.
 *  Cuerpo: la sólida (suelo, techo, bloques, portales).
 *  CajaPeligro= la pequeña, que es la que mata con pinchos y sierras.
 * ------------------
*/
Rectangle Jugador_Cuerpo(const Jugador *jugador);
Rectangle Jugador_CajaPeligro(const Jugador *jugador);

const char *Jugador_NombreVehiculo(TipoVehiculo vehiculo);

void Jugador_Dibujar(const Jugador *jugador);
void Jugador_DibujarHitboxes(const Jugador *jugador);

#endif
