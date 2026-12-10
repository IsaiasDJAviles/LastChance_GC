#include "menu.h"
#include "config.h"
#include "escenario.h"
#include "interfaz.h"
#include "musica.h"
#include "nivel.h"
#include <math.h>
#include <string.h>

/* ------------------
 * Tinte de los botones cuando no hay niveles que jugar
 * ------------------
*/
#define TINTE_DESHABILITADO   (Color){ 150, 150, 165, 255 }

/* ------------------
 * Cursor puesto por el menú (solo se cambia cuando hace falta)
 * ------------------
*/
static int cursorActual = MOUSE_CURSOR_DEFAULT;

/* ------------------
 * Escala del menú: 1.0 en 1920 x 1080; se ajusta al lado que más limite
 * ------------------
*/
static float EscalaMenu(void)
{
    const float porAlto  = (float)GetScreenHeight() / MENU_ALTO_REFERENCIA;
    const float porAncho = (float)GetScreenWidth()  / MENU_ANCHO_REFERENCIA;
    return fminf(porAlto, porAncho);
}

/* ------------------
 * La fuente por defecto de raylib es de mapa de bits: en múltiplos de 10
 * se ve nítida. Redondea un tamaño al múltiplo de 10 más cercano.
 * ------------------
*/
static int TamanioNitido(float tamanio)
{
    int redondeado = (int)roundf(tamanio / 10.0f) * 10;
    return redondeado < 10 ? 10 : redondeado;
}

/* ------------------
 * Interpolación suave de 0 a 1 (para las animaciones de apertura)
 * ------------------
*/
static float Suavizar(float t)
{
    if (t <= 0.0f) return 0.0f;
    if (t >= 1.0f) return 1.0f;
    return t * t * (3.0f - 2.0f * t);
}

/* ------------------
 * Mezcla dos colores (t = 0 -> a, t = 1 -> b). ColorLerp solo existe desde raylib 5.5.
 * ------------------
*/
static Color MezclarColores(Color a, Color b, float t)
{
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    return (Color){
        (unsigned char)(a.r + (b.r - a.r) * t),
        (unsigned char)(a.g + (b.g - a.g) * t),
        (unsigned char)(a.b + (b.b - a.b) * t),
        (unsigned char)(a.a + (b.a - a.a) * t)
    };
}

/* ------------------
 * Carga una textura del menú con filtrado suave. Si no existe devuelve una
 * textura vacía (id 0) y el botón se dibuja con primitivas.
 * ------------------
*/
static Texture2D CargarTexturaMenu(const char *ruta)
{
    if (!FileExists(ruta)) {
        TraceLog(LOG_WARNING, "MENU: no se encontro '%s'", ruta);
        return (Texture2D){ 0 };
    }
    Texture2D textura = LoadTexture(ruta);
    if (textura.id != 0) {
        GenTextureMipmaps(&textura);
        SetTextureFilter(textura, TEXTURE_FILTER_TRILINEAR);
    }
    return textura;
}

/* ------------------
 * Carga la canción de fondo del menú (independiente del módulo musica,
 * que se queda con la pista de cada nivel)
 * ------------------
*/
static void CargarMusicaFondo(Menu *menu)
{
    menu->musicaCargada = false;
    if (!IsAudioDeviceReady()) return;
    if (!FileExists(MENU_MUSICA)) {
        TraceLog(LOG_WARNING, "MENU: no se encontro '%s'", MENU_MUSICA);
        return;
    }

    menu->musicaFondo = LoadMusicStream(MENU_MUSICA);
    if (menu->musicaFondo.frameCount == 0 || menu->musicaFondo.stream.buffer == NULL) {
        TraceLog(LOG_WARNING, "MENU: no se pudo cargar '%s'", MENU_MUSICA);
        UnloadMusicStream(menu->musicaFondo);
        menu->musicaFondo = (Music){ 0 };
        return;
    }

    menu->musicaFondo.looping = true;
    SetMusicVolume(menu->musicaFondo, MENU_MUSICA_VOLUMEN);
    menu->musicaCargada = true;
}

