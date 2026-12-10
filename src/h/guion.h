#ifndef GUION_H
#define GUION_H

#include "raylib.h"
#include "rostro.h"
#include <stdbool.h>

/* ------------------
 * GUION DE LAS ANIMACIONES
 * Cada animación es una COLA de viñetas (se reproducen en orden y se van
 * sacando del frente) y cada viñeta tiene una LISTA SIMPLE de cuadros clave.
 * Para cambiar la historia solo hay que editar guion.c.
 * ------------------
*/

/* ------------------
 * Lugar donde ocurre la viñeta (cómo se dibuja está en cinematica.c)
 * ------------------
*/
typedef enum {
    ESCENARIO_ESCRITORIO,   /* los programas de la computadora          */
    ESCENARIO_LABERINTO,    /* el interior del programa malicioso       */
    ESCENARIO_PORTALES,     /* pasillo con los tres portales            */
    ESCENARIO_WAVE,         /* demostración de cómo se maneja el wave   */
    ESCENARIO_GUARIDA       /* el cuarto del villano                    */
} EscenarioVineta;

/* ------------------
 * Quién dice el texto (define el nombre y el color del subtítulo)
 * ------------------
*/
typedef enum {
    HABLA_NARRADOR,
    HABLA_CUBO,
    HABLA_VILLANO
} Hablante;

/* ------------------
 * CUADRO CLAVE (keyframe): cómo está la toma en un segundo de la viñeta.
 * Entre dos cuadros todo se interpola.
 * ------------------
*/
typedef struct {
    float tiempo;                  /* segundos desde que empezó la viñeta */
    Vector3 posicionCamara;
    Vector3 objetivoCamara;
    float campoVision;             /* grados: menos = más acercamiento */
    Vector3 posicionHeroe;
    ExpresionRostro expresion;     /* del villano; solo importa en la guarida */
} CuadroClave;

struct nodo_cuadro
{
    CuadroClave dato;
    struct nodo_cuadro *link;
};

typedef struct {
    EscenarioVineta escenario;
    Hablante hablante;
    float duracion;                /* segundos */
    const char *texto;             /* '\n' separa los dos renglones */
    struct nodo_cuadro *cuadros;   /* ordenados por tiempo */
} Vineta;

struct nodo_vineta
{
    Vineta dato;
    struct nodo_vineta *link;
};

typedef struct {
    struct nodo_vineta *frente, *final;
    int cantidad;
} ColaVinetas;

/* ------------------
 * Llena la cola con la animación que va ANTES del nivel indicado (1..3).
 * Devuelve false si ese nivel no tiene animación.
 * ------------------
*/
bool Guion_Cargar(ColaVinetas *cola, int numeroNivel);

/* ------------------
 * Quita la viñeta del frente y libera sus cuadros
 * ------------------
*/
void Guion_Desencolar(ColaVinetas *cola);
void Guion_Vaciar(ColaVinetas *cola);

/* ------------------
 * Suma de las duraciones de lo que queda en la cola (segundos)
 * ------------------
*/
float Guion_Duracion(const ColaVinetas *cola);

/* ------------------
 * Cuadro interpolado en el segundo indicado. En expresionDesde y
 * expresionHasta deja las dos poses del rostro y en avance cuánto va de una
 * a la otra (0..1).
 * ------------------
*/
CuadroClave Guion_Interpolar(const Vineta *vineta, float tiempo,
                             ExpresionRostro *expresionDesde, ExpresionRostro *expresionHasta, float *avance);

#endif
