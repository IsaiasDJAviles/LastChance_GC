#ifndef CONFIG_H
#define CONFIG_H

#include "raylib.h"

/* ---------------------------------------------------------------------------
 * Ventana
 * ------------------------------------------------------------------------- */
#define WINDOW_TITLE      "Editor de niveles - estilo Geometry Dash"
#define SCREEN_W          1280
#define SCREEN_H          720
#define MIN_SCREEN_W      1024
#define MIN_SCREEN_H      640

#define LEVEL_FILE        "nivel.txt"

/* ---------------------------------------------------------------------------
 * Mundo
 *   - 1 casilla = TILE unidades de mundo.
 *   - El suelo está en y = 0; "arriba" es y negativo (convención de raylib).
 *   - Casilla (gx, gy): gx crece a la derecha, gy = 0 es la fila sobre el suelo.
 * ------------------------------------------------------------------------- */
#define TILE              64.0f
#define LEVEL_MAX_ROWS    40
#define LEVEL_MAX_COLS    20000
#define LEVEL_MAX_OBJECTS 4096

/* ---------------------------------------------------------------------------
 * Física del jugador (se derivan de altura y tiempo de salto deseados)
 * ------------------------------------------------------------------------- */
#define PLAYER_SIZE       TILE
#define PLAYER_SPEED      (10.4f * TILE)          /* velocidad "normal" de GD */
#define JUMP_HEIGHT       (2.15f * TILE)
#define JUMP_AIRTIME      0.44f                   /* segundos en el aire      */
#define GRAVITY           (8.0f * JUMP_HEIGHT / (JUMP_AIRTIME * JUMP_AIRTIME))
#define JUMP_VELOCITY     (4.0f * JUMP_HEIGHT / JUMP_AIRTIME)
#define MAX_FALL_SPEED    (2.6f * JUMP_VELOCITY)
#define PLAYER_ROT_SPEED  (180.0f / JUMP_AIRTIME) /* media vuelta por salto   */
#define PHYSICS_DT        (1.0f / 240.0f)         /* paso fijo de simulación  */
#define RESPAWN_DELAY     0.9f

/* ---------------------------------------------------------------------------
 * Editor
 * ------------------------------------------------------------------------- */
#define EDITOR_PANEL_H    190.0f
#define EDITOR_ZOOM_MIN   0.3f
#define EDITOR_ZOOM_MAX   2.0f
#define HISTORY_MAX       128

/* ---------------------------------------------------------------------------
 * Paleta de colores
 * ------------------------------------------------------------------------- */
#define COL_BG            (Color){  30,  90, 225, 255 }
#define COL_BG_SQUARE     (Color){  22,  74, 205, 255 }
#define COL_BG_LINE       (Color){  52, 112, 240, 255 }
#define COL_GROUND        (Color){  12,  60, 190, 255 }
#define COL_GROUND_LINE   (Color){   8,  45, 160, 255 }
#define COL_GROUND_TOP    (Color){ 190, 230, 255, 255 }
#define COL_GRID          (Color){   0,   0,  40,  90 }
#define COL_PANEL         (Color){  14,  16,  26, 255 }
#define COL_PANEL_EDGE    (Color){  70,  80, 110, 255 }
#define COL_TEXT_OUTLINE  (Color){  18,  18,  24, 255 }

#define COL_BTN_GREEN     (Color){ 110, 215,  35, 255 }
#define COL_BTN_CYAN      (Color){  40, 215, 225, 255 }
#define COL_BTN_GRAY      (Color){ 140, 140, 150, 255 }
#define COL_BTN_SLATE     (Color){  80, 100, 135, 255 }
#define COL_BTN_PURPLE    (Color){ 160,  80, 200, 255 }
#define COL_BTN_RED       (Color){ 215,  70,  60, 255 }
#define COL_BTN_TEAL      (Color){  30, 150, 170, 255 }
#define COL_SLOT          (Color){ 165, 165, 175, 255 }
#define COL_SLOT_EMPTY    (Color){  60,  62,  74, 255 }

#define COL_PLAYER_MAIN   (Color){ 125, 255,   0, 255 }
#define COL_PLAYER_SEC    (Color){   0, 220, 255, 255 }

#endif /* CONFIG_H */