/* ------------------
 * Botón listo para usarse con la textura indicada
 * ------------------
*/
static BotonMenu CrearBoton(Texture2D textura)
{
    BotonMenu boton = { 0 };
    boton.textura = textura;
    boton.escalaAnimada = 1.0f;
    boton.habilitado = true;
    return boton;
}

/* ---------------------------
 * CICLO DE VIDA
 * ---------------------------
 */
void Menu_Iniciar(Menu *menu)
{
    memset(menu, 0, sizeof *menu);

    menu->texturaJugar   = CargarTexturaMenu(MENU_TEXTURA_JUGAR);
    menu->texturaNiveles = CargarTexturaMenu(MENU_TEXTURA_NIVELES);
    menu->texturaEditor  = CargarTexturaMenu(MENU_TEXTURA_EDITOR);
    CargarMusicaFondo(menu);

    menu->botonJugar   = CrearBoton(menu->texturaJugar);
    menu->botonNiveles = CrearBoton(menu->texturaNiveles);
    menu->botonEditor  = CrearBoton(menu->texturaEditor);
    for (int i = 0; i < NUM_NIVELES; i++)
        menu->botonesSelector[i] = CrearBoton(menu->texturaJugar);

    menu->tarjetaPresionada = -1;
    menu->camaraFondo.zoom = 1.0f;
    menu->solicitud = MENU_SOLICITUD_NINGUNA;
}

void Menu_Liberar(Menu *menu)
{
    if (menu->musicaCargada) {
        StopMusicStream(menu->musicaFondo);
        UnloadMusicStream(menu->musicaFondo);
        menu->musicaCargada = false;
    }
    if (menu->texturaJugar.id   != 0) UnloadTexture(menu->texturaJugar);
    if (menu->texturaNiveles.id != 0) UnloadTexture(menu->texturaNiveles);
    if (menu->texturaEditor.id  != 0) UnloadTexture(menu->texturaEditor);
    menu->texturaJugar = menu->texturaNiveles = menu->texturaEditor = (Texture2D){ 0 };
}

void Menu_RevisarNiveles(Menu *menu)
{
    menu->cantidadDisponibles = 0;

    for (int i = 0; i < NUM_NIVELES; i++) {
        ResumenNivel *resumen = &menu->niveles[i];
        *resumen = (ResumenNivel){ false, 0, PISTA_NINGUNA };

        /* Se carga en un nivel temporal: solo interesa saber si tiene objetos */
        Nivel temporal;
        Nivel_Iniciar(&temporal, i + 1);
        if (Nivel_Cargar(&temporal, i + 1)) {
            resumen->cantidadObjetos = Nivel_Cantidad(&temporal);
            resumen->musica = temporal.musica;
            resumen->disponible = resumen->cantidadObjetos > 0;
        }
        Nivel_Liberar(&temporal);

        if (resumen->disponible) menu->cantidadDisponibles++;
    }

    const bool hayNiveles = menu->cantidadDisponibles > 0;
    menu->botonJugar.habilitado = hayNiveles;
    menu->botonNiveles.habilitado = hayNiveles;
}

int Menu_SiguienteNivelDisponible(const Menu *menu, int numeroActual)
{
    /* niveles[i] corresponde al nivel i + 1: empezar en i = numeroActual es empezar en el siguiente */
    for (int i = (numeroActual < 0 ? 0 : numeroActual); i < NUM_NIVELES; i++)
        if (menu->niveles[i].disponible) return i + 1;
    return 0;
}

