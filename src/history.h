#ifndef HISTORY_H
#define HISTORY_H

#include "config.h"
#include "level.h"
#include <stdbool.h>

/* Deshacer / rehacer con el patrón Memento: antes de cada cambio se guarda
 * una copia de los objetos del nivel. Es simple, robusto y sirve para
 * cualquier operación futura (mover grupos, pegar, etc.) sin escribir
 * un comando inverso para cada una. */
typedef struct {
    LevelObject *objects;
    int          count;
} Snapshot;

typedef struct {
    Snapshot undo[HISTORY_MAX];
    int      undoCount;
    Snapshot redo[HISTORY_MAX];
    int      redoCount;
} History;

void History_Init(History *h);
void History_Free(History *h);
void History_Record(History *h, const Level *l); /* llamar ANTES de modificar */
bool History_Undo(History *h, Level *l);
bool History_Redo(History *h, Level *l);
bool History_CanUndo(const History *h);
bool History_CanRedo(const History *h);

#endif /* HISTORY_H */
