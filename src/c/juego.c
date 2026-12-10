#include "juego.h"
#include "config.h"
#include "escenario.h"
#include "interfaz.h"
#include "musica.h"
#include <math.h>
#include <string.h>

/* ------------------
 * La acción del jugador (saltar o subir) está activa: Espacio, Arriba, W o clic izquierdo
 * ------------------
*/
static bool EntradaAccionPresionada(void)
{
    return IsKeyDown(KEY_SPACE) || IsKeyDown(KEY_UP) || IsKeyDown(KEY_W) ||
           IsMouseButtonDown(MOUSE_BUTTON_LEFT);
}

/* ------------------
 * Porcentaje (0 a 100) del nivel recorrido
 * ------------------
*/
static float Progreso(const Juego *juego)
{
    float p = juego->jugador.pos.x / juego->finX * 100.0f;
    return p < 0.0f ? 0.0f : (p > 100.0f ? 100.0f : p);
}

/* ------------------
 * OBJETOS CERCANOS
 * Se juntan una vez por frame en un arreglo chico para que los pasos de
 * física no recorran toda la lista.
 * ------------------
*/
static void ActualizarCercanos(Juego *juego)
{
    const float izquierda = juego->jugador.pos.x - 4.0f * CASILLA;
    const float derecha   = juego->jugador.pos.x + 4.0f * CASILLA + VELOCIDAD_JUGADOR * 0.05f;
    const float arriba    = juego->jugador.pos.y - 7.0f * CASILLA;
    const float abajo     = juego->jugador.pos.y + 7.0f * CASILLA;

    juego->cantidadCercanos = 0;
    for (const struct nodo *aux = juego->nivel->objetos; aux; aux = aux->link) {
        Rectangle area = Objetos_Rect(&aux->dato);
        if (area.x + area.width < izquierda || area.x > derecha) continue;
        if (area.y + area.height < arriba   || area.y > abajo)   continue;

        if (juego->cantidadCercanos < JUEGO_MAX_CERCANOS)
            juego->cercanos[juego->cantidadCercanos++] = &aux->dato;
    }
}

/* ------------------
 * CÁMARA
 * El zoom hace que siempre se vean ALTO_REFERENCIA px de mundo de alto.
 * ------------------
*/
static float CamaraYObjetivo(const Juego *juego)
{
    if (juego->jugador.vehiculo == VEHICULO_CUBO) {
        float referencia = fminf(juego->pasillo.pisoY, juego->jugador.pos.y + CAMARA_ELEVACION_CUBO);
        return referencia - (CAMARA_SUELO_CUBO - 0.5f) * ALTO_REFERENCIA;
    }
    return (juego->pasillo.pisoObjetivoY + juego->pasillo.techoObjetivoY) * 0.5f;
}

/* ------------------
 * Acerca la cámara a su objetivo; con saltarSuavizado la coloca de golpe
 * ------------------
*/
static void ActualizarCamara(Juego *juego, float tiempoTranscurrido, bool saltarSuavizado)
{
    const float ancho = (float)GetScreenWidth(), alto = (float)GetScreenHeight();
    float objetivo = CamaraYObjetivo(juego);

    if (saltarSuavizado) juego->camaraY = objetivo;
    else                 juego->camaraY += (objetivo - juego->camaraY) * (1.0f - expf(-CAMARA_SUAVIZADO * tiempoTranscurrido));

    juego->camara.zoom = alto / ALTO_REFERENCIA;
    juego->camara.rotation = 0.0f;
    juego->camara.offset = (Vector2){ ancho * CAMARA_POSICION_X, alto * 0.5f };

    float x = (juego->estado == JUEGO_COMPLETADO) ? juego->finX : juego->jugador.pos.x;
    juego->camara.target = (Vector2){ x, juego->camaraY };
}

/* ------------------
 * PARTÍCULAS
 * ------------------
*/
static void GenerarParticulasMuerte(Juego *juego)
{
    for (int i = 0; i < JUEGO_MAX_PARTICULAS; i++) {
        Particula *p = &juego->particulas[i];
        float angulo = GetRandomValue(0, 359) * DEG2RAD;
        float rapidez = (float)GetRandomValue(150, 650);
        p->pos = juego->jugador.pos;
        p->vel = (Vector2){ cosf(angulo) * rapidez, sinf(angulo) * rapidez - 200.0f };
        p->vida = p->vidaMaxima = GetRandomValue(50, 100) / 100.0f;
        p->tamanio = (float)GetRandomValue(6, 16);
        p->color = (i % 2) ? COL_JUGADOR_PRINCIPAL : COL_JUGADOR_SECUNDARIO;
    }
}

