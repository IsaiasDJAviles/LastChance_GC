#include "raylib.h"
#include "config.h"
#include "animacion_raylib.h"
#include "editor.h"
#include "escenario.h"
#include "jugador.h"
#include "juego.h"
#include "menu.h"
#include "musica.h"
#include "nivel.h"
#include "objetos.h"

/* ------------------
 * Escenas de la aplicación
 * ------------------
*/
typedef enum {
    ESCENA_MENU,
    ESCENA_EDITOR,
    ESCENA_JUEGO
} EscenaActual;

/* ------------------
 * Nivel que se está editando o jugando
 * El nivel vive aquí y las escenas reciben un puntero: el editor lo modifica
 * y el juego solo lo lee. Son estáticos por su tamaño.
 * ------------------
*/
static Nivel  nivelActual;
static Editor editor;
static Juego  juego;
static Menu   menu;

/* ------------------
 * El editor tiene memoria reservada (historial) mientras está activo
 * ------------------
*/
static bool editorActivo = false;

/* ------------------
 * A dónde regresa el juego con ESC: al editor si se probó desde ahí,
 * al menú si se eligió un nivel desde el menú
 * ------------------
*/
static EscenaActual escenaAlSalirDelJuego = ESCENA_MENU;

/* ------------------
 * Deja en nivelActual el nivel indicado. Si el archivo aún no existe,
 * queda vacío con ese número (como hacía main al abrir el editor).
 * ------------------
*/
static bool PrepararNivel(int numero)
{
    Nivel_Liberar(&nivelActual);
    Nivel_Iniciar(&nivelActual, numero);
    const bool cargado = Nivel_Cargar(&nivelActual, numero);
    if (cargado) TraceLog(LOG_INFO, "Nivel %d cargado (%d objetos)", numero, Nivel_Cantidad(&nivelActual));
    return cargado;
}

/* ------------------
 * Menú -> editor: se abre en el nivel 1, igual que antes al iniciar el juego
 * ------------------
*/
static EscenaActual AbrirEditor(void)
{
    Menu_Salir(&menu);
    PrepararNivel(1);
    Editor_Iniciar(&editor, &nivelActual);
    editorActivo = true;
    return ESCENA_EDITOR;
}

/* ------------------
 * Editor -> menú: guarda si hay cambios y libera el historial
 * ------------------
*/
static EscenaActual CerrarEditor(void)
{
    if (editor.sucio) Editor_Guardar(&editor);
    Musica_Detener();   /* por si quedó sonando la vista previa */
    Editor_Liberar(&editor);
    editorActivo = false;
    Menu_Entrar(&menu);
    return ESCENA_MENU;
}

/* ------------------
 * Carga el nivel indicado y lo empieza en cadena: al completarlo se ofrece
 * el siguiente nivel disponible. Si no se puede cargar, vuelve al menú.
 * ------------------
*/
static EscenaActual JugarNivelEnCadena(int numeroNivel)
{
    if (!PrepararNivel(numeroNivel) || Nivel_Cantidad(&nivelActual) == 0) {
        TraceLog(LOG_WARNING, "MENU: el nivel %d ya no esta disponible", numeroNivel);
        Musica_Detener();
        Menu_Entrar(&menu);
        return ESCENA_MENU;
    }
    Juego_Iniciar(&juego, &nivelActual);   /* cambia a la pista del nuevo nivel */
    Juego_ActivarCadena(&juego, Menu_SiguienteNivelDisponible(&menu, numeroNivel));
    escenaAlSalirDelJuego = ESCENA_MENU;
    return ESCENA_JUEGO;
}

/* ------------------
 * Menú -> juego con el nivel elegido (botón Jugar o lista de niveles)
 * ------------------
*/
static EscenaActual JugarDesdeMenu(int numeroNivel)
{
    Menu_Salir(&menu);
    return JugarNivelEnCadena(numeroNivel);
}