void Menu_Entrar(Menu *menu)
{
    Menu_RevisarNiveles(menu);

    menu->solicitud = MENU_SOLICITUD_NINGUNA;
    menu->selectorAbierto = false;
    menu->aperturaSelector = 0.0f;
    menu->tarjetaPresionada = -1;
    menu->tiempoAvisoSinNiveles = 0.0f;
    menu->botonJugar.presionado = menu->botonNiveles.presionado = menu->botonEditor.presionado = false;

    /* La canción empieza desde el inicio cada vez que se vuelve al menú */
    if (menu->musicaCargada) {
        ResumeMusicStream(menu->musicaFondo);
        StopMusicStream(menu->musicaFondo);
        PlayMusicStream(menu->musicaFondo);
    }
}

void Menu_Salir(Menu *menu)
{
    if (menu->musicaCargada) StopMusicStream(menu->musicaFondo);
    SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    cursorActual = MOUSE_CURSOR_DEFAULT;
}

/* ---------------------------
 * DISPOSICIÓN (se recalcula cada frame: la ventana cambia de tamaño)
 * ---------------------------
 */

/* ------------------
 * Cámara del fondo: el suelo queda en MENU_ALTURA_SUELO de la pantalla
 * ------------------
*/
static void ColocarCamaraFondo(Menu *menu, float tiempoTranscurrido)
{
    const float alto = (float)GetScreenHeight();
    menu->camaraFondo.zoom = alto / ALTO_REFERENCIA;
    menu->camaraFondo.offset = (Vector2){ 0.0f, alto * MENU_ALTURA_SUELO };
    menu->camaraFondo.target.x += MENU_VELOCIDAD_FONDO * tiempoTranscurrido;
    menu->camaraFondo.target.y = 0.0f;

    /* Evita perder precisión si el menú se queda abierto mucho tiempo */
    if (menu->camaraFondo.target.x > 1.0e6f) menu->camaraFondo.target.x = 0.0f;
}

/* ------------------
 * Botones principales: Jugar al centro, Niveles abajo a la izquierda y
 * Editor abajo a la derecha
 * ------------------
*/
static void ColocarBotonesPrincipales(Menu *menu)
{
    const float ancho = (float)GetScreenWidth(), alto = (float)GetScreenHeight();
    const float escala = EscalaMenu();

    menu->botonJugar.centro   = (Vector2){ ancho * 0.50f, alto * 0.47f };
    menu->botonNiveles.centro = (Vector2){ ancho * 0.15f, alto * 0.67f };
    menu->botonEditor.centro  = (Vector2){ ancho * 0.85f, alto * 0.67f };

    menu->botonJugar.radio   = MENU_DIAMETRO_JUGAR * 0.5f * escala;
    menu->botonNiveles.radio = MENU_DIAMETRO_LATERAL * 0.5f * escala;
    menu->botonEditor.radio  = MENU_DIAMETRO_LATERAL * 0.5f * escala;
}

/* ------------------
 * Ventana de niveles: una tarjeta por cada nivel disponible, centradas
 * ------------------
*/
static void ColocarSelector(Menu *menu)
{
    const float ancho = (float)GetScreenWidth(), alto = (float)GetScreenHeight();
    const float escala = EscalaMenu();

    const float anchoTarjeta = 300.0f * escala, altoTarjeta = 330.0f * escala;
    const float separacion = 40.0f * escala, margen = 50.0f * escala;
    const float altoEncabezado = 110.0f * escala, altoPie = 70.0f * escala;

    const int cantidad = menu->cantidadDisponibles > 0 ? menu->cantidadDisponibles : 1;
    const float anchoContenido = (float)cantidad * anchoTarjeta + (float)(cantidad - 1) * separacion;
    const float anchoPanel = fmaxf(anchoContenido + 2.0f * margen, 760.0f * escala);   /* que quepa el texto de ayuda */
    const float altoPanel = altoEncabezado + altoTarjeta + altoPie;

    menu->panelSelector = (Rectangle){ (ancho - anchoPanel) * 0.5f, (alto - altoPanel) * 0.5f, anchoPanel, altoPanel };

    float x = menu->panelSelector.x + (anchoPanel - anchoContenido) * 0.5f;
    const float y = menu->panelSelector.y + altoEncabezado;
    for (int i = 0; i < NUM_NIVELES; i++) {
        if (!menu->niveles[i].disponible) {
            menu->tarjetas[i] = (Rectangle){ 0 };
            continue;
        }
        menu->tarjetas[i] = (Rectangle){ x, y, anchoTarjeta, altoTarjeta };
        menu->botonesSelector[i].centro = (Vector2){ x + anchoTarjeta * 0.5f, y + altoTarjeta - 85.0f * escala };
        menu->botonesSelector[i].radio = MENU_DIAMETRO_SELECTOR * 0.5f * escala;
        x += anchoTarjeta + separacion;
    }
}

