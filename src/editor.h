#ifndef EDITOR_H
#define EDITOR_H

#include "raylib.h"
#include "history.h"
#include "level.h"
#include "ui.h"
#include <stdbool.h>

typedef enum {
    MODE_BUILD = 0, /* colocar objetos                 */
    MODE_EDIT,      /* seleccionar, mover, rotar       */
    MODE_DELETE,    /* borrar                          */
    MODE_VIEW,      /* solo mover la cámara            */
    MODE_COUNT
} EditorMode;

#define EDITOR_MAX_BUTTONS 48

typedef struct {
    Level   *level;      /* el editor modifica el nivel; no es su dueño */
    History  history;
    Camera2D cam;

    /* herramienta */
    EditorMode mode;
    int  brushType;
    int  brushRot;
    bool swipe;          /* arrastrar para colocar/borrar varios */
    bool showGrid;

    /* selección (por casilla, así sobrevive a deshacer/rehacer) */
    bool hasSelection;
    int  selGx, selGy;

    /* trazo actual con el clic izquierdo */
    bool strokeActive;
    bool strokeRecorded; /* ya se guardó en el historial */
    bool strokeMoving;   /* arrastrando el objeto seleccionado */
    int  lastGx, lastGy;
    bool panning;

    /* casilla bajo el mouse */
    bool mouseInWorld;
    bool hoverValid;
    int  hoverGx, hoverGy;

    /* UI */
    UiButton  buttons[EDITOR_MAX_BUTTONS];
    int       buttonCount;
    int       hoveredButton;
    Rectangle viewport, panel, centerArea;

    char  toast[96];
    float toastTime;

    bool dirty;          /* hay cambios sin guardar */
    bool playRequested;  /* la escena principal lo consume */
} Editor;

void Editor_Init(Editor *e, Level *level);
void Editor_Unload(Editor *e);
void Editor_Update(Editor *e, float dt);
void Editor_Draw(const Editor *e);
bool Editor_Save(Editor *e);

#endif /* EDITOR_H */
