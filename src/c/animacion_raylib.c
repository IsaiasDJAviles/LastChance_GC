#include "animacion_raylib.h"
#include "config.h"
#include "raylib.h"
#include <math.h>

/* ------------------
 * Fases de la animación (la máquina de estados del ejemplo original)
 * ------------------
*/
typedef enum {
    FASE_PARPADEO,          /* cuadro pequeño parpadeando           */
    FASE_BARRAS_SUP_IZQ,    /* crecen la barra superior e izquierda */
    FASE_BARRAS_INF_DER,    /* crecen la barra inferior y derecha   */
    FASE_LETRAS,            /* letras una por una y desvanecido     */
    FASE_PAUSA_FINAL,       /* pantalla en blanco antes del menú    */
    FASE_TERMINADA
} FaseLogo;

/* ------------------
 * Estado de la animación. Los largos están en píxeles de logo (0..256).
 * ------------------
*/
typedef struct {
    FaseLogo fase;
    float temporizador;
    float largoBarrasSuperiorIzquierda;
    float largoBarrasInferiorDerecha;
    int   letrasVisibles;
    float alfa;
} EstadoLogo;

/* ------------------
 * Texto que se escribe letra por letra
 * ------------------
*/
static const char *const TEXTO_LOGO = "raylib";

/* ------------------
 * Deja la animación en su primer cuadro
 * ------------------
*/
static void IniciarEstado(EstadoLogo *estado)
{
    estado->fase = FASE_PARPADEO;
    estado->temporizador = 0.0f;
    estado->largoBarrasSuperiorIzquierda = LOGO_GROSOR;
    estado->largoBarrasInferiorDerecha = LOGO_GROSOR;
    estado->letrasVisibles = 0;
    estado->alfa = 1.0f;
}

/* ------------------
 * Cualquier tecla o clic salta la animación
 * ------------------
*/
static bool SeSolicitoSaltar(void)
{
    return GetKeyPressed() != 0 ||
           IsMouseButtonPressed(MOUSE_BUTTON_LEFT) ||
           IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
}

/* ------------------
 * Avanza la máquina de estados
 * ------------------
*/
static void ActualizarEstado(EstadoLogo *estado, float tiempoTranscurrido)
{
    switch (estado->fase) {
    case FASE_PARPADEO:
        estado->temporizador += tiempoTranscurrido;
        if (estado->temporizador >= LOGO_TIEMPO_PARPADEO) {
            estado->fase = FASE_BARRAS_SUP_IZQ;
            estado->temporizador = 0.0f;
        }
        break;

    case FASE_BARRAS_SUP_IZQ:
        estado->largoBarrasSuperiorIzquierda += LOGO_VELOCIDAD_BARRAS * tiempoTranscurrido;
        if (estado->largoBarrasSuperiorIzquierda >= LOGO_LADO) {
            estado->largoBarrasSuperiorIzquierda = LOGO_LADO;
            estado->fase = FASE_BARRAS_INF_DER;
        }
        break;

    case FASE_BARRAS_INF_DER:
        estado->largoBarrasInferiorDerecha += LOGO_VELOCIDAD_BARRAS * tiempoTranscurrido;
        if (estado->largoBarrasInferiorDerecha >= LOGO_LADO) {
            estado->largoBarrasInferiorDerecha = LOGO_LADO;
            estado->fase = FASE_LETRAS;
            estado->temporizador = 0.0f;
        }
        break;

    case FASE_LETRAS:
        estado->temporizador += tiempoTranscurrido;
        while (estado->temporizador >= LOGO_TIEMPO_POR_LETRA) {
            estado->temporizador -= LOGO_TIEMPO_POR_LETRA;
            estado->letrasVisibles++;
        }

        /* Cuando ya salieron todas (y una breve espera), se desvanece todo */
        if (estado->letrasVisibles >= LOGO_LETRAS_ANTES_DE_DESVANECER) {
            estado->alfa -= LOGO_VELOCIDAD_DESVANECIDO * tiempoTranscurrido;
            if (estado->alfa <= 0.0f) {
                estado->alfa = 0.0f;
                estado->fase = FASE_PAUSA_FINAL;
                estado->temporizador = 0.0f;
            }
        }
        break;

    case FASE_PAUSA_FINAL:
        estado->temporizador += tiempoTranscurrido;
        if (estado->temporizador >= LOGO_PAUSA_FINAL) estado->fase = FASE_TERMINADA;
        break;

    case FASE_TERMINADA:
        break;
    }
}