/* ------------------
 * Mueve y apaga las partículas de la explosión
 * ------------------
*/
static void ActualizarParticulas(Juego *juego, float tiempoTranscurrido)
{
    for (int i = 0; i < JUEGO_MAX_PARTICULAS; i++) {
        Particula *p = &juego->particulas[i];
        if (p->vida <= 0.0f) continue;
        p->vida -= tiempoTranscurrido;
        p->vel.y += 900.0f * tiempoTranscurrido;
        p->pos.x += p->vel.x * tiempoTranscurrido;
        p->pos.y += p->vel.y * tiempoTranscurrido;
    }
}

/* ------------------
 * Dibuja las partículas de la explosión del jugador
 * ------------------
*/
static void DibujarParticulas(const Juego *juego)
{
    for (int i = 0; i < JUEGO_MAX_PARTICULAS; i++) {
        const Particula *p = &juego->particulas[i];
        if (p->vida <= 0.0f) continue;
        float alfa = p->vida / p->vidaMaxima;
        DrawRectangleV((Vector2){ p->pos.x - p->tamanio * 0.5f, p->pos.y - p->tamanio * 0.5f },
                       (Vector2){ p->tamanio, p->tamanio }, Fade(p->color, alfa));
    }
}

/* ------------------
 * REGLAS
 * ------------------
*/

/* ------------------
 * Empieza un intento: jugador en la salida, pasillo base y música desde el segundo 0
 * ------------------
*/
static void ReiniciarIntento(Juego *juego, bool primerIntento)
{
    Jugador_Iniciar(&juego->jugador);
    Pasillo_Reiniciar(&juego->pasillo);
    juego->estado = JUEGO_JUGANDO;
    juego->pausado = false;
    juego->acumulador = 0.0f;
    juego->temporizadorEstado = 0.0f;
    juego->saltoBloqueado = EntradaAccionPresionada();
    for (int i = 0; i < JUEGO_MAX_PARTICULAS; i++) juego->particulas[i].vida = 0.0f;

    if (primerIntento) Musica_Reproducir();
    else               Musica_Reiniciar();

    ActualizarCercanos(juego);
    ActualizarCamara(juego, 0.0f, true);
}

/* ------------------
 * El jugador muere: explosión y música en pausa
 * ------------------
*/
static void Matar(Juego *juego)
{
    juego->estado = JUEGO_MUERTO;
    juego->temporizadorEstado = 0.0f;
    GenerarParticulasMuerte(juego);
    Musica_Pausar();   /* como en GD: la música se pausa al morir */
}

/* ------------------
 * Si el cuerpo del jugador toca un portal: cambia de vehículo y el pasillo
 * se reacomoda.
 * ------------------
*/
static void RevisarPortales(Juego *juego)
{
    Rectangle cuerpo = Jugador_Cuerpo(&juego->jugador);
    for (int i = 0; i < juego->cantidadCercanos; i++) {
        const ObjetoNivel *objeto = juego->cercanos[i];
        if (!Objetos_EsPortal(objeto) || !Objetos_Colisiona(objeto, cuerpo)) continue;

        Jugador_CambiarVehiculo(&juego->jugador, Objetos_VehiculoDePortal(objeto));
        Pasillo_AplicarPortal(&juego->pasillo, objeto);
        cuerpo = Jugador_Cuerpo(&juego->jugador);
    }
}

void Juego_Iniciar(Juego *juego, const Nivel *nivel)
{
    memset(juego, 0, sizeof *juego);
    juego->nivel = nivel;
    juego->finX = Nivel_FinX(nivel);
    juego->intentos = 1;

    Musica_Seleccionar(nivel->musica);
    ReiniciarIntento(juego, true);
}

void Juego_Terminar(Juego *juego)
{
    (void)juego;
    Musica_Detener();
}

void Juego_ActivarCadena(Juego *juego, int siguienteNivel)
{
    juego->enCadena = true;
    juego->siguienteNivel = siguienteNivel;
    juego->siguienteNivelSolicitado = false;
    juego->botonFinalPresionado = false;
}

