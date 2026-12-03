#ifndef OBJECTS_H
#define OBJECTS_H

#include "raylib.h"
#include <stdbool.h>

/* Tipos de objeto. Para añadir uno nuevo: agrega el enum aquí y su
 * definición (nombre, hitbox, función de dibujo) en objects.c.
 * La paleta del editor y el juego lo recogen automáticamente. */
typedef enum {
    OBJ_SPIKE = 0,
    OBJ_TYPE_COUNT
} ObjectType;

/* Instancia colocada en el nivel (alineada a la cuadrícula). */
typedef struct {
    int type;   /* ObjectType                         */
    int gx, gy; /* casilla; gy = 0 es la fila del suelo */
    int rot;    /* 0..3 = 0°, 90°, 180°, 270° horario  */
} LevelObject;

typedef enum {
    DRAW_NORMAL,
    DRAW_GHOST,     /* vista previa al construir */
    DRAW_SELECTED,  /* seleccionado en modo editar */
    DRAW_DANGER     /* a punto de borrarse */
} ObjDrawStyle;

/* Definición (datos compartidos por todas las instancias de un tipo). */
typedef struct {
    const char *name;
    bool        deadly;
    Rectangle   hitbox;  /* relativo a la casilla (0..1), para rot = 0 */
    void      (*draw)(Rectangle cell, int rot, ObjDrawStyle style);
} ObjectDef;

bool             Object_TypeValid(int type);
const ObjectDef *Object_GetDef(int type);

Rectangle Object_CellRect(int gx, int gy);
Rectangle Object_Hitbox(const LevelObject *o);
void      Object_Draw(const LevelObject *o, ObjDrawStyle style);
void      Object_DrawInRect(int type, int rot, Rectangle r, ObjDrawStyle style);

#endif /* OBJECTS_H */
