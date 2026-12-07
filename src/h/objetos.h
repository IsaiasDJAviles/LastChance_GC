#ifndef OBJETOS_H
#define OBJETOS_H

#include "raylib.h"
#include "config.h"
#include <stdbool.h>
#include <stdio.h>

/* ------------------
 * Cada objeto separa LO QUE SE VE (una textura PNG) de LO QUE CHOCA
 * (una hitbox simple: rectanguloángulo o círculo).
 * ------------------
*/

/* ------------------
 * Forma de la hitbox
 * ------------------
*/
typedef enum {
    HITBOX_NINGUNA,
    HITBOX_RECTANGULO,
    HITBOX_CIRCULO
} FormaHitbox;

/* ------------------
 * Cómo reacciona el jugador al tocar el objeto
 * ------------------
*/
typedef enum {
    DECORADO,
    OBSTACULO,
    SOLIDO,
    PORTAL
} CategoriaObjeto;

/* ------------------
 * Vehículos del jugador
 * ------------------
*/
typedef enum {
    VEHICULO_NINGUNO = -1,
    VEHICULO_CUBO,
    VEHICULO_NAVE,
    VEHICULO_WAVE,

    VEHICULO_CANTIDAD
} TipoVehiculo;

/* ------------------
 * Tipos de objeto. El número es el que se guarda en el .txt del nivel:
 * agregar siempre AL FINAL (antes de OBJ_CANTIDAD) para no romper niveles.
 * ------------------
*/
typedef enum {
    OBJ_PINCHO,
    OBJ_SIERRA,
    OBJ_BLOQUE,
    OBJ_BLOQUE_DECORADO,
    OBJ_PLATAFORMA,

    OBJ_ENGRANAJE,
    OBJ_ROCAS,
    OBJ_TECLADO,

    OBJ_PORTAL_CUBO,
    OBJ_PORTAL_NAVE,
    OBJ_PORTAL_WAVE,

    OBJ_CANTIDAD
} TipoObjeto;

/* ------------------
 * Hitbox relativa al área del objeto, con rotación 0
 * ------------------
*/
typedef struct {
    FormaHitbox forma;
    Rectangle rectangulo;
    float radio;
} DefHitbox;

/* ------------------
 * Definición de un tipo (datos compartidos por todas sus instancias).
 *  rotable  = false: el editor nunca lo gira (portales).
 *  vehiculo = vehículo al que cambia, solo para portales (si no, VEHICULO_NINGUNO).
 * ------------------
*/
typedef struct {
    const char *nombre;
    const char *rutaTextura;
    CategoriaObjeto categoria;
    Vector2 tamanio;      /* en casillas */
    DefHitbox hitbox;
    bool rotable;
    int vehiculo;
} DefObjeto;

/* ------------------
 * Instancia colocada en el nivel. Lo que va guardado en la lista :)
 * ------------------
*/
typedef struct {
    int tipo; 
    int px, py; 
    int rotacion;
} ObjetoNivel;

/* ------------------
 * Estilo con el que se dibuja un objeto
 * ------------------
*/
typedef enum {
    ESTILO_NORMAL,
    ESTILO_FANTASMA,  
    ESTILO_SELECCIONADO, 
    ESTILO_PELIGRO 
} EstiloDibujo;

/* ------------------
 * Carga de texturas
 * ------------------
*/
void Objetos_CargarRecursos(void);
void Objetos_LiberarRecursos(void);

bool Objetos_TipoValido(int tipo);
const DefObjeto *Objetos_ObtenerDef(int tipo);

/* ------------------
 * Validación
 * ------------------
*/
bool Objetos_Valido(const ObjetoNivel *objeto);

/* ------------------
 * Relaciones entre objetos (en casillas, sin texturas).
 * ------------------
*/
void Objetos_TamanioCasillas(int tipo, int *ancho, int *alto);
bool Objetos_Ocupa(const ObjetoNivel *objeto, int px, int py);  
bool Objetos_SeEncima(const ObjetoNivel *a, const ObjetoNivel *b);
bool Objetos_Iguales(const ObjetoNivel *a, const ObjetoNivel *b);

/* ------------------
 * Dada la casilla bajo el cursor, devuelve el ancla (esquina inferior
 * izquierda) del objeto para que quede centrado en el cursor. Los objetos
 * de 1x1 y 2x2 quedan anclados en la casilla del cursor; los de 1x3
 * (portales) quedan con su casilla central bajo el cursor.
 * ------------------
*/
void Objetos_AnclarEnCursor(int tipo, int cx, int cy, int *px, int *py);

/* ------------------
 * Portales:
 * ------------------
*/
bool Objetos_EsPortal(const ObjetoNivel *objeto);
TipoVehiculo Objetos_VehiculoDePortal(const ObjetoNivel *objeto);
Color  Objetos_ColorVehiculo(TipoVehiculo vehiculo);   /* color del vehículo y de su portal */

/* ------------------
 * Formato de texto de UN objeto: "tipo px py rotacion".
 * ------------------
*/
bool Objetos_Escribir(FILE *archivo, const ObjetoNivel *objeto);
 // Objetos_Leer devuelve false al llegar al final o si la línea está dañada.
 // No descarta objetos fuera de rango: eso lo decide quien carga el nivel
bool Objetos_Leer(FILE *archivo, ObjetoNivel *objeto);

/* ------------------
 * Áreas en el mundo (px). Recordar: hacia arriba la y es negativa.
 * ------------------
*/
Rectangle Objetos_RectCasilla(int px, int py);
Rectangle Objetos_RectEn(int tipo, int px, int py);
Rectangle Objetos_Rect(const ObjetoNivel *objeto);

/* ------------------
 * Hitbox en el mundo, ya girada con el dibujo.
 * ------------------
*/
bool Objetos_ObtenerHitboxRect(const ObjetoNivel *objeto, Rectangle *salida);
bool Objetos_ObtenerHitboxCirculo(const ObjetoNivel *objeto, Vector2 *centro, float *radio);

/* ------------------
 * ¿La caja del jugador toca la hitbox del objeto?
 * ------------------
*/
bool Objetos_Colisiona(const ObjetoNivel *objeto, Rectangle cajaJugador);

/* ------------------
 * Dibujo
 * ------------------
*/
void Objetos_Dibujar(const ObjetoNivel *objeto, EstiloDibujo estilo);
void Objetos_DibujarEnRect(int tipo, int rotacion, Rectangle r, EstiloDibujo estilo);
void Objetos_DibujarIcono(int tipo, Rectangle ranura);   /* paleta: respeta la proporción */
void Objetos_DibujarHitbox(const ObjetoNivel *objeto, Color color);

#endif
