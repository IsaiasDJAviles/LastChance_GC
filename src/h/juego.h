#ifndef JUEGO_H
#define JUEGO_H

#include "raylib.h"
#include "nivel.h"
#include "jugador.h"
#include "pasillo.h"
#include <stdbool.h>

#define JUEGO_MAX_PARTICULAS   40
#define JUEGO_MAX_CERCANOS     512

typedef struct {
    Vector2 pos, vel;
    float vida, vidaMaxima, tamanio;
    Color color;
} Particula;

typedef enum {
    JUEGO_JUGANDO,
    JUEGO_MUERTO,
    JUEGO_COMPLETADO
} EstadoJuego;

/* ------------------
 * ESCENA DE JUEGO
 * ------------------
*/
typedef struct {
    const Nivel *nivel;
    Jugador jugador;
    EstadoPasillo pasillo;
    Camera2D camara;
    float camaraY;
    EstadoJuego estado;
    bool pausado;
    float acumulador;          
    float temporizadorEstado;
    float finX;
    float mejorProgreso;
    int   intentos;
    bool saltoBloqueado;               /* evita actuar con el mismo clic que inició el juego */
    bool mostrarHitboxes;
    bool salidaSolicitada;             /* la escena principal lo consume */

    /* Juego en cadena (se abrió desde el menú) */
    bool enCadena;                     /* al completar se ofrece el siguiente nivel */
    int  siguienteNivel;               /* número del siguiente nivel disponible; 0 = era el último */
    bool siguienteNivelSolicitado;     /* la escena principal lo consume */
    bool botonFinalPresionado;         /* el clic empezó sobre el botón SIGUIENTE NIVEL */
    const ObjetoNivel *cercanos[JUEGO_MAX_CERCANOS];
    int cantidadCercanos;
    Particula particulas[JUEGO_MAX_PARTICULAS];
} Juego;

/* ------------------
 * Juego_Iniciar elige la pista del nivel y empieza el primer intento.
 * Juego_Terminar detiene la música (al volver al editor).
 * ------------------
*/
void Juego_Iniciar(Juego *juego, const Nivel *nivel);
void Juego_Terminar(Juego *juego);

/* ------------------
 * Activa el modo en cadena. Se llama DESPUÉS de Juego_Iniciar.
 * siguienteNivel: número del nivel que sigue (0 si este es el último).
 * Al completar el nivel aparece el botón SIGUIENTE NIVEL (o VOLVER AL MENU
 * en el último); al presionarlo se levanta siguienteNivelSolicitado
 * (o salidaSolicitada) para que main cambie de nivel.
 * ------------------
*/
void Juego_ActivarCadena(Juego *juego, int siguienteNivel);
void Juego_Actualizar(Juego *juego, float tiempoTranscurrido);
void Juego_Dibujar(const Juego *juego);

#endif 