/* ------------------
 * Botón que aparece al completar un nivel en cadena:
 * SIGUIENTE NIVEL, o VOLVER AL MENU si ya no hay más niveles
 * ------------------
*/
static BotonInterfaz BotonFinalDeNivel(const Juego *juego)
{
    const float ancho = (float)GetScreenWidth(), alto = (float)GetScreenHeight();
    const float anchoBoton = 420.0f, altoBoton = 78.0f;

    BotonInterfaz boton = { 0 };
    boton.area = (Rectangle){ (ancho - anchoBoton) * 0.5f, alto * 0.38f + 130.0f, anchoBoton, altoBoton };
    boton.forma = FORMA_RECTANGULO;
    boton.icono = ICONO_NINGUNO;
    boton.etiqueta = NULL;   /* el texto se dibuja aparte, más grande */
    boton.color = (juego->siguienteNivel > 0) ? COL_BOTON_VERDE : COL_BOTON_CIAN;
    boton.habilitado = true;
    return boton;
}

/* ------------------
 * Texto del botón final
 * ------------------
*/
static const char *TextoBotonFinal(const Juego *juego)
{
    return (juego->siguienteNivel > 0) ? "SIGUIENTE NIVEL" : "VOLVER AL MENU";
}

/* ------------------
 * Ir al siguiente nivel (o al menú si era el último)
 * ------------------
*/
static void ConfirmarFinDeNivel(Juego *juego)
{
    if (juego->siguienteNivel > 0) juego->siguienteNivelSolicitado = true;
    else                           juego->salidaSolicitada = true;
}

/* ------------------
 * Entrada en la pantalla de nivel completado cuando se juega en cadena.
 * Clic en el botón o Enter: siguiente nivel. R: repetir este nivel.
 * El clic cuenta al SOLTAR sobre el botón.
 * ------------------
*/
static void ActualizarFinEnCadena(Juego *juego)
{
    if (juego->temporizadorEstado <= 0.4f) return;   /* deja terminar el desvanecido */

    if (IsKeyPressed(KEY_R)) {
        juego->intentos = 1;
        juego->mejorProgreso = 0.0f;
        juego->botonFinalPresionado = false;
        ReiniciarIntento(juego, false);
        return;
    }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
        ConfirmarFinDeNivel(juego);
        return;
    }

    const BotonInterfaz boton = BotonFinalDeNivel(juego);
    const bool sobreElBoton = Interfaz_BotonContiene(&boton, GetMousePosition());

    if (sobreElBoton && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) juego->botonFinalPresionado = true;
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        if (juego->botonFinalPresionado && sobreElBoton) ConfirmarFinDeNivel(juego);
        juego->botonFinalPresionado = false;
    }
}

void Juego_Actualizar(Juego *juego, float tiempoTranscurrido)
{
    if (IsKeyPressed(KEY_ESCAPE)) {
        juego->salidaSolicitada = true;
        return;
    }
    if (IsKeyPressed(KEY_H)) juego->mostrarHitboxes = !juego->mostrarHitboxes;
    if (IsKeyPressed(KEY_R) && juego->estado != JUEGO_COMPLETADO) {
        juego->intentos++;
        ReiniciarIntento(juego, false);
    }

    /* Pausa: solo mientras se juega (al morir la música ya está en pausa) */
    if (IsKeyPressed(KEY_P) && juego->estado == JUEGO_JUGANDO) {
        juego->pausado = !juego->pausado;
        if (juego->pausado) Musica_Pausar();
        else                Musica_Reanudar();
    }
    if (juego->pausado) return;

    if (tiempoTranscurrido > 0.05f) tiempoTranscurrido = 0.05f;   /* evita saltos enormes si la ventana se congela */

    bool accion = EntradaAccionPresionada();
    if (juego->saltoBloqueado) {
        if (!accion) juego->saltoBloqueado = false;
        accion = false;
    }

    ActualizarParticulas(juego, tiempoTranscurrido);

    switch (juego->estado) {
    case JUEGO_JUGANDO:
        ActualizarCercanos(juego);

        /* Paso fijo: la física no depende de los FPS */
        juego->acumulador += tiempoTranscurrido;
        while (juego->acumulador >= PASO_FISICA) {
            juego->acumulador -= PASO_FISICA;

            Pasillo_Actualizar(&juego->pasillo, PASO_FISICA);
            if (!Jugador_Paso(&juego->jugador, PASO_FISICA, accion, Pasillo_Limites(&juego->pasillo),
                              juego->cercanos, juego->cantidadCercanos)) {
                Matar(juego);
                break;
            }
            RevisarPortales(juego);

            if (juego->jugador.pos.x >= juego->finX) {
                juego->estado = JUEGO_COMPLETADO;
                juego->temporizadorEstado = 0.0f;
                break;
            }
        }
        juego->mejorProgreso = fmaxf(juego->mejorProgreso, Progreso(juego));
        break;

    case JUEGO_MUERTO:
        juego->temporizadorEstado += tiempoTranscurrido;
        if (juego->temporizadorEstado >= TIEMPO_REAPARICION) {
            juego->intentos++;
            ReiniciarIntento(juego, false);
        }
        break;

    case JUEGO_COMPLETADO:
        juego->temporizadorEstado += tiempoTranscurrido;
        juego->jugador.pos.x += VELOCIDAD_JUGADOR * tiempoTranscurrido;   /* sigue corriendo fuera de cámara */
        if (juego->enCadena) {
            ActualizarFinEnCadena(juego);
        } else if (juego->temporizadorEstado > 0.4f &&
            (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT))) {
            juego->intentos = 1;
            juego->mejorProgreso = 0.0f;
            ReiniciarIntento(juego, false);
        }
        break;
    }

    ActualizarCamara(juego, tiempoTranscurrido, false);
}

