/*
 * Editor de niveles estilo Geometry Dash - C + raylib
 *
 * Arquitectura (cada módulo tiene una sola responsabilidad):
 *   main.c    -> ventana, bucle principal y cambio de escena
 *   level     -> modelo de datos del nivel + guardar/cargar
 *   objects   -> catálogo de tipos de objeto (dibujo, hitbox)
 *   history   -> deshacer / rehacer (memento)
 *   render    -> dibujo del mundo compartido por editor y juego
 *   ui        -> botones e iconos estilo GD
 *   editor    -> escena del editor
 *   game      -> escena de prueba (jugar)
 *   player    -> física y dibujo del cubo
 */
#include "raylib.h"
#include "config.h"
#include "editor.h"
#include "game.h"
#include "level.h"

typedef enum { SCENE_EDITOR, SCENE_GAME } SceneId;

/* El nivel vive aquí y las escenas reciben un puntero: el editor lo modifica
 * y el juego solo lo lee. Es estático por su tamaño (~64 KB). */
static Level  g_level;
static Editor g_editor;
static Game   g_game;

int main(void)
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(SCREEN_W, SCREEN_H, WINDOW_TITLE);
    SetWindowMinSize(MIN_SCREEN_W, MIN_SCREEN_H);
    SetExitKey(KEY_NULL); /* ESC lo usan las escenas, no cierra la ventana */
    SetTargetFPS(120);

    Level_Init(&g_level);
    if (Level_Load(&g_level, LEVEL_FILE)) {
        TraceLog(LOG_INFO, "Nivel cargado desde %s (%d objetos)", LEVEL_FILE, g_level.count);
    }

    Editor_Init(&g_editor, &g_level);
    SceneId scene = SCENE_EDITOR;

    while (!WindowShouldClose()) {
        const float dt = GetFrameTime();

        switch (scene) {
        case SCENE_EDITOR:
            Editor_Update(&g_editor, dt);
            if (g_editor.playRequested) {
                g_editor.playRequested = false;
                Game_Start(&g_game, &g_level);
                scene = SCENE_GAME;
            }
            break;

        case SCENE_GAME:
            Game_Update(&g_game, dt);
            if (g_game.exitRequested) scene = SCENE_EDITOR;
            break;
        }

        BeginDrawing();
        if (scene == SCENE_EDITOR) Editor_Draw(&g_editor);
        else                       Game_Draw(&g_game);
        EndDrawing();
    }

    /* Guardado automático al cerrar si hay cambios pendientes */
    if (g_editor.dirty) Level_Save(&g_level, LEVEL_FILE);

    Editor_Unload(&g_editor);
    CloseWindow();
    return 0;
}