/* ------------------
 * Nivel completado -> SIGUIENTE NIVEL.
 * Aquí es donde, más adelante, irá la animación entre niveles
 * (nivel 1 -> animación 1 -> nivel 2 -> animación 2 -> nivel 3).
 * ------------------
*/
static EscenaActual JugarSiguienteNivel(void)
{
    const int siguiente = juego.siguienteNivel;
    return JugarNivelEnCadena(siguiente);
}

/* ------------------
 * Atiende lo que pidió el menú en este frame
 * ------------------
*/
static EscenaActual AtenderMenu(void)
{
    const SolicitudMenu solicitud = menu.solicitud;
    menu.solicitud = MENU_SOLICITUD_NINGUNA;

    switch (solicitud) {
    case MENU_SOLICITUD_JUGAR:  return JugarDesdeMenu(menu.nivelSolicitado);
    case MENU_SOLICITUD_EDITOR: return AbrirEditor();
    default:                    return ESCENA_MENU;
    }
}

int main(void)
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(PANTALLA_ANCHO, PANTALLA_ALTO, VENTANA_TITULO);
    SetWindowMinSize(PANTALLA_ANCHO_MIN, PANTALLA_ALTO_MIN);
    SetExitKey(KEY_NULL);   /* ESC lo usan las escenas, no cierra la ventana */
    SetTargetFPS(120);

    Objetos_CargarRecursos();
    Jugador_CargarRecursos();
    Musica_Iniciar();
    Menu_Iniciar(&menu);
    Nivel_Iniciar(&nivelActual, 1);

    /* Logo de raylib: su propio bucle, solo al arrancar */
    const bool ventanaAbierta = AnimacionLogo_Reproducir();

    EscenaActual escena = ESCENA_MENU;
    Menu_Entrar(&menu);

    while (ventanaAbierta && !WindowShouldClose()) {
        const float tiempoTranscurrido = GetFrameTime();

        switch (escena) {
        case ESCENA_MENU:
            Menu_Actualizar(&menu, tiempoTranscurrido);
            escena = AtenderMenu();
            break;

        case ESCENA_EDITOR:
            Editor_Actualizar(&editor, tiempoTranscurrido);
            if (editor.salidaSolicitada) {
                editor.salidaSolicitada = false;
                escena = CerrarEditor();
            } else if (editor.jugarSolicitado) {
                editor.jugarSolicitado = false;
                Musica_Detener();   /* se acaba la vista previa del editor */
                Juego_Iniciar(&juego, &nivelActual);
                escenaAlSalirDelJuego = ESCENA_EDITOR;
                escena = ESCENA_JUEGO;
            }
            break;

        case ESCENA_JUEGO:
            Juego_Actualizar(&juego, tiempoTranscurrido);
            if (juego.siguienteNivelSolicitado) {
                juego.siguienteNivelSolicitado = false;
                escena = JugarSiguienteNivel();
            } else if (juego.salidaSolicitada) {
                Juego_Terminar(&juego);   /* detiene la música */
                escena = escenaAlSalirDelJuego;
                if (escena == ESCENA_MENU) Menu_Entrar(&menu);
            }
            break;
        }

        Musica_Actualizar();

        BeginDrawing();
        switch (escena) {
        case ESCENA_MENU:   Menu_Dibujar(&menu);     break;
        case ESCENA_EDITOR: Editor_Dibujar(&editor); break;
        case ESCENA_JUEGO:  Juego_Dibujar(&juego);   break;
        }
        EndDrawing();
    }

    /* Si se cierra la ventana jugando, se cierra bien la escena de juego */
    if (escena == ESCENA_JUEGO) Juego_Terminar(&juego);

    /* Guardado automático al cerrar si hay cambios pendientes en el editor */
    if (editorActivo) {
        if (editor.sucio) Editor_Guardar(&editor);
        Editor_Liberar(&editor);
    }

    Menu_Liberar(&menu);
    Nivel_Liberar(&nivelActual);
    Jugador_LiberarRecursos();
    Objetos_LiberarRecursos();
    Musica_Cerrar();
    CloseWindow();
    return 0;
}
