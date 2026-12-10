#include "cinematica.h"
#include "config.h"
#include "iluminacion.h"
#include "interfaz.h"
#include "objetos.h"
#include "rostro.h"
#include "raymath.h"
#include "rlgl.h"
#include <math.h>
#include <string.h>

/* ------------------
 * PROGRAMAS DEL ESCRITORIO
 * ------------------
*/
#define VENTANA_PIXELES_ANCHO    512
#define VENTANA_PIXELES_ALTO     360
#define VENTANA_SEPARACION       5.0f    /* distancia entre programas     */
#define PROGRAMA_MALICIOSO_X     28.0f   /* este queda lejos de los demás */

typedef struct {
    const char *nombre;
    const char *rutaIcono;
    Color colorBarra;
    Color colorFondo;
} DefPrograma;

static const DefPrograma PROGRAMAS[] = {
    { "Escritura",   RUTA_DECO "Teclado.png",               {  40, 120, 230, 255 }, { 225, 235, 250, 255 } },
    { "Ajustes",     RUTA_DECO "Engranaje.png",             {  30, 150, 170, 255 }, { 215, 240, 240, 255 } },
    { "Música",      MENU_TEXTURA_JUGAR,                    { 110, 190,  60, 255 }, { 228, 245, 220, 255 } },
    { "Películas",   RUTA_OBSTACULOS "Bloque_decorado.png", { 160,  80, 200, 255 }, { 240, 225, 250, 255 } },
    { "Favoritos",   MENU_TEXTURA_NIVELES,                  { 230, 150,  40, 255 }, { 252, 240, 215, 255 } },
    { "??????.exe",  RUTA_OBSTACULOS "Sierra.png",          { 190,  20,  40, 255 }, {  60,   8,  20, 255 } },
};

#define CANTIDAD_PROGRAMAS   ((int)(sizeof(PROGRAMAS) / sizeof(PROGRAMAS[0])))
#define PROGRAMA_MALICIOSO   (CANTIDAD_PROGRAMAS - 1)

/* ------------------
 * MAPA DEL LABERINTO visto desde arriba
 * # muro, p pincho, s sierra, espacio = camino. El cubo está en el centro.
 * ------------------
*/
static const char *const MAPA_LABERINTO[] = {
    "###############",
    "#   #     p   #",
    "# # # ### ### #",
    "# #   #     # #",
    "# ##### ### #s#",
    "#p  #       # #",
    "### # #   # # #",
    "#   #       # #",
    "# ### #   # # #",
    "#   #       #p#",
    "### # ## ## # #",
    "# s #   #   # #",
    "# ##### # ### #",
    "#    p  #     #",
    "###############",
};

#define LABERINTO_FILAS      ((int)(sizeof(MAPA_LABERINTO) / sizeof(MAPA_LABERINTO[0])))

/* ------------------
 * PORTALES: uno cada PORTAL_SEPARACION unidades, en el orden de TipoVehiculo
 * (cubo, nave, wave)
 * ------------------
*/
#define PORTAL_SEPARACION    7.0f
#define PORTAL_PRIMERO_X     (-PORTAL_SEPARACION)
#define PORTAL_PIXELES       128    /* ancho de la textura; mide 1 x 3 casillas */

/* ------------------
 * DEMOSTRACIÓN DEL WAVE
 * ------------------
*/
#define WAVE_DEMO_PERIODO    2.4f   /* segundos de una subida y una bajada */
#define WAVE_DEMO_VELOCIDAD  2.4f   /* unidades por segundo, en X y en Y (45 grados) */
#define WAVE_DEMO_BASE       0.95f  /* altura más baja */
#define WAVE_DEMO_ESTELA     70     /* cubitos de la estela */

/* ------------------
 * GUARIDA DEL VILLANO
 * ------------------
*/
#define VILLANO_POSICION     (Vector3){ 0.0f, 3.1f, -4.5f }
#define VILLANO_ESCALA       2.1f
#define VILLANO_COLOR_PIEL   (Color){ 205,  95, 215, 255 }
#define VILLANO_COLOR_OJOS   (Color){ 255,  50,  40, 255 }

/* ------------------
 * Recursos que usan las tres animaciones. Toda la geometría (piso, muros,
 * ventanas, sprites) es la misma malla: un cubo unitario escalado.
 * ------------------
*/
typedef struct {
    Mesh cubo;
    Mesh lamina;                /* el mismo cubo, pero solo su cara de enfrente y la de atrás */
    Texture2D vehiculos[VEHICULO_CANTIDAD];
    Texture2D bloque, pincho, sierra;
    RenderTexture2D ventanas[CANTIDAD_PROGRAMAS];
    RenderTexture2D portales[VEHICULO_CANTIDAD];
    Music musica;
    bool musicaCargada;
} RecursosCinematica;

static RecursosCinematica recursos;

/* ---------------------------
 * CARGA DE RECURSOS
 * ---------------------------
 */

/* ------------------
 * Carga un PNG volteado: en las mallas, v = 0 es la parte de ABAJO.
 * Con colorRelleno opaco, lo transparente del PNG se pinta de ese color.
 * ------------------
*/
static Texture2D CargarTextura3D(const char *ruta, Color colorRelleno)
{
    if (!FileExists(ruta)) {
        TraceLog(LOG_WARNING, "CINEMATICA: no se encontro '%s'", ruta);
        return (Texture2D){ 0 };
    }
    Image imagen = LoadImage(ruta);
    ImageFormat(&imagen, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);

    if (colorRelleno.a > 0) {
        Image fondo = GenImageColor(imagen.width, imagen.height, colorRelleno);
        const Rectangle area = { 0, 0, (float)imagen.width, (float)imagen.height };
        ImageDraw(&fondo, imagen, area, area, WHITE);
        UnloadImage(imagen);
        imagen = fondo;
    }
    ImageFlipVertical(&imagen);

    Texture2D textura = LoadTextureFromImage(imagen);
    UnloadImage(imagen);
    /* De cerca se ven los pixeles; de lejos se suaviza para que el piso no parpadee */
    GenTextureMipmaps(&textura);
    SetTextureFilter(textura, TEXTURE_FILTER_TRILINEAR);
    rlTextureParameters(textura.id, RL_TEXTURE_MAG_FILTER, RL_TEXTURE_FILTER_NEAREST);
    SetTextureWrap(textura, TEXTURE_WRAP_REPEAT);
    return textura;
}

