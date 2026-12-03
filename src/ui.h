#ifndef UI_H
#define UI_H

#include "raylib.h"
#include <stdbool.h>

/* UI estilo Geometry Dash dibujada solo con primitivas (sin texturas).
 * Los botones son datos: la escena construye la lista (layout), la usa
 * para la entrada en Update y la dibuja en Draw. */

typedef enum {
    ICON_NONE = 0,
    ICON_UNDO, ICON_REDO, ICON_TRASH, ICON_GRID, ICON_SAVE,
    ICON_PLAY, ICON_ZOOM_IN, ICON_ZOOM_OUT,
    ICON_ARROW_LEFT, ICON_ARROW_RIGHT, ICON_ARROW_UP, ICON_ARROW_DOWN,
    ICON_ROTATE_CW, ICON_ROTATE_CCW
} UiIcon;

typedef enum {
    UI_SHAPE_ROUND,  /* botón circular verde (barra superior / lateral) */
    UI_SHAPE_RECT,   /* botón rectangular con texto (BUILD, EDIT...)    */
    UI_SHAPE_SLOT    /* casilla de la paleta de objetos                 */
} UiShape;

typedef struct {
    Rectangle   rect;
    UiShape     shape;
    UiIcon      icon;
    const char *label;
    Color       color;
    int         action;   /* identificador definido por la escena */
    bool        enabled;
    bool        active;   /* seleccionado / interruptor encendido */
} UiButton;

bool UI_ButtonContains(const UiButton *b, Vector2 p);
void UI_DrawButton(const UiButton *b, bool hovered, bool pressed);
void UI_DrawIcon(UiIcon icon, Vector2 center, float size, Color fill, Color outline);

int  UI_FitFontSize(const char *text, float maxWidth, int maxSize, int minSize);
void UI_DrawTextOutlined(const char *text, float x, float y, int fontSize, Color color, Color outline);
void UI_DrawTextCentered(const char *text, Vector2 center, int fontSize, Color color, Color outline);

#endif /* UI_H */