/* ------------------
 * DIBUJO
 * ------------------
*/
/* ------------------
 * Pantalla final en cadena: botón SIGUIENTE NIVEL (o VOLVER AL MENU) y ayuda.
 * El botón aparece cuando termina el desvanecido (a = 1).
 * ------------------
*/
static void DibujarFinEnCadena(const Juego *juego, float a)
{
    const float ancho = (float)GetScreenWidth(), alto = (float)GetScreenHeight();

    if (juego->siguienteNivel == 0) {
        Interfaz_DibujarTextoCentrado("Completaste todos los niveles!", (Vector2){ ancho * 0.5f, alto * 0.38f + 100 }, 26,
                                      Fade(COL_TITULO_MENU, a), Fade(COL_TEXTO_CONTORNO, a));
    }

    if (a >= 1.0f) {
        const BotonInterfaz boton = BotonFinalDeNivel(juego);
        const bool sobreElBoton = Interfaz_BotonContiene(&boton, GetMousePosition());
        const bool hundido = juego->botonFinalPresionado && sobreElBoton;
        Interfaz_DibujarBoton(&boton, sobreElBoton, hundido);

        const Vector2 centro = { boton.area.x + boton.area.width * 0.5f,
                                 boton.area.y + boton.area.height * 0.5f + (hundido ? 3.0f : 0.0f) };
        Interfaz_DibujarTextoCentrado(TextoBotonFinal(juego), centro, 36, WHITE, COL_TEXTO_CONTORNO);
    }

    const char *ayuda = (juego->siguienteNivel > 0) ? "ENTER: siguiente nivel    R: repetir    ESC: menu"
                                                    : "ENTER: volver al menu    R: repetir    ESC: menu";
    Interfaz_DibujarTextoCentrado(ayuda, (Vector2){ ancho * 0.5f, alto * 0.38f + 250 }, 22,
                                  Fade(WHITE, a), Fade(COL_TEXTO_CONTORNO, a));
}