/* ---------------------------
 * ENTRADA
 * ---------------------------
 */

/* ------------------
 * Acerca un valor a su objetivo de forma exponencial (independiente de los FPS)
 * ------------------
*/
static float Acercar(float actual, float objetivo, float rapidez, float tiempoTranscurrido)
{
    return actual + (objetivo - actual) * fminf(1.0f, rapidez * tiempoTranscurrido);
}

/* ------------------
 * Procesa el mouse sobre un botón redondo. El clic cuenta al SOLTAR sobre
 * el botón (así se ve cómo se hunde). Devuelve true si se hizo clic.
 * ------------------
*/
static bool ActualizarBoton(BotonMenu *boton, Vector2 raton, bool permitirMouse, float tiempoTranscurrido)
{
    boton->sobreElBoton = permitirMouse && CheckCollisionPointCircle(raton, boton->centro, boton->radio);

    bool clic = false;
    if (boton->sobreElBoton && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) boton->presionado = true;
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        clic = boton->presionado && boton->sobreElBoton;
        boton->presionado = false;
    }
    if (!permitirMouse) boton->presionado = false;

    const float objetivo = (boton->presionado && boton->sobreElBoton) ? 0.92f
                         : boton->sobreElBoton ? 1.08f : 1.0f;
    boton->escalaAnimada = Acercar(boton->escalaAnimada, objetivo, 14.0f, tiempoTranscurrido);
    return clic;
}

/* ------------------
 * Se intentó jugar sin niveles: la leyenda parpadea y tiembla un momento
 * ------------------
*/
static void AvisarSinNiveles(Menu *menu)
{
    menu->tiempoAvisoSinNiveles = 1.0f;
}

/* ------------------
 * Pide a main jugar el nivel indicado (1..NUM_NIVELES), sin animaciones
 * ------------------
*/
static void SolicitarJugar(Menu *menu, int numeroNivel)
{
    menu->solicitud = MENU_SOLICITUD_JUGAR;
    menu->nivelSolicitado = numeroNivel;
}

/* ------------------
 * Número del primer nivel disponible, o 0 si no hay ninguno
 * ------------------
*/
static int PrimerNivelDisponible(const Menu *menu)
{
    return Menu_SiguienteNivelDisponible(menu, 0);
}

/* ------------------
 * Botón Jugar: la historia completa, desde el primer nivel disponible
 * ------------------
*/
static void AccionJugar(Menu *menu)
{
    const int primero = PrimerNivelDisponible(menu);
    if (primero == 0) {
        AvisarSinNiveles(menu);
        return;
    }
    menu->solicitud = MENU_SOLICITUD_HISTORIA;
    menu->nivelSolicitado = primero;
}

/* ------------------
 * Botón Niveles (estrella): abre la lista de niveles disponibles
 * ------------------
*/
static void AccionNiveles(Menu *menu)
{
    if (menu->cantidadDisponibles == 0) {
        AvisarSinNiveles(menu);
        return;
    }
    menu->selectorAbierto = true;
    menu->tarjetaPresionada = -1;
    for (int i = 0; i < NUM_NIVELES; i++) {
        menu->botonesSelector[i].escalaAnimada = 1.0f;
        menu->botonesSelector[i].presionado = false;
    }
}

