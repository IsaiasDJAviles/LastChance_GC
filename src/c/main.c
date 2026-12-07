#include "raylib.h"
#include "config.h"
#include "editor.h"
#include "escenario.h"
#include "jugador.h"
#include "juego.h"
#include "musica.h"
#include "nivel.h"
#include "objetos.h"

/* ------------------
 * Escenas de la aplicación
 * ------------------
*/
typedef enum {
    ESCENA_EDITOR,
    ESCENA_JUEGO
} EscenaActual;

/* ------------------
 * El nivel vive aquí y las escenas reciben un puntero: el editor lo modifica
 * y el juego solo lo lee. Son estáticos por su tamaño.
 * ------------------
*/
static Nivel  nivelActual;
static Editor editor;
static Juego  juego;

int main(void)
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(PANTALLA_ANCHO, PANTALLA_ALTO, VENTANA_TITULO);
    SetWindowMinSize(PANTALLA_ANCHO_MIN, PANTALLA_ALTO_MIN);
    SetExitKey(KEY_NULL);   /* ESC lo usan las escenas, no cierra la ventana */
    SetTargetFPS(120);

    Objetos_CargarRecursos();
    Jugador_CargarRecursos();
    Musica_Reiniciar();

    /* El primer nivel se abre desde su archivo; si aún no existe queda vacío */
    Nivel_Iniciar(&nivelActual, 1);
    if (Nivel_Cargar(&nivelActual, 1)) {
        TraceLog(LOG_INFO, "Nivel 1 cargado (%d objetos)", Nivel_Cantidad(&nivelActual));
    }

    Editor_Iniciar(&editor, &nivelActual);
    EscenaActual escena = ESCENA_EDITOR;

    while (!WindowShouldClose()) {
        const float tiempoTranscurrido = GetFrameTime();

        switch (escena) {
        case ESCENA_EDITOR:
            Editor_Actualizar(&editor, tiempoTranscurrido);
            if (editor.jugarSolicitado) {
                editor.jugarSolicitado = false;
                Musica_Detener();   /* se acaba la vista previa del editor */
                Juego_Iniciar(&juego, &nivelActual);
                escena = ESCENA_JUEGO;
            }
            break;

        case ESCENA_JUEGO:
            Juego_Actualizar(&juego, tiempoTranscurrido);
            if (juego.salidaSolicitada) {
                Juego_Terminar(&juego);   /* detiene la música */
                escena = ESCENA_EDITOR;
            }
            break;
        }

        Musica_Actualizar();

        BeginDrawing();
        if (escena == ESCENA_EDITOR) Editor_Dibujar(&editor);
        else                         Juego_Dibujar(&juego);
        EndDrawing();
    }

    /* Si se cierra la ventana jugando, se cierra bien la escena de juego */
    if (escena == ESCENA_JUEGO) Juego_Terminar(&juego);

    /* Guardado automático al cerrar si hay cambios pendientes */
    if (editor.sucio) Editor_Guardar(&editor);

    Editor_Liberar(&editor);
    Nivel_Liberar(&nivelActual);
    Jugador_LiberarRecursos();
    Objetos_LiberarRecursos();
    Musica_Cerrar();
    CloseWindow();
    return 0;
}