/* ------------------
 * Dibuja la ventana de un programa en su propia textura
 * ------------------
*/
static RenderTexture2D CrearVentana(const DefPrograma *programa)
{
    const float ancho = VENTANA_PIXELES_ANCHO, alto = VENTANA_PIXELES_ALTO, altoBarra = 64.0f;
    const float centroY = altoBarra + (alto - altoBarra) * 0.5f;
    RenderTexture2D ventana = LoadRenderTexture(VENTANA_PIXELES_ANCHO, VENTANA_PIXELES_ALTO);

    BeginTextureMode(ventana);
    ClearBackground(programa->colorFondo);
    DrawRectangleRec((Rectangle){ 0, 0, ancho, altoBarra }, programa->colorBarra);
    DrawText(programa->nombre, 20, 12, 40, WHITE);
    for (int i = 0; i < 3; i++)   /* los tres botones de la ventana */
        DrawRectangleRec((Rectangle){ ancho - 48.0f * (float)(i + 1), 18.0f, 30.0f, 30.0f }, Fade(WHITE, i == 0 ? 0.95f : 0.55f));

    if (FileExists(programa->rutaIcono)) {
        Texture2D icono = LoadTexture(programa->rutaIcono);
        const float lado = 210.0f, mayor = (float)(icono.width > icono.height ? icono.width : icono.height);
        const float anchoIcono = lado * (float)icono.width / mayor, altoIcono = lado * (float)icono.height / mayor;
        DrawTexturePro(icono, (Rectangle){ 0, 0, (float)icono.width, (float)icono.height },
                       (Rectangle){ (ancho - anchoIcono) * 0.5f, centroY - altoIcono * 0.5f, anchoIcono, altoIcono },
                       (Vector2){ 0, 0 }, 0.0f, WHITE);
        rlDrawRenderBatchActive();   /* que se dibuje antes de descargar el icono */
        UnloadTexture(icono);
    }
    DrawRectangleLinesEx((Rectangle){ 0, 0, ancho, alto }, 8, programa->colorBarra);
    EndTextureMode();

    SetTextureFilter(ventana.texture, TEXTURE_FILTER_BILINEAR);
    return ventana;
}

/* ------------------
 * El mismo portal que se ve en el juego (Objetos_DibujarEnRect), como textura
 * ------------------
*/
static RenderTexture2D CrearPortal(TipoObjeto tipo)
{
    RenderTexture2D portal = LoadRenderTexture(PORTAL_PIXELES, PORTAL_PIXELES * 3);
    BeginTextureMode(portal);
    ClearBackground(BLANK);
    Objetos_DibujarEnRect(tipo, 0, (Rectangle){ 0, 0, PORTAL_PIXELES, PORTAL_PIXELES * 3 }, ESTILO_NORMAL);
    EndTextureMode();
    SetTextureFilter(portal.texture, TEXTURE_FILTER_BILINEAR);
    return portal;
}

/* ------------------
 * Música de fondo de las animaciones (independiente de la pista del nivel)
 * ------------------
*/
static void CargarMusica(void)
{
    recursos.musicaCargada = false;
    if (!IsAudioDeviceReady() || !FileExists(CINEMATICA_MUSICA)) return;

    recursos.musica = LoadMusicStream(CINEMATICA_MUSICA);
    if (recursos.musica.frameCount == 0) return;
    recursos.musica.looping = true;
    SetMusicVolume(recursos.musica, CINEMATICA_MUSICA_VOLUMEN);
    recursos.musicaCargada = true;
}

void Cinematica_CargarRecursos(void)
{
    const Color sinRelleno = BLANK, relleno = { 70, 70, 95, 255 };
    memset(&recursos, 0, sizeof recursos);

    Iluminacion_Iniciar();
    Rostro_Cargar();

    recursos.cubo = GenMeshCube(1.0f, 1.0f, 1.0f);
    recursos.lamina = recursos.cubo;
    recursos.lamina.triangleCount = 4;   /* raylib pone primero esas dos caras */
    recursos.vehiculos[VEHICULO_CUBO] = CargarTextura3D(ICONO_CUBO, sinRelleno);
    recursos.vehiculos[VEHICULO_NAVE] = CargarTextura3D(ICONO_NAVE, sinRelleno);
    recursos.vehiculos[VEHICULO_WAVE] = CargarTextura3D(ICONO_WAVE, sinRelleno);
    recursos.bloque = CargarTextura3D(RUTA_OBSTACULOS "Bloque.png", relleno);
    recursos.pincho = CargarTextura3D(RUTA_OBSTACULOS "Pincho.png", sinRelleno);
    recursos.sierra = CargarTextura3D(RUTA_OBSTACULOS "Sierra.png", sinRelleno);

    for (int i = 0; i < CANTIDAD_PROGRAMAS; i++) recursos.ventanas[i] = CrearVentana(&PROGRAMAS[i]);
    recursos.portales[VEHICULO_CUBO] = CrearPortal(OBJ_PORTAL_CUBO);
    recursos.portales[VEHICULO_NAVE] = CrearPortal(OBJ_PORTAL_NAVE);
    recursos.portales[VEHICULO_WAVE] = CrearPortal(OBJ_PORTAL_WAVE);

    CargarMusica();
}