/* ------------------
 * Entrada mientras la ventana de niveles está abierta
 * ------------------
*/
static void ActualizarSelector(Menu *menu, Vector2 raton, float tiempoTranscurrido)
{
    /* ESC o un clic fuera de la ventana la cierran */
    if (IsKeyPressed(KEY_ESCAPE) ||
        (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !CheckCollisionPointRec(raton, menu->panelSelector))) {
        menu->selectorAbierto = false;
        return;
    }

    /* Atajo: las teclas 1..N juegan ese nivel si está disponible */
    for (int i = 0; i < NUM_NIVELES && i < 9; i++) {
        if (IsKeyPressed(KEY_ONE + i) && menu->niveles[i].disponible) {
            SolicitarJugar(menu, i + 1);
            return;
        }
    }

    for (int i = 0; i < NUM_NIVELES; i++) {
        if (!menu->niveles[i].disponible) continue;

        BotonMenu *boton = &menu->botonesSelector[i];
        boton->sobreElBoton = CheckCollisionPointRec(raton, menu->tarjetas[i]);

        if (boton->sobreElBoton && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) menu->tarjetaPresionada = i;
        boton->presionado = (menu->tarjetaPresionada == i);

        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && menu->tarjetaPresionada == i) {
            menu->tarjetaPresionada = -1;
            if (boton->sobreElBoton) {
                SolicitarJugar(menu, i + 1);
                return;
            }
        }

        const float objetivo = (boton->presionado && boton->sobreElBoton) ? 0.92f
                             : boton->sobreElBoton ? 1.12f : 1.0f;
        boton->escalaAnimada = Acercar(boton->escalaAnimada, objetivo, 14.0f, tiempoTranscurrido);
    }
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) menu->tarjetaPresionada = -1;
}

/* ------------------
 * Manita sobre lo que se puede presionar
 * ------------------
*/
static void ActualizarCursor(const Menu *menu)
{
    bool sobreAlgo = false;
    if (menu->selectorAbierto) {
        for (int i = 0; i < NUM_NIVELES; i++)
            sobreAlgo = sobreAlgo || (menu->niveles[i].disponible && menu->botonesSelector[i].sobreElBoton);
    } else {
        sobreAlgo = menu->botonJugar.sobreElBoton || menu->botonNiveles.sobreElBoton || menu->botonEditor.sobreElBoton;
    }
    const int cursorDeseado = sobreAlgo ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT;
    if (cursorDeseado != cursorActual) {
        SetMouseCursor(cursorDeseado);
        cursorActual = cursorDeseado;
    }
}

void Menu_Actualizar(Menu *menu, float tiempoTranscurrido)
{
    menu->tiempo += tiempoTranscurrido;
    if (menu->musicaCargada) UpdateMusicStream(menu->musicaFondo);

    ColocarCamaraFondo(menu, tiempoTranscurrido);
    ColocarBotonesPrincipales(menu);
    ColocarSelector(menu);

    if (menu->tiempoAvisoSinNiveles > 0.0f) menu->tiempoAvisoSinNiveles -= tiempoTranscurrido;
    menu->aperturaSelector = Acercar(menu->aperturaSelector, menu->selectorAbierto ? 1.0f : 0.0f, 12.0f, tiempoTranscurrido);

    const Vector2 raton = GetMousePosition();
    const bool mouseEnPrincipal = !menu->selectorAbierto;

    /* Los botones principales siempre se animan, pero solo responden sin la ventana de niveles */
    const bool clicJugar   = ActualizarBoton(&menu->botonJugar,   raton, mouseEnPrincipal, tiempoTranscurrido);
    const bool clicNiveles = ActualizarBoton(&menu->botonNiveles, raton, mouseEnPrincipal, tiempoTranscurrido);
    const bool clicEditor  = ActualizarBoton(&menu->botonEditor,  raton, mouseEnPrincipal, tiempoTranscurrido);

    if (menu->selectorAbierto) {
        ActualizarSelector(menu, raton, tiempoTranscurrido);
    } else {
        if (clicJugar || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) AccionJugar(menu);
        else if (clicNiveles)                                                AccionNiveles(menu);
        else if (clicEditor || IsKeyPressed(KEY_E))                          menu->solicitud = MENU_SOLICITUD_EDITOR;
    }

    ActualizarCursor(menu);
}