/* ------------------
 * Rectángulo en píxeles de logo -> píxeles de pantalla.
 * (origen) es la esquina superior izquierda del logo en pantalla.
 * ------------------
*/
static void DibujarRectanguloLogo(Vector2 origen, float escala, float x, float y, float ancho, float alto, Color color)
{
    if (ancho <= 0.0f || alto <= 0.0f) return;
    DrawRectangleRec((Rectangle){ roundf(origen.x + x * escala), roundf(origen.y + y * escala),
                                  roundf(ancho * escala), roundf(alto * escala) }, color);
}

/* ------------------
 * Dibuja el cuadro actual centrado en la ventana
 * ------------------
*/
static void DibujarEstado(const EstadoLogo *estado)
{
    const float anchoPantalla = (float)GetScreenWidth();
    const float altoPantalla  = (float)GetScreenHeight();
    const float escala = altoPantalla / LOGO_ALTO_REFERENCIA;
    const Vector2 centro = { anchoPantalla * 0.5f, altoPantalla * 0.5f };
    const Vector2 origen = { centro.x - LOGO_LADO * 0.5f * escala, centro.y - LOGO_LADO * 0.5f * escala };

    const float lado = LOGO_LADO, grosor = LOGO_GROSOR;
    const float ladoOpuesto = lado - grosor;   /* 240: posición de las barras derecha e inferior */
    const float largo1 = estado->largoBarrasSuperiorIzquierda;
    const float largo2 = estado->largoBarrasInferiorDerecha;

    switch (estado->fase) {
    case FASE_PARPADEO:
        if (((int)(estado->temporizador / LOGO_PERIODO_PARPADEO)) % 2)
            DibujarRectanguloLogo(origen, escala, 0, 0, grosor, grosor, BLACK);
        break;

    case FASE_BARRAS_SUP_IZQ:
        DibujarRectanguloLogo(origen, escala, 0, 0, largo1, grosor, BLACK);
        DibujarRectanguloLogo(origen, escala, 0, 0, grosor, largo1, BLACK);
        break;

    case FASE_BARRAS_INF_DER:
        DibujarRectanguloLogo(origen, escala, 0, 0, largo1, grosor, BLACK);
        DibujarRectanguloLogo(origen, escala, 0, 0, grosor, largo1, BLACK);
        DibujarRectanguloLogo(origen, escala, ladoOpuesto, 0, grosor, largo2, BLACK);
        DibujarRectanguloLogo(origen, escala, 0, ladoOpuesto, largo2, grosor, BLACK);
        break;

    case FASE_LETRAS: {
        const Color tinta = Fade(BLACK, estado->alfa);

        DibujarRectanguloLogo(origen, escala, 0, 0, largo1, grosor, tinta);
        DibujarRectanguloLogo(origen, escala, 0, grosor, grosor, largo1 - 2.0f * grosor, tinta);
        DibujarRectanguloLogo(origen, escala, ladoOpuesto, grosor, grosor, largo2 - 2.0f * grosor, tinta);
        DibujarRectanguloLogo(origen, escala, 0, ladoOpuesto, largo2, grosor, tinta);

        /* Interior del logo (224 x 224) */
        DibujarRectanguloLogo(origen, escala, 2.0f * grosor, 2.0f * grosor, lado - 4.0f * grosor, lado - 4.0f * grosor,
                              Fade(RAYWHITE, estado->alfa));

        /* La fuente por defecto se ve nítida en múltiplos de 10 */
        int tamanioTexto = (int)(roundf(5.0f * escala)) * 10;
        if (tamanioTexto < 10) tamanioTexto = 10;

        /* Se conserva el borde derecho del texto del ejemplo (centro - 44 + ancho a tamaño 50) */
        const float bordeDerecho = centro.x + (-44.0f + (float)MeasureText(TEXTO_LOGO, 50)) * escala;
        const int letras = estado->letrasVisibles < 6 ? estado->letrasVisibles : 6;
        const float x = bordeDerecho - (float)MeasureText(TEXTO_LOGO, tamanioTexto);
        const float y = centro.y + 48.0f * escala;
        DrawText(TextSubtext(TEXTO_LOGO, 0, letras), (int)x, (int)y, tamanioTexto, tinta);
        break;
    }

    case FASE_PAUSA_FINAL:
    case FASE_TERMINADA:
        break;
    }
}

bool AnimacionLogo_Reproducir(void)
{
    EstadoLogo estado;
    IniciarEstado(&estado);

    while (estado.fase != FASE_TERMINADA) {
        if (WindowShouldClose()) return false;
        if (SeSolicitoSaltar()) break;

        /* El primer frame puede traer el tiempo de carga: se limita */
        float tiempoTranscurrido = GetFrameTime();
        if (tiempoTranscurrido > 0.1f) tiempoTranscurrido = 0.1f;

        ActualizarEstado(&estado, tiempoTranscurrido);

        BeginDrawing();
        ClearBackground(RAYWHITE);
        DibujarEstado(&estado);
        EndDrawing();
    }
    return true;
}