void Cinematica_LiberarRecursos(void)
{
    if (recursos.musicaCargada) UnloadMusicStream(recursos.musica);
    for (int i = 0; i < CANTIDAD_PROGRAMAS; i++) UnloadRenderTexture(recursos.ventanas[i]);
    for (int v = 0; v < VEHICULO_CANTIDAD; v++) {
        UnloadRenderTexture(recursos.portales[v]);
        UnloadTexture(recursos.vehiculos[v]);
    }
    UnloadTexture(recursos.bloque);
    UnloadTexture(recursos.pincho);
    UnloadTexture(recursos.sierra);
    UnloadMesh(recursos.cubo);
    Rostro_Liberar();
    Iluminacion_Liberar();
    memset(&recursos, 0, sizeof recursos);
}

/* ---------------------------
 * CICLO DE VIDA Y CONTROLES
 * ---------------------------
 */

/* ------------------
 * Deja la animación en su primera viñeta y la música en el segundo 0
 * ------------------
*/
static void Reiniciar(Cinematica *cinematica)
{
    if (!Guion_Cargar(&cinematica->cola, cinematica->numeroNivel)) cinematica->terminada = true;
    cinematica->totalVinetas = cinematica->cola.cantidad;
    cinematica->tiempoVineta = 0.0f;
    cinematica->tiempoTotal = 0.0f;
    cinematica->textoCompleto = false;
    cinematica->pausada = false;

    if (recursos.musicaCargada) {
        ResumeMusicStream(recursos.musica);
        StopMusicStream(recursos.musica);
        PlayMusicStream(recursos.musica);
    }
}

void Cinematica_Iniciar(Cinematica *cinematica, int numeroNivel)
{
    memset(cinematica, 0, sizeof *cinematica);
    cinematica->numeroNivel = numeroNivel;
    Reiniciar(cinematica);
    TraceLog(LOG_INFO, "CINEMATICA: nivel %d, %d vinetas, %.1f s", numeroNivel,
             cinematica->totalVinetas, Guion_Duracion(&cinematica->cola));
}

void Cinematica_Terminar(Cinematica *cinematica)
{
    Guion_Vaciar(&cinematica->cola);
    if (recursos.musicaCargada) StopMusicStream(recursos.musica);
}

/* ------------------
 * Saca la viñeta del frente; si era la última, la animación terminó
 * ------------------
*/
static void SiguienteVineta(Cinematica *cinematica)
{
    if (cinematica->cola.cantidad <= 1) {
        cinematica->terminada = true;   /* la última se queda en la cola para seguir en pantalla */
        return;
    }
    Guion_Desencolar(&cinematica->cola);
    cinematica->tiempoVineta = 0.0f;
    cinematica->textoCompleto = false;
}

/* ------------------
 * Cuántos bytes del texto ya se "escribieron". Avanza de carácter en
 * carácter para no partir una letra con acento (ocupa dos bytes en UTF-8).
 * ------------------
*/
static int BytesVisibles(const Cinematica *cinematica)
{
    const char *texto = cinematica->cola.frente->dato.texto;
    const int total = (int)strlen(texto);
    if (cinematica->textoCompleto) return total;

    int bytes = 0;
    for (int letras = (int)(cinematica->tiempoVineta * CINEMATICA_LETRAS_POR_SEGUNDO); letras > 0 && bytes < total; letras--) {
        bytes++;
        while (bytes < total && ((unsigned char)texto[bytes] & 0xC0) == 0x80) bytes++;
    }
    return bytes;
}

void Cinematica_Actualizar(Cinematica *cinematica, float tiempoTranscurrido)
{
    if (!cinematica->cola.frente || cinematica->terminada) return;

    if (IsKeyPressed(KEY_ESCAPE)) { cinematica->salidaSolicitada = true; return; }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) { cinematica->terminada = true; return; }
    if (IsKeyPressed(KEY_R)) { Reiniciar(cinematica); return; }

    if (IsKeyPressed(KEY_P)) {
        cinematica->pausada = !cinematica->pausada;
        if (recursos.musicaCargada) {
            if (cinematica->pausada) PauseMusicStream(recursos.musica);
            else                     ResumeMusicStream(recursos.musica);
        }
    }
    if (cinematica->pausada) return;
    if (recursos.musicaCargada) UpdateMusicStream(recursos.musica);

    if (tiempoTranscurrido > 0.05f) tiempoTranscurrido = 0.05f;
    cinematica->tiempoVineta += tiempoTranscurrido;
    cinematica->tiempoTotal += tiempoTranscurrido;

    const Vineta *vineta = &cinematica->cola.frente->dato;
    if (BytesVisibles(cinematica) >= (int)strlen(vineta->texto)) cinematica->textoCompleto = true;

    /* Clic o espacio: primero completa el texto y después pasa a la siguiente */
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsKeyPressed(KEY_SPACE)) {
        if (!cinematica->textoCompleto) cinematica->textoCompleto = true;
        else                            SiguienteVineta(cinematica);
    } else if (cinematica->tiempoVineta >= vineta->duracion) {
        SiguienteVineta(cinematica);
    }
}

/* ---------------------------
 * PIEZAS 3D
 * ---------------------------
 */

/* ------------------
 * El cubo unitario centrado en posicion, con el tamaño y la textura dados
 * ------------------
*/
static void DibujarCaja(Vector3 posicion, Vector3 tamanio, Texture2D textura, Color tinte, TipoMaterial material, Vector2 repeticion)
{
    rlPushMatrix();
    rlTranslatef(posicion.x, posicion.y, posicion.z);
    rlScalef(tamanio.x, tamanio.y, tamanio.z);
    Iluminacion_DibujarMalla(recursos.cubo, textura, tinte, material, repeticion, (Vector2){ 0.0f, 0.0f });
    rlPopMatrix();
}

/* ------------------
 * Una imagen plana que mira hacia +Z
 * ------------------
*/
static void DibujarLamina(Vector3 posicion, float ancho, float alto, Texture2D textura, Color tinte, TipoMaterial material)
{
    rlPushMatrix();
    rlTranslatef(posicion.x, posicion.y, posicion.z);
    rlScalef(ancho, alto, 0.001f);
    Iluminacion_DibujarMalla(recursos.lamina, textura, tinte, material, (Vector2){ 1.0f, 1.0f }, (Vector2){ 0.0f, 0.0f });
    rlPopMatrix();
}

