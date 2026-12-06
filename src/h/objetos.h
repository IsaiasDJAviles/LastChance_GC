#ifndef OBJETOS_H
#define OBJETOS_H

#include "raylib.h"
#include "config.h"
#include <stdbool.h>
#include <stdio.h>

/* 
*Cada objeto separa LO QUE SE VE (una textura PNG) de LO QUE CHOCA 
*/

/* 
*Forma de la hitbox 
*/
typedef enum {
    HITBOX_NONE, 
    HITBOX_RECT,  
    HITBOX_CIRCULO
} FormaHitbox;

/* 
*Cómo reacciona el jugador al tocar el objeto 
*/
typedef enum {
    DECORADO, 
    OBSTACULO, 
    SOLIDO 
} CategoriaObjeto;

/* 
*Tipos de objeto. 
*/
typedef enum {
    /* Obstáculos (assets/Obstaculos) */
    OBJ_PINCHO,
    OBJ_SIERRA,
    OBJ_BLOQUE,
    OBJ_BLOQUE_DECORADO,
    OBJ_PLATAFORMA,
    /* Decoración (assets/Deco) */
    OBJ_ENGRANAJE,
    OBJ_ROCAS,
    OBJ_TECLADO,

    OBJ_TYPE_COUNT
} ObjectTipo;

/* Hitbox relativa al área del objeto, con rotación 0 */
typedef struct {
    FormaHitbox forma;
    Rectangle   rect; 
    float       radio;
} HitboxDef;

/* Definición de un tipo (datos compartidos por todas sus instancias) */
typedef struct {
    const char     *nombre;
    const char     *texturePath;
    CategoriaObjeto categoria;
    Vector2         tamanio;  
    HitboxDef       hitbox;
} ObjectDef;

/*
 * Instancia colocada en el nivel (alineada a la cuadrícula).
 * Es el DATO que guarda cada nodo de la lista del editor (lista.h) y
 * lo que se escribe como una línea en el .txt del nivel.
 */
typedef struct {
    int tipo; 
    int px, py; 
    int rotacion;
} LevelObject;

typedef enum {
    DRAW_NORMAL,
    DRAW_GHOST,     /* vista previa al construir     */
    DRAW_SELECTED,  /* seleccionado en modo editar   */
    DRAW_DANGER     /* a punto de borrarse           */
} ObjDrawStyle;

//Texturas: llamar Objects_LoadAssets()
void Objects_LoadAssets(void);
void Objects_UnloadAssets(void);

bool Object_TypeValid(int tipo);
const ObjectDef *Object_GetDef(int tipo);

/* Validación: tipo existente y área completa dentro del escenario
 * (0..ANCHURA_MAXIMA, 0..ALTURA_MAXIMA). */
bool Object_Valido(const LevelObject *o);

/* Relaciones entre objetos (en casillas, sin texturas).
 * Sirven para la lista del editor: un objeto 2x2 ocupa 4 casillas, así que
 * ya no basta con comparar px/py para saber qué hay bajo el mouse. */
bool Object_Ocupa(const LevelObject *o, int px, int py);          /* ¿cubre esa casilla? */
bool Object_SeEnciman(const LevelObject *a, const LevelObject *b); /* ¿sus áreas se tocan? */
bool Object_Iguales(const LevelObject *a, const LevelObject *b);   /* mismo tipo, casilla y giro */

/* Formato de texto de UN objeto: "tipo px py rotacion".
 * Object_Leer devuelve false al llegar al final o si la línea está dañada.
 * No descarta objetos fuera de rango: eso lo decide quien carga el nivel
 * con Object_Valido (así un objeto malo se salta sin perder el resto). */
bool Object_Escribir(FILE *archivo, const LevelObject *o);
bool Object_Leer(FILE *archivo, LevelObject *o);

/* Áreas en el mundo */
Rectangle Object_CellRect(int px, int py);             
Rectangle Object_RectAt(int tipo, int px, int py); 
Rectangle Object_Rect(const LevelObject *o);       

/* Hitbox 
*/
bool Object_GetHitboxRect(const LevelObject *o, Rectangle *out);
bool Object_GetHitboxCircle(const LevelObject *o, Vector2 *centro, float *radio);

// Que hace el jugador al momento de interactuar con un objeto
bool Object_Collides(const LevelObject *o, Rectangle jugador);

/* Dibujo */
void Object_Draw(const LevelObject *o, ObjDrawStyle style);
void Object_DrawInRect(int tipo, int rotacion, Rectangle r, ObjDrawStyle style);
void Object_DrawIcon(int tipo, Rectangle slot);         /* paleta: respeta la proporción */
void Object_DrawHitbox(const LevelObject *o, Color color);

#endif 