/* ---------------------------
 * DIBUJO
 * ---------------------------
 */

/* ------------------
 * Texto centrado con contorno grueso y sombra (para el título)
 * ------------------
*/
static void DibujarTextoGrueso(const char *texto, Vector2 centro, int tamanio, Color color, Color contorno, float alfa)
{
    const int ancho = MeasureText(texto, tamanio);
    const int x = (int)(centro.x - (float)ancho * 0.5f), y = (int)(centro.y - (float)tamanio * 0.5f);
    int grosor = tamanio / 16;
    if (grosor < 2) grosor = 2;

    /* Sombra */
    DrawText(texto, x + grosor, y + grosor * 2, tamanio, Fade(BLACK, 0.35f * alfa));

    /* Contorno: anillos en 8 direcciones */
    static const int DIRECCIONES[8][2] = { {1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1} };
    for (int r = 1; r <= grosor; r++)
        for (int d = 0; d < 8; d++)
            DrawText(texto, x + DIRECCIONES[d][0] * r, y + DIRECCIONES[d][1] * r, tamanio, Fade(contorno, alfa));

    DrawText(texto, x, y, tamanio, Fade(color, alfa));
}

/* ------------------
 * Fondo animado: los mismos cuadros y suelo que el juego, desplazándose
 * ------------------
*/
static void DibujarFondo(const Menu *menu)
{
    Escenario_DibujarFondo(menu->camaraFondo);
    BeginMode2D(menu->camaraFondo);
    Escenario_DibujarSuelo(Escenario_MundoVisible(menu->camaraFondo), 0.0f);
    EndMode2D();
}

/* ------------------
 * Título (VENTANA_TITULO) arriba al centro, con un leve vaivén
 * ------------------
*/
static void DibujarTitulo(const Menu *menu)
{
    const float ancho = (float)GetScreenWidth(), alto = (float)GetScreenHeight();
    const float escala = EscalaMenu();

    int tamanio = Interfaz_AjustarTamanioTexto(VENTANA_TITULO, ancho * 0.9f, TamanioNitido(110.0f * escala), 20);
    if (tamanio >= 20) tamanio = (tamanio / 10) * 10;

    const float vaiven = sinf(menu->tiempo * 1.8f) * 6.0f * escala;
    DibujarTextoGrueso(VENTANA_TITULO, (Vector2){ ancho * 0.5f, alto * 0.14f + vaiven }, tamanio,
                       COL_TITULO_MENU, COL_TEXTO_CONTORNO, 1.0f);
}

/* ------------------
 * Dibuja un botón redondo con su textura (o con primitivas si no cargó)
 * ------------------
*/
static void DibujarBoton(const BotonMenu *boton, float escalaExtra, float alfa)
{
    const float diametro = 2.0f * boton->radio * boton->escalaAnimada * escalaExtra;
    Color tinte = boton->habilitado ? WHITE : TINTE_DESHABILITADO;
    tinte = Fade(tinte, alfa);

    if (boton->textura.id != 0) {
        const float anchoTextura = (float)boton->textura.width, altoTextura = (float)boton->textura.height;
        const float mayor = fmaxf(anchoTextura, altoTextura);
        const float anchoDestino = diametro * anchoTextura / mayor;
        const float altoDestino  = diametro * altoTextura / mayor;
        DrawTexturePro(boton->textura,
                       (Rectangle){ 0, 0, anchoTextura, altoTextura },
                       (Rectangle){ boton->centro.x, boton->centro.y, anchoDestino, altoDestino },
                       (Vector2){ anchoDestino * 0.5f, altoDestino * 0.5f }, 0.0f, tinte);
    } else {
        /* Respaldo: aro amarillo con centro azul, como los PNG */
        DrawCircleV(boton->centro, diametro * 0.5f, Fade(COL_TITULO_MENU, alfa));
        DrawCircleV(boton->centro, diametro * 0.42f, Fade((Color){ 0, 0, 235, 255 }, alfa));
    }
}