/* ------------------
 * Un PNG con grosor: varias láminas delgadas, una detrás de otra.
 * giro está en grados y va en el plano de la imagen.
 * ------------------
*/
static void DibujarSprite(Texture2D textura, Vector3 posicion, float tamanio, float giro, Color tinte, TipoMaterial material)
{
    const int laminas = 10;
    const float grosor = tamanio * 0.22f;

    rlPushMatrix();
    rlTranslatef(posicion.x, posicion.y, posicion.z);
    rlRotatef(giro, 0.0f, 0.0f, 1.0f);
    for (int i = 0; i < laminas; i++) {
        const float z = grosor * ((float)i / (float)(laminas - 1) - 0.5f);
        DibujarLamina((Vector3){ 0.0f, 0.0f, z }, tamanio, tamanio, textura, tinte, material);
    }
    rlPopMatrix();
}

/* ------------------
 * Piso de bloques: una caja muy plana con la textura repetida
 * ------------------
*/
static void DibujarPiso(Vector3 centro, float ancho, float fondo, Color tinte)
{
    DibujarCaja((Vector3){ centro.x, centro.y - 0.05f, centro.z }, (Vector3){ ancho, 0.1f, fondo }, recursos.bloque, tinte,
                MATERIAL_ENTORNO, (Vector2){ ancho * 0.5f, fondo * 0.5f });
}

/* ------------------
 * EL PROTAGONISTA: cubo con su textura en las seis caras, o el sprite con
 * grosor de la nave o el wave. Flota un poco para que no se vea estático.
 * ------------------
*/
static void DibujarHeroe(TipoVehiculo vehiculo, Vector3 posicion, float giro, float tiempo)
{
    const Vector2 unaVez = { 1.0f, 1.0f };
    posicion.y += 0.05f + 0.05f * sinf(tiempo * 2.6f);

    if (vehiculo == VEHICULO_CUBO) {
        rlPushMatrix();
        rlTranslatef(posicion.x, posicion.y, posicion.z);
        rlRotatef(giro, 0.0f, 1.0f, 0.0f);
        DibujarCaja((Vector3){ 0 }, (Vector3){ 1.0f, 1.0f, 1.0f }, recursos.vehiculos[VEHICULO_CUBO], COL_TINTE_JUGADOR, MATERIAL_HEROE, unaVez);
        rlPopMatrix();
    } else {
        /* El PNG de la nave apunta arriba a la derecha: se endereza con 45 grados */
        const float extra = (vehiculo == VEHICULO_NAVE) ? -NAVE_ROTACION_BASE : 0.0f;
        DibujarSprite(recursos.vehiculos[vehiculo], posicion, 1.3f, giro + extra, COL_TINTE_JUGADOR, MATERIAL_HEROE);
    }
}

/* ---------------------------
 * ESCENARIOS
 * ---------------------------
 */

/* ------------------
 * Número entre 0 y 1 según qué tan lejos va valor entre inicio y fin
 * ------------------
*/
static float Avance(float valor, float inicio, float fin)
{
    return Clamp((valor - inicio) / (fin - inicio), 0.0f, 1.0f);
}

/* ------------------
 * Escritorio: los programas en fila y, lejos de todos, el malicioso
 * ------------------
*/
static void DibujarEscritorio(const CuadroClave *cuadro, float tiempo)
{
    const Texture2D sinTextura = { 0 };
    const Vector2 unaVez = { 1.0f, 1.0f };
    DibujarPiso((Vector3){ 14.0f, 0.0f, 0.0f }, 80.0f, 24.0f, (Color){ 90, 130, 235, 255 });

    for (int i = 0; i < CANTIDAD_PROGRAMAS; i++) {
        const bool malicioso = (i == PROGRAMA_MALICIOSO);
        const float x = malicioso ? PROGRAMA_MALICIOSO_X : (float)i * VENTANA_SEPARACION;
        const float y = 1.75f + 0.08f * sinf(tiempo * 1.4f + (float)i);
        const Vector3 tamanio = malicioso ? (Vector3){ 4.4f, 3.1f, 0.18f } : (Vector3){ 3.7f, 2.6f, 0.15f };
        DibujarCaja((Vector3){ x, y, -3.0f }, tamanio, sinTextura, PROGRAMAS[i].colorBarra, MATERIAL_PANTALLA, unaVez);
        DibujarLamina((Vector3){ x, y, -2.99f + tamanio.z * 0.5f }, tamanio.x, tamanio.y, recursos.ventanas[i].texture, WHITE, MATERIAL_PANTALLA);
    }
    /* El cubo entra en la ventana: deja de verse al cruzarla */
    if (cuadro->posicionHeroe.z > -3.0f) DibujarHeroe(VEHICULO_CUBO, cuadro->posicionHeroe, 12.0f * sinf(tiempo * 1.1f), tiempo);
}

/* ------------------
 * Laberinto: un muro, pincho o sierra por cada letra del mapa
 * ------------------
*/
static void DibujarLaberinto(const CuadroClave *cuadro, float tiempo)
{
    const Vector2 unaVez = { 1.0f, 1.0f };
    const float mitad = (float)(LABERINTO_FILAS / 2);
    DibujarPiso((Vector3){ 0.0f, 0.0f, 0.0f }, 60.0f, 60.0f, (Color){ 95, 35, 70, 255 });

    for (int fila = 0; fila < LABERINTO_FILAS; fila++) {
        for (int columna = 0; MAPA_LABERINTO[fila][columna] != '\0'; columna++) {
            const Vector3 lugar = { (float)columna - mitad, 0.5f, (float)fila - mitad };
            switch (MAPA_LABERINTO[fila][columna]) {
            case '#': DibujarCaja(lugar, (Vector3){ 1.0f, 1.0f, 1.0f }, recursos.bloque, (Color){ 225, 70, 100, 255 }, MATERIAL_ENTORNO, unaVez); break;
            case 'p': DibujarSprite(recursos.pincho, (Vector3){ lugar.x, 0.8f, lugar.z }, 1.5f, 0.0f, WHITE, MATERIAL_PANTALLA); break;
            case 's': DibujarSprite(recursos.sierra, (Vector3){ lugar.x, 1.0f, lugar.z }, 1.9f, tiempo * 120.0f, WHITE, MATERIAL_PANTALLA); break;
            default:  break;
            }
        }
    }
    DibujarHeroe(VEHICULO_CUBO, cuadro->posicionHeroe, 15.0f * sinf(tiempo * 1.1f), tiempo);
}

