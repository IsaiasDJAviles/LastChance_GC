#include "level.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define LEVEL_MAGIC   "GDLEVEL"
#define LEVEL_VERSION 1

void Level_Init(Level *l)
{
    memset(l, 0, sizeof *l);
}

void Level_Clear(Level *l)
{
    l->count = 0;
}

bool Level_CellValid(int gx, int gy)
{
    return gx >= 0 && gx < LEVEL_MAX_COLS && gy >= 0 && gy < LEVEL_MAX_ROWS;
}

int Level_FindAt(const Level *l, int gx, int gy)
{
    for (int i = 0; i < l->count; i++) {
        if (l->objects[i].gx == gx && l->objects[i].gy == gy) return i;
    }
    return -1;
}

bool Level_Add(Level *l, LevelObject o)
{
    if (l->count >= LEVEL_MAX_OBJECTS) return false;
    if (!Object_TypeValid(o.type)) return false;
    if (!Level_CellValid(o.gx, o.gy)) return false;
    if (Level_FindAt(l, o.gx, o.gy) >= 0) return false;

    o.rot &= 3;
    l->objects[l->count++] = o;
    return true;
}

void Level_RemoveAt(Level *l, int index)
{
    if (index < 0 || index >= l->count) return;
    memmove(&l->objects[index], &l->objects[index + 1],
            (size_t)(l->count - index - 1) * sizeof(LevelObject));
    l->count--;
}

float Level_EndX(const Level *l)
{
    int maxGx = -1;
    for (int i = 0; i < l->count; i++) {
        if (l->objects[i].gx > maxGx) maxGx = l->objects[i].gx;
    }
    float end = (maxGx + 1) * TILE + 10.0f * TILE;
    return fmaxf(end, 24.0f * TILE);
}

/* Formato de texto simple y legible:
 *   GDLEVEL 1 <n>
 *   <tipo> <gx> <gy> <rot>   (n líneas) */
bool Level_Save(const Level *l, const char *path)
{
    FILE *f = fopen(path, "w");
    if (!f) return false;

    fprintf(f, "%s %d %d\n", LEVEL_MAGIC, LEVEL_VERSION, l->count);
    for (int i = 0; i < l->count; i++) {
        const LevelObject *o = &l->objects[i];
        fprintf(f, "%d %d %d %d\n", o->type, o->gx, o->gy, o->rot);
    }

    bool ok = !ferror(f);
    if (fclose(f) != 0) ok = false;
    return ok;
}

bool Level_Load(Level *l, const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f) return false;

    char magic[16] = { 0 };
    int version = 0, count = 0;
    if (fscanf(f, "%15s %d %d", magic, &version, &count) != 3 ||
        strcmp(magic, LEVEL_MAGIC) != 0 || version != LEVEL_VERSION) {
        fclose(f);
        return false;
    }

    Level_Clear(l);
    for (int i = 0; i < count; i++) {
        LevelObject o;
        if (fscanf(f, "%d %d %d %d", &o.type, &o.gx, &o.gy, &o.rot) != 4) break;
        Level_Add(l, o); /* valida tipo, límites y duplicados */
    }

    fclose(f);
    return true;
}