/* ------------------
 * Texto centrado con el contorno normal de la interfaz y transparencia
 * ------------------
*/
static void DibujarEtiqueta(const char *texto, Vector2 centro, int tamanio, Color color, float alfa)
{
    Interfaz_DibujarTextoCentrado(texto, centro, tamanio, Fade(color, alfa), Fade(COL_TEXTO_CONTORNO, alfa));
}

/* ------------------
 * Botones principales con sus etiquetas; abajo de la estrella va la
 * cantidad de niveles o la leyenda MENU_TEXTO_SIN_NIVELES
 * ------------------
*/
static void DibujarBotonesPrincipales(const Menu *menu)
{
    const float escala = EscalaMenu();

    /* Jugar late suavemente para invitar a presionarlo */
    const float latido = menu->botonJugar.habilitado ? 1.0f + 0.03f * sinf(menu->tiempo * 3.2f) : 1.0f;
    DibujarBoton(&menu->botonJugar, latido, 1.0f);
    DibujarBoton(&menu->botonNiveles, 1.0f, 1.0f);
    DibujarBoton(&menu->botonEditor, 1.0f, 1.0f);

    const int tamanioEtiqueta = TamanioNitido(40.0f * escala);
    const int tamanioLeyenda  = TamanioNitido(30.0f * escala);
    const float separacion = 36.0f * escala;

    /* Niveles */
    const BotonMenu *niveles = &menu->botonNiveles;
    const float yEtiquetaNiveles = niveles->centro.y + niveles->radio + separacion;
    DibujarEtiqueta("NIVELES", (Vector2){ niveles->centro.x, yEtiquetaNiveles }, tamanioEtiqueta, WHITE, 1.0f);

    Vector2 posicionLeyenda = { niveles->centro.x, yEtiquetaNiveles + (float)tamanioEtiqueta * 0.5f + (float)tamanioLeyenda * 0.5f + 10.0f * escala };
    if (menu->cantidadDisponibles == 0) {
        Color color = COL_TITULO_MENU;
        if (menu->tiempoAvisoSinNiveles > 0.0f) {
            const float fuerza = menu->tiempoAvisoSinNiveles;
            posicionLeyenda.x += sinf(menu->tiempo * 55.0f) * 8.0f * escala * fuerza;
            color = MezclarColores(COL_TITULO_MENU, COL_AVISO_MENU, fuerza);
        }
        DibujarEtiqueta(MENU_TEXTO_SIN_NIVELES, posicionLeyenda, tamanioLeyenda, color, 1.0f);
    } else {
        const char *texto = (menu->cantidadDisponibles == 1) ? "1 nivel disponible"
                          : TextFormat("%d niveles disponibles", menu->cantidadDisponibles);
        DibujarEtiqueta(texto, posicionLeyenda, tamanioLeyenda, (Color){ 210, 225, 255, 255 }, 1.0f);
    }

    /* Editor */
    const BotonMenu *editor = &menu->botonEditor;
    DibujarEtiqueta("EDITOR DE NIVELES", (Vector2){ editor->centro.x, editor->centro.y + editor->radio + separacion },
                    tamanioEtiqueta, WHITE, 1.0f);
}