/* ------------------
 * El último portal que ya cruzó el héroe decide su forma (como en el juego)
 * ------------------
*/
static TipoVehiculo VehiculoSegunPortales(float x)
{
    int vehiculo = VEHICULO_CUBO;
    for (int v = 0; v < VEHICULO_CANTIDAD; v++)
        if (x >= PORTAL_PRIMERO_X + PORTAL_SEPARACION * (float)v) vehiculo = v;
    return (TipoVehiculo)vehiculo;
}

/* ------------------
 * Pasillo con los tres portales y muros al fondo
 * ------------------
*/
static void DibujarPortales(const CuadroClave *cuadro, float tiempo)
{
    DibujarPiso((Vector3){ 0.0f, 0.0f, 0.0f }, 60.0f, 20.0f, (Color){ 70, 80, 170, 255 });
    for (int i = -14; i <= 14; i++) {
        const float alto = 2.0f + (float)((i * i) % 3);
        DibujarCaja((Vector3){ (float)i * 2.0f, alto * 0.5f, -5.0f }, (Vector3){ 2.0f, alto, 2.0f }, recursos.bloque,
                    (Color){ 90, 70, 190, 255 }, MATERIAL_ENTORNO, (Vector2){ 1.0f, alto * 0.5f });
    }

    for (int v = 0; v < VEHICULO_CANTIDAD; v++) {
        const float x = PORTAL_PRIMERO_X + PORTAL_SEPARACION * (float)v;
        DibujarLamina((Vector3){ x, 1.55f, 0.0f }, 1.0f, 3.0f, recursos.portales[v].texture, WHITE, MATERIAL_PANTALLA);
    }

    const TipoVehiculo vehiculo = VehiculoSegunPortales(cuadro->posicionHeroe.x);
    const float giro = (vehiculo == VEHICULO_CUBO) ? 20.0f : 5.0f * sinf(tiempo * 2.0f);
    DibujarHeroe(vehiculo, cuadro->posicionHeroe, giro, tiempo);
}

/* ------------------
 * Altura del wave de demostración: onda triangular (sube media vuelta y baja la otra)
 * ------------------
*/
static float AlturaWave(float tiempo)
{
    float fase = fmodf(tiempo, WAVE_DEMO_PERIODO);
    if (fase < 0.0f) fase += WAVE_DEMO_PERIODO;
    const float mitad = WAVE_DEMO_PERIODO * 0.5f;
    return WAVE_DEMO_BASE + WAVE_DEMO_VELOCIDAD * (fase < mitad ? fase : WAVE_DEMO_PERIODO - fase);
}

/* ------------------
 * El wave sube mientras el clic está presionado
 * ------------------
*/
static bool ClicPresionado(float tiempo)
{
    return fmodf(tiempo, WAVE_DEMO_PERIODO) < WAVE_DEMO_PERIODO * 0.5f;
}

/* ------------------
 * El wave se queda en x = 0 y el pasillo se mueve hacia atrás
 * ------------------
*/
static void DibujarDemostracionWave(float tiempo)
{
    const Texture2D sinTextura = { 0 };
    const Vector2 unaVez = { 1.0f, 1.0f };
    const float recorrido = fmodf(tiempo * WAVE_DEMO_VELOCIDAD, 2.0f);

    for (int i = -12; i <= 12; i++) {   /* piso y techo del pasillo */
        const float x = (float)i * 2.0f - recorrido;
        DibujarCaja((Vector3){ x, -0.5f, 0.0f }, (Vector3){ 2.0f, 1.0f, 2.0f }, recursos.bloque, (Color){ 60, 120, 235, 255 }, MATERIAL_ENTORNO, (Vector2){ 1.0f, 0.5f });
        DibujarCaja((Vector3){ x,  5.3f, 0.0f }, (Vector3){ 2.0f, 1.0f, 2.0f }, recursos.bloque, (Color){ 60, 120, 235, 255 }, MATERIAL_ENTORNO, (Vector2){ 1.0f, 0.5f });
    }
    for (int i = 1; i < WAVE_DEMO_ESTELA; i++) {   /* por dónde pasó hace i instantes */
        const float atras = (float)i * 0.045f;
        const float lado = 0.17f * (1.0f - (float)i / (float)WAVE_DEMO_ESTELA) + 0.03f;
        rlPushMatrix();
        rlTranslatef(-atras * WAVE_DEMO_VELOCIDAD, AlturaWave(tiempo - atras), 0.0f);
        rlRotatef(45.0f, 0.0f, 0.0f, 1.0f);   /* alineados con la diagonal forman una línea */
        DibujarCaja((Vector3){ 0 }, (Vector3){ lado, lado, lado }, sinTextura, COL_VEHICULO_WAVE, MATERIAL_PANTALLA, unaVez);
        rlPopMatrix();
    }
    DibujarSprite(recursos.vehiculos[VEHICULO_WAVE], (Vector3){ 0.0f, AlturaWave(tiempo), 0.0f }, 1.0f,
                  ClicPresionado(tiempo) ? 45.0f : -45.0f, COL_TINTE_JUGADOR, MATERIAL_HEROE);
}

