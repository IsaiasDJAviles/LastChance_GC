#include "history.h"
#include <stdlib.h>
#include <string.h>

/* count < 0 indica que no hubo memoria para la copia. */
static Snapshot Snapshot_Take(const Level *l)
{
    Snapshot s = { NULL, l->count };
    if (s.count > 0) {
        s.objects = malloc(sizeof(LevelObject) * (size_t)s.count);
        if (!s.objects) {
            s.count = -1;
            return s;
        }
        memcpy(s.objects, l->objects, sizeof(LevelObject) * (size_t)s.count);
    }
    return s;
}

static void Snapshot_Free(Snapshot *s)
{
    free(s->objects);
    s->objects = NULL;
    s->count = 0;
}

static void Snapshot_Apply(const Snapshot *s, Level *l)
{
    l->count = s->count;
    if (s->count > 0) {
        memcpy(l->objects, s->objects, sizeof(LevelObject) * (size_t)s->count);
    }
}

static void Stack_Push(Snapshot *stack, int *n, Snapshot s)
{
    if (*n == HISTORY_MAX) { /* descarta el más antiguo */
        Snapshot_Free(&stack[0]);
        memmove(stack, stack + 1, sizeof(Snapshot) * (HISTORY_MAX - 1));
        (*n)--;
    }
    stack[(*n)++] = s;
}

static void Stack_Clear(Snapshot *stack, int *n)
{
    for (int i = 0; i < *n; i++) Snapshot_Free(&stack[i]);
    *n = 0;
}

void History_Init(History *h)
{
    memset(h, 0, sizeof *h);
}

void History_Free(History *h)
{
    Stack_Clear(h->undo, &h->undoCount);
    Stack_Clear(h->redo, &h->redoCount);
}

void History_Record(History *h, const Level *l)
{
    Snapshot s = Snapshot_Take(l);
    if (s.count < 0) return;
    Stack_Push(h->undo, &h->undoCount, s);
    Stack_Clear(h->redo, &h->redoCount); /* un cambio nuevo invalida el rehacer */
}

bool History_Undo(History *h, Level *l)
{
    if (h->undoCount == 0) return false;
    Snapshot current = Snapshot_Take(l);
    if (current.count < 0) return false;

    Snapshot prev = h->undo[--h->undoCount];
    Snapshot_Apply(&prev, l);
    Snapshot_Free(&prev);
    Stack_Push(h->redo, &h->redoCount, current);
    return true;
}

bool History_Redo(History *h, Level *l)
{
    if (h->redoCount == 0) return false;
    Snapshot current = Snapshot_Take(l);
    if (current.count < 0) return false;

    Snapshot next = h->redo[--h->redoCount];
    Snapshot_Apply(&next, l);
    Snapshot_Free(&next);
    Stack_Push(h->undo, &h->undoCount, current);
    return true;
}

bool History_CanUndo(const History *h) { return h->undoCount > 0; }
bool History_CanRedo(const History *h) { return h->redoCount > 0; }