/* ------------------
 * Ventana con las tarjetas de los niveles disponibles
 * ------------------
*/
static void DibujarSelector(const Menu *menu)
{
    const float apertura = Suavizar(menu->aperturaSelector);
    if (apertura <= 0.01f) return;

    const float ancho = (float)GetScreenWidth(), alto = (float)GetScreenHeight();
    const float escala = EscalaMenu();
    const float desplazamiento = (1.0f - apertura) * 40.0f * escala;   /* sube mientras aparece */

    DrawRectangle(0, 0, (int)ancho, (int)alto, Fade(BLACK, 0.55f * apertura));

    /* Panel con borde (dos rectángulos redondeados: compatible con raylib 5.x) */
    Rectangle panel = menu->panelSelector;
    panel.y += desplazamiento;
    const float borde = 5.0f * escala;
    DrawRectangleRounded((Rectangle){ panel.x - borde, panel.y - borde, panel.width + 2 * borde, panel.height + 2 * borde },
                         0.10f, 10, Fade(COL_PANEL_BORDE, apertura));
    DrawRectangleRounded(panel, 0.10f, 10, Fade(COL_PANEL, 0.96f * apertura));

    DibujarEtiqueta("NIVELES DISPONIBLES", (Vector2){ panel.x + panel.width * 0.5f, panel.y + 55.0f * escala },
                    TamanioNitido(50.0f * escala), COL_TITULO_MENU, apertura);

    for (int i = 0; i < NUM_NIVELES; i++) {
        if (!menu->niveles[i].disponible) continue;

        const BotonMenu *boton = &menu->botonesSelector[i];
        Rectangle tarjeta = menu->tarjetas[i];
        tarjeta.y += desplazamiento;

        const Color colorBorde = boton->sobreElBoton ? COL_BOTON_VERDE : COL_PANEL_BORDE;
        DrawRectangleRounded((Rectangle){ tarjeta.x - borde, tarjeta.y - borde, tarjeta.width + 2 * borde, tarjeta.height + 2 * borde },
                             0.12f, 10, Fade(colorBorde, apertura));
        DrawRectangleRounded(tarjeta, 0.12f, 10, Fade(boton->sobreElBoton ? COL_DESPLEGABLE_HOVER : COL_DESPLEGABLE, apertura));

        const float centroX = tarjeta.x + tarjeta.width * 0.5f;
        DibujarEtiqueta(TextFormat("NIVEL %d", i + 1), (Vector2){ centroX, tarjeta.y + 50.0f * escala },
                        TamanioNitido(40.0f * escala), WHITE, apertura);
        DibujarEtiqueta(TextFormat("%d objetos", menu->niveles[i].cantidadObjetos),
                        (Vector2){ centroX, tarjeta.y + 100.0f * escala }, TamanioNitido(20.0f * escala),
                        (Color){ 210, 225, 255, 255 }, apertura);
        DibujarEtiqueta(TextFormat("Musica: %s", Musica_Nombre(menu->niveles[i].musica)),
                        (Vector2){ centroX, tarjeta.y + 130.0f * escala }, TamanioNitido(20.0f * escala),
                        (Color){ 210, 225, 255, 255 }, apertura);

        BotonMenu botonDesplazado = *boton;
        botonDesplazado.centro.y += desplazamiento;
        DibujarBoton(&botonDesplazado, 1.0f, apertura);
    }

    DibujarEtiqueta("Clic en un nivel para jugarlo   |   ESC o clic fuera: cerrar",
                    (Vector2){ panel.x + panel.width * 0.5f, panel.y + panel.height - 35.0f * escala },
                    TamanioNitido(20.0f * escala), (Color){ 170, 180, 205, 255 }, apertura);
}

void Menu_Dibujar(const Menu *menu)
{
    DibujarFondo(menu);
    DibujarTitulo(menu);
    DibujarBotonesPrincipales(menu);
    DibujarSelector(menu);
}