/* ------------------
 * Guarida: columnas, pinchos y el rostro flotando al fondo.
 * Si no se cargó la malla del rostro, el villano es una sierra gigante.
 * ------------------
*/
static void DibujarGuarida(const CuadroClave *cuadro, float tiempo)
{
    const Vector2 unaVez = { 1.0f, 1.0f };
    const Vector3 villano = VILLANO_POSICION;
    DibujarPiso((Vector3){ 0.0f, 0.0f, 0.0f }, 60.0f, 60.0f, (Color){ 80, 40, 85, 255 });

    for (int i = -4; i <= 4; i++) {
        if (i == 0) continue;
        const float x = (float)i * 2.2f, z = -7.0f + 0.35f * (float)(i * i);
        const float alto = 7.0f - 0.5f * fabsf((float)i);
        DibujarCaja((Vector3){ x, alto * 0.5f, z }, (Vector3){ 1.2f, alto, 1.2f }, recursos.bloque, (Color){ 150, 60, 120, 255 },
                    MATERIAL_ENTORNO, (Vector2){ 1.0f, alto });
        DibujarSprite(recursos.pincho, (Vector3){ x * 0.75f, 0.5f, z + 3.0f }, 1.0f, 0.0f, WHITE, MATERIAL_ENTORNO);
    }

    rlPushMatrix();
    rlTranslatef(villano.x, villano.y + 0.12f * sinf(tiempo * 1.3f), villano.z);
    rlRotatef(6.0f * sinf(tiempo * 0.7f), 0.0f, 1.0f, 0.0f);
    rlScalef(VILLANO_ESCALA, VILLANO_ESCALA, VILLANO_ESCALA);
    if (Rostro_Disponible()) Rostro_Dibujar(tiempo, VILLANO_COLOR_PIEL, VILLANO_COLOR_OJOS);
    else                     DibujarSprite(recursos.sierra, (Vector3){ 0 }, 1.7f, 0.0f, VILLANO_COLOR_OJOS, MATERIAL_PIEL);
    rlPopMatrix();

    DibujarCaja((Vector3){ cuadro->posicionHeroe.x, 0.01f, cuadro->posicionHeroe.z }, (Vector3){ 1.1f, 0.01f, 1.1f },
                (Texture2D){ 0 }, (Color){ 20, 8, 22, 255 }, MATERIAL_ENTORNO, unaVez);   /* sombra */
    DibujarHeroe(VEHICULO_CUBO, cuadro->posicionHeroe, 10.0f * sinf(tiempo * 1.1f), tiempo);
}

/* ------------------
 * Luces de cada escenario: el sol ilumina todo y el foco resalta al
 * personaje que importa en la toma. enojo va de 0 a 1 y tiñe de rojo la
 * luz sobre el villano.
 * ------------------
*/
static LucesEscena LucesDe(const Vineta *vineta, const CuadroClave *cuadro, float enojo, float tiempo)
{
    const Vector3 heroe = cuadro->posicionHeroe;
    LucesEscena luces = {
        .ambiente = { 95, 100, 130, 255 }, .direccionSol = { -0.4f, -1.0f, -0.6f }, .colorSol = { 225, 225, 215, 255 },
        .posicionFoco = { heroe.x, heroe.y + 2.0f, heroe.z + 2.5f }, .colorFoco = WHITE, .intensidadFoco = 0.5f
    };

    switch (vineta->escenario) {
    case ESCENARIO_ESCRITORIO: {
        /* Se oscurece y se pone rojo al acercarse al programa malicioso */
        const float peligro = Avance(heroe.x, 20.0f, 24.0f);
        const unsigned char claro = (unsigned char)(225.0f - 165.0f * peligro);
        luces.colorSol = (Color){ claro, claro, claro, 255 };
        if (peligro > 0.0f) {
            luces.posicionFoco = (Vector3){ PROGRAMA_MALICIOSO_X - 0.8f, 2.2f, -0.6f };
            luces.colorFoco = (Color){ 255, 45, 60, 255 };
            luces.intensidadFoco = peligro * (2.0f + 0.4f * sinf(tiempo * 5.0f));
        }
    } break;

    case ESCENARIO_LABERINTO:
        luces.ambiente = (Color){ 70, 45, 75, 255 };
        luces.colorSol = (Color){ 120, 85, 105, 255 };
        luces.colorFoco = (Color){ 200, 255, 190, 255 };
        luces.intensidadFoco = 1.5f;
        break;

    case ESCENARIO_PORTALES:
        luces.colorSol = (Color){ 150, 150, 175, 255 };
        luces.colorFoco = Objetos_ColorVehiculo(VehiculoSegunPortales(heroe.x));
        luces.intensidadFoco = 1.6f;
        break;

    case ESCENARIO_WAVE:
        luces.posicionFoco = (Vector3){ 0.5f, AlturaWave(tiempo), 2.0f };
        luces.colorFoco = COL_VEHICULO_WAVE;
        luces.intensidadFoco = 1.1f;
        break;

    case ESCENARIO_GUARIDA: {
        const Vector3 villano = VILLANO_POSICION;
        luces.ambiente = (Color){ 62, 38, 72, 255 };
        luces.colorSol = (Color){ 85, 75, 115, 255 };
        luces.posicionFoco = (Vector3){ villano.x - 2.6f, villano.y + 1.4f, villano.z + 4.6f };
        luces.colorFoco = (Color){ 255, (unsigned char)Lerp(215.0f, 70.0f, enojo), (unsigned char)Lerp(190.0f, 50.0f, enojo), 255 };
        luces.intensidadFoco = 2.1f;
        if (vineta->hablante == HABLA_CUBO) {   /* cuando habla el cubo, el foco es para él */
            luces.posicionFoco = (Vector3){ heroe.x + 1.0f, heroe.y + 1.6f, heroe.z + 2.0f };
            luces.colorFoco = (Color){ 225, 255, 215, 255 };
            luces.intensidadFoco = 1.3f;
        }
    } break;
    }
    return luces;
}