static void DibujarInterfazJuego(const Juego *juego)
{
    const float ancho = (float)GetScreenWidth(), alto = (float)GetScreenHeight();

    /* Barra de progreso */
    float porcentaje = Progreso(juego);
    float bw = ancho * 0.4f, bh = 16.0f, bx = (ancho - bw) * 0.5f, by = 18.0f;
    DrawRectangleRounded((Rectangle){ bx - 3, by - 3, bw + 6, bh + 6 }, 1.0f, 8, (Color){ 0, 0, 0, 160 });
    if (porcentaje > 1.0f) {
        DrawRectangleRounded((Rectangle){ bx, by, bw * porcentaje / 100.0f, bh }, 1.0f, 8, COL_BOTON_VERDE);
    }
    Interfaz_DibujarTextoContorno(TextFormat("%d%%", (int)porcentaje), bx + bw + 14, by - 3, 22, WHITE, COL_TEXTO_CONTORNO);
    Interfaz_DibujarTextoContorno(TextFormat("Mejor: %d%%", (int)juego->mejorProgreso), bx, by + bh + 8, 16,
                                  (Color){ 210, 225, 255, 255 }, COL_TEXTO_CONTORNO);

    Interfaz_DibujarTextoContorno("ESC: volver   R: reiniciar   P: pausa   H: hitboxes   Espacio / clic: accion",
                                  16, alto - 30, 18, WHITE, COL_TEXTO_CONTORNO);

    if (juego->mostrarHitboxes) {
        Interfaz_DibujarTextoContorno(TextFormat("Vehiculo: %s   piso: %.1f   techo: %.1f   cercanos: %d",
                                      Jugador_NombreVehiculo(juego->jugador.vehiculo),
                                      -juego->pasillo.pisoY / CASILLA, -juego->pasillo.techoY / CASILLA,
                                      juego->cantidadCercanos),
                                      16, alto - 56, 18, (Color){ 255, 240, 160, 255 }, COL_TEXTO_CONTORNO);
    }

    if (Nivel_Cantidad(juego->nivel) == 0) {
        Interfaz_DibujarTextoCentrado("El nivel esta vacio: vuelve al editor (ESC) y coloca objetos",
                                      (Vector2){ ancho * 0.5f, alto * 0.18f }, 22, WHITE, COL_TEXTO_CONTORNO);
    }

    if (juego->pausado) {
        DrawRectangle(0, 0, (int)ancho, (int)alto, Fade(BLACK, 0.5f));
        Interfaz_DibujarTextoCentrado("PAUSA", (Vector2){ ancho * 0.5f, alto * 0.42f }, 64, WHITE, COL_TEXTO_CONTORNO);
        Interfaz_DibujarTextoCentrado(juego->enCadena ? "P: continuar    R: reiniciar    ESC: volver al menu"
                                                      : "P: continuar    R: reiniciar    ESC: volver al editor",
                                      (Vector2){ ancho * 0.5f, alto * 0.42f + 64 }, 22, WHITE, COL_TEXTO_CONTORNO);
    }

    if (juego->estado == JUEGO_COMPLETADO) {
        float a = fminf(1.0f, juego->temporizadorEstado / 0.4f);
        DrawRectangle(0, 0, (int)ancho, (int)alto, Fade(BLACK, 0.45f * a));
        const char *titulo = juego->enCadena ? TextFormat("NIVEL %d COMPLETADO!", juego->nivel->numero) : "NIVEL COMPLETADO!";
        Interfaz_DibujarTextoCentrado(titulo, (Vector2){ ancho * 0.5f, alto * 0.38f }, 56,
                                      Fade(COL_BOTON_VERDE, a), Fade(COL_TEXTO_CONTORNO, a));
        Interfaz_DibujarTextoCentrado(TextFormat("Intentos: %d", juego->intentos), (Vector2){ ancho * 0.5f, alto * 0.38f + 60 }, 28,
                                      Fade(WHITE, a), Fade(COL_TEXTO_CONTORNO, a));

        if (juego->enCadena) {
            DibujarFinEnCadena(juego, a);
        } else {
            Interfaz_DibujarTextoCentrado("ENTER: jugar de nuevo    ESC: volver al editor", (Vector2){ ancho * 0.5f, alto * 0.38f + 110 }, 22,
                                          Fade(WHITE, a), Fade(COL_TEXTO_CONTORNO, a));
        }
    }
}

void Juego_Dibujar(const Juego *juego)
{
    Escenario_DibujarFondo(juego->camara);

    BeginMode2D(juego->camara);
    {
        Rectangle vista = Escenario_MundoVisible(juego->camara);

        Interfaz_DibujarTextoContorno(TextFormat("Intento %d", juego->intentos), 2.0f * CASILLA, -5.0f * CASILLA, 60,
                                      WHITE, COL_TEXTO_CONTORNO);

        /* Meta: brillo vertical */
        DrawRectangleGradientH((int)(juego->finX - 60), (int)vista.y, 60, (int)(-vista.y),
                               (Color){ 255, 255, 255, 0 }, (Color){ 255, 255, 255, 110 });

        Escenario_DibujarObjetos(juego->nivel->objetos, vista);

        /* El suelo y el techo van DESPUÉS de los objetos: tapan lo que quedó fuera del pasillo */
        Escenario_DibujarSuelo(vista, juego->pasillo.pisoY);
        Escenario_DibujarTecho(vista, juego->pasillo.techoY);

        if (juego->estado != JUEGO_MUERTO) Jugador_Dibujar(&juego->jugador);

        if (juego->estado == JUEGO_MUERTO) {
            float t = juego->temporizadorEstado;
            float radio = 20.0f + t * 420.0f;
            unsigned char alfa = (unsigned char)(255.0f * fmaxf(0.0f, 1.0f - t / 0.5f));
            if (alfa > 0) DrawRing(juego->jugador.pos, radio - 6.0f, radio, 0.0f, 360.0f, 48, (Color){ 255, 255, 255, alfa });
        }
        DibujarParticulas(juego);

        if (juego->mostrarHitboxes) {
            Jugador_DibujarHitboxes(&juego->jugador);
            for (const struct nodo *aux = juego->nivel->objetos; aux; aux = aux->link) {
                if (CheckCollisionRecs(Objetos_Rect(&aux->dato), vista))
                    Objetos_DibujarHitbox(&aux->dato, (Color){ 255, 60, 60, 255 });
            }
        }
    }
    EndMode2D();

    DibujarInterfazJuego(juego);
}
