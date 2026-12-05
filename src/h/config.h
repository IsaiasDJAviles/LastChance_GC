#ifndef CONFIG_H
#define CONFIG_H

#include "raylib.h"

/* ------------------
 * VENTANA DEL JUEGO
 * ------------------
*/
#define WINDOW_TITULO      "The Last Chance-GC-IJAR"
#define SCREEN_W          1920
#define SCREEN_H          1080 //FHD
#define MIN_SCREEN_W      1280
#define MIN_SCREEN_H      720 //HD

#define ALTO_REFERENCIA   720.0f

/* -----------------------------
 * RUTAS DE ARCHIVOS
 * Relativas a la carpeta
 * -----------------------------
 */
#define RUTA_ASSETS       "assets/"
#define RUTA_DECO         RUTA_ASSETS "Deco/"
#define RUTA_ICONOS       RUTA_ASSETS "Iconos/"
#define RUTA_OBSTACULOS   RUTA_ASSETS "Obstaculos/"

#define ICONO_CUBO        RUTA_ICONOS "Cubo.png"
#define ICONO_NAVE        RUTA_ICONOS "Nave.png"
#define ICONO_WAVE        RUTA_ICONOS "Wave.png"

#define RUTA_NIVELES      "niveles/"   /* nivel1.txt, nivel2.txt, ... */

/* -----------------------------
 * CONFIGURACIONES DEL ESCENARIO
 * -----------------------------
*/

#define CASILLA           64.0f
#define ALTURA_MAXIMA     40
#define ANCHURA_MAXIMA    20000

/* -----------------------------
 * FISICAS DEL JUGADOR
 * -----------------------------
*/

#define TAMANIO_JUGADOR       CASILLA
#define VELOCIDAD_JUGADOR  (10.4f * CASILLA)
#define ALTURA_SALTO       (2.15f * CASILLA)
#define TIEMPO_AIRE       0.44f      
#define GRAVEDAD           (8.0f * ALTURA_SALTO / (TIEMPO_AIRE * TIEMPO_AIRE))
#define VELOCIDAD_SALTO    (4.0f * ALTURA_SALTO / TIEMPO_AIRE)
#define VELOCIDAD_CAIDA    (2.6f * VELOCIDAD_SALTO)
#define VUELTA_SALTO     (180.0f / TIEMPO_AIRE)
#define PHYSICS_DT        (1.0f / 240.0f)
#define RESPAWN_DELAY     0.9f

/* --------
 * EDITOR
 * --------
 */
#define EDITOR_PANEL_H    190.0f
#define EDITOR_ZOOM_MIN   0.3f
#define EDITOR_ZOOM_MAX   2.0f
#define HISTORY_MAX       128

/* -------------------
 * PALETA DE COLORES
 * -------------------
 */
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

//SI NO CARGA LA TEXTURA
#define COL_PLAYER_MAIN   (Color){ 125, 255,   0, 255 }
#define COL_PLAYER_SEC    (Color){   0, 220, 255, 255 }


#endif // CONFIG_H