/* ------------------
 * Color del vacío detrás de cada escenario
 * ------------------
*/
static Color ColorCielo(EscenarioVineta escenario)
{
    switch (escenario) {
    case ESCENARIO_ESCRITORIO: return (Color){ 14, 26, 74, 255 };
    case ESCENARIO_LABERINTO:  return (Color){ 22,  6, 20, 255 };
    case ESCENARIO_PORTALES:   return (Color){ 16, 12, 48, 255 };
    case ESCENARIO_WAVE:       return (Color){ 10, 30, 80, 255 };
    default:                   return (Color){ 14,  5, 20, 255 };
    }
}

/* ------------------
 * La franja del subtítulo es más alta que la de arriba: baja la cámara lo
 * justo para que lo importante quede centrado en la parte visible
 * ------------------
*/
static void CentrarEntreFranjas(Camera3D *camara)
{
    const Vector3 frente = Vector3Subtract(camara->target, camara->position);
    const Vector3 derecha = Vector3Normalize(Vector3CrossProduct(frente, camara->up));
    const Vector3 arriba = Vector3Normalize(Vector3CrossProduct(derecha, frente));
    const float altoVisible = 2.0f * Vector3Length(frente) * tanf(camara->fovy * 0.5f * DEG2RAD);
    const Vector3 ajuste = Vector3Scale(arriba, -altoVisible * 0.5f * (CINEMATICA_FRANJA_INFERIOR - CINEMATICA_FRANJA_SUPERIOR));

    camara->position = Vector3Add(camara->position, ajuste);
    camara->target = Vector3Add(camara->target, ajuste);
    if (camara->position.y < 0.3f) camara->position.y = 0.3f;   /* nunca debajo del piso */
}

/* ------------------
 * ESCENA 3D de la viñeta actual, con cámara en perspectiva
 * ------------------
*/
static void DibujarEscena(const Cinematica *cinematica)
{
    const Vineta *vineta = &cinematica->cola.frente->dato;
    const float tiempo = cinematica->tiempoTotal;

    ExpresionRostro desde, hasta;
    float avance;
    const CuadroClave cuadro = Guion_Interpolar(vineta, cinematica->tiempoVineta, &desde, &hasta, &avance);
    if (vineta->escenario == ESCENARIO_GUARIDA) Rostro_Expresar(desde, hasta, avance);

    Camera3D camara = { 0 };
    camara.position = cuadro.posicionCamara;
    camara.target = cuadro.objetivoCamara;
    camara.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    camara.fovy = cuadro.campoVision;
    camara.projection = CAMERA_PERSPECTIVE;
    CentrarEntreFranjas(&camara);

    const float enojo = Lerp(desde == EXPRESION_ENOJADO ? 1.0f : 0.0f, hasta == EXPRESION_ENOJADO ? 1.0f : 0.0f, avance);
    const LucesEscena luces = LucesDe(vineta, &cuadro, enojo, tiempo);

    ClearBackground(ColorCielo(vineta->escenario));
    BeginMode3D(camara);   /* activa la prueba de profundidad */
    Iluminacion_ColocarLuces(&luces, camara.position);
    switch (vineta->escenario) {
    case ESCENARIO_ESCRITORIO: DibujarEscritorio(&cuadro, tiempo); break;
    case ESCENARIO_LABERINTO:  DibujarLaberinto(&cuadro, tiempo);  break;
    case ESCENARIO_PORTALES:   DibujarPortales(&cuadro, tiempo);   break;
    case ESCENARIO_WAVE:       DibujarDemostracionWave(tiempo);    break;
    case ESCENARIO_GUARIDA:    DibujarGuarida(&cuadro, tiempo);    break;
    }
    EndMode3D();
}

/* ---------------------------
 * CAPA 2D: franjas, subtítulos y pausa (proyección ortográfica)
 * ---------------------------
 */

/* ------------------
 * Tamaño de texto para 1080 de alto, escalado a la ventana y en múltiplos de 10
 * ------------------
*/
static int TamanioTexto(float tamanio)
{
    const float escala = fminf((float)GetScreenHeight() / MENU_ALTO_REFERENCIA, (float)GetScreenWidth() / MENU_ANCHO_REFERENCIA);
    const int redondeado = (int)roundf(tamanio * escala / 10.0f) * 10;
    return redondeado < 10 ? 10 : redondeado;
}

/* ------------------
 * Ratón que enseña cuándo hay que presionar (viñetas del wave)
 * ------------------
*/
static void DibujarAyudaClic(float tiempo)
{
    const bool presionado = ClicPresionado(tiempo);
    const float alto = (float)GetScreenHeight(), u = alto / MENU_ALTO_REFERENCIA;
    const Rectangle raton = { (float)GetScreenWidth() * 0.86f - 60.0f * u, alto * 0.36f, 120.0f * u, 180.0f * u };
    const Color colorBoton = presionado ? COL_BOTON_VERDE : (Color){ 200, 205, 220, 255 };

    DrawRectangleRounded((Rectangle){ raton.x - 6 * u, raton.y - 6 * u, raton.width + 12 * u, raton.height + 12 * u }, 0.7f, 16, COL_TEXTO_CONTORNO);
    DrawRectangleRounded(raton, 0.7f, 16, (Color){ 235, 238, 245, 255 });
    DrawRectangleRounded((Rectangle){ raton.x + 8 * u, raton.y + 8 * u, 48 * u, 72 * u }, 0.6f, 12, colorBoton);
    DrawLineEx((Vector2){ raton.x + raton.width * 0.5f, raton.y }, (Vector2){ raton.x + raton.width * 0.5f, raton.y + 84 * u }, 5 * u, COL_TEXTO_CONTORNO);
    DrawLineEx((Vector2){ raton.x, raton.y + 84 * u }, (Vector2){ raton.x + raton.width, raton.y + 84 * u }, 5 * u, COL_TEXTO_CONTORNO);

    Interfaz_DibujarTextoCentrado(presionado ? "CLIC: SUBE" : "SUELTA: BAJA",
                                  (Vector2){ raton.x + raton.width * 0.5f, raton.y + raton.height + 45 * u }, TamanioTexto(30),
                                  presionado ? COL_BOTON_VERDE : WHITE, COL_TEXTO_CONTORNO);
}

