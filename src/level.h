#ifndef LEVEL_H
#define LEVEL_H

#include "config.h"
#include "objects.h"
#include <stdbool.h>

/* Modelo de datos del nivel: solo datos, sin lógica de editor ni de juego.
 * Regla: como máximo un objeto por casilla. */
typedef struct {
    LevelObject objects[LEVEL_MAX_OBJECTS];
    int         count;
} Level;

void  Level_Init(Level *l);
void  Level_Clear(Level *l);
bool  Level_CellValid(int gx, int gy);
int   Level_FindAt(const Level *l, int gx, int gy);   /* índice o -1 */
bool  Level_Add(Level *l, LevelObject o);
void  Level_RemoveAt(Level *l, int index);
float Level_EndX(const Level *l);                    /* x de la meta */

bool  Level_Save(const Level *l, const char *path);
bool  Level_Load(Level *l, const char *path);

#endif /* LEVEL_H */