/* ------------------
 * Subtítulo: nombre de quien habla y hasta dos renglones que se van escribiendo
 * ------------------
*/
static void DibujarSubtitulo(const Cinematica *cinematica, float altoFranja)
{
    static const char *const NOMBRES[] = { [HABLA_NARRADOR] = "", [HABLA_CUBO] = "CUBO", [HABLA_VILLANO] = "??????.exe" };
    static const Color COLORES[] = { [HABLA_NARRADOR] = { 225, 230, 245, 255 }, [HABLA_CUBO] = { 150, 255, 90, 255 }, [HABLA_VILLANO] = { 255, 110, 120, 255 } };

    const Vineta *vineta = &cinematica->cola.frente->dato;
    const float ancho = (float)GetScreenWidth(), alto = (float)GetScreenHeight();
    const int tamanio = TamanioTexto(40);
    const float renglon = (float)tamanio * 1.3f;

    char visible[256];
    int bytes = BytesVisibles(cinematica);
    if (bytes > (int)sizeof visible - 1) bytes = (int)sizeof visible - 1;
    memcpy(visible, vineta->texto, (size_t)bytes);
    visible[bytes] = '\0';

    /* Siempre se centra como si fueran los renglones completos, para que no brinque */
    const bool dosRenglones = strchr(vineta->texto, '\n') != NULL;
    const float centroY = alto - altoFranja * 0.5f + (NOMBRES[vineta->hablante][0] ? renglon * 0.35f : 0.0f);
    float y = dosRenglones ? centroY - renglon * 0.5f : centroY;

    if (NOMBRES[vineta->hablante][0])
        Interfaz_DibujarTextoCentrado(NOMBRES[vineta->hablante], (Vector2){ ancho * 0.5f, y - renglon * 0.95f }, TamanioTexto(30),
                                      COLORES[vineta->hablante], COL_TEXTO_CONTORNO);

    char *segundo = strchr(visible, '\n');
    if (segundo) *segundo++ = '\0';
    Interfaz_DibujarTextoCentrado(visible, (Vector2){ ancho * 0.5f, y }, tamanio, WHITE, COL_TEXTO_CONTORNO);
    if (segundo) Interfaz_DibujarTextoCentrado(segundo, (Vector2){ ancho * 0.5f, y + renglon }, tamanio, WHITE, COL_TEXTO_CONTORNO);
}

/* ------------------
 * Menú de pausa de la animación
 * ------------------
*/
static void DibujarPausa(void)
{
    const float ancho = (float)GetScreenWidth(), alto = (float)GetScreenHeight();
    const float paso = (float)TamanioTexto(30) * 1.8f;
    static const char *const OPCIONES[] = { "P: reanudar", "R: reiniciar la animación", "ENTER: ir al nivel", "ESC: salir al menú" };

    DrawRectangle(0, 0, (int)ancho, (int)alto, Fade(BLACK, 0.6f));
    Interfaz_DibujarTextoCentrado("PAUSA", (Vector2){ ancho * 0.5f, alto * 0.34f }, TamanioTexto(80), WHITE, COL_TEXTO_CONTORNO);
    for (int i = 0; i < 4; i++)
        Interfaz_DibujarTextoCentrado(OPCIONES[i], (Vector2){ ancho * 0.5f, alto * 0.46f + paso * (float)i }, TamanioTexto(30), WHITE, COL_TEXTO_CONTORNO);
}

void Cinematica_Dibujar(const Cinematica *cinematica)
{
    if (!cinematica->cola.frente) {
        ClearBackground(BLACK);
        return;
    }
    DibujarEscena(cinematica);

    const Vineta *vineta = &cinematica->cola.frente->dato;
    const int ancho = GetScreenWidth(), alto = GetScreenHeight();
    const float altoSuperior = (float)alto * CINEMATICA_FRANJA_SUPERIOR, altoInferior = (float)alto * CINEMATICA_FRANJA_INFERIOR;

    if (vineta->escenario == ESCENARIO_WAVE) DibujarAyudaClic(cinematica->tiempoTotal);

    /* Cada viñeta aparece y desaparece en negro, como al pasar una lámina */
    const float entrada = cinematica->tiempoVineta / CINEMATICA_FUNDIDO;
    const float salida = (vineta->duracion - cinematica->tiempoVineta) / CINEMATICA_FUNDIDO;
    const float luz = Clamp(fminf(entrada, salida), 0.0f, 1.0f);
    DrawRectangle(0, 0, ancho, alto, Fade(BLACK, 1.0f - luz));

    /* Franjas de cine: arriba el número de escena y los controles, abajo el subtítulo */
    DrawRectangle(0, 0, ancho, (int)altoSuperior, BLACK);
    DrawRectangle(0, alto - (int)altoInferior, ancho, (int)altoInferior + 1, BLACK);

    const int tamanioAyuda = TamanioTexto(20);
    const Color gris = { 150, 155, 175, 255 };
    const char *ayuda = "CLIC: siguiente    P: pausa    R: reiniciar    ENTER: saltar    ESC: menú";
    const int yAyuda = (int)(altoSuperior * 0.5f) - tamanioAyuda / 2;
    DrawText(TextFormat("ESCENA %d / %d", cinematica->totalVinetas - cinematica->cola.cantidad + 1, cinematica->totalVinetas),
             24, yAyuda, tamanioAyuda, gris);
    DrawText(ayuda, ancho - 24 - MeasureText(ayuda, tamanioAyuda), yAyuda, tamanioAyuda, gris);

    DibujarSubtitulo(cinematica, altoInferior);
    if (cinematica->pausada) DibujarPausa();
}
