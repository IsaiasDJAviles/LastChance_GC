#include "jugador.h"
#include <math.h>
#include <string.h>

/* ------------------
 * Una textura por vehículo (pixel art: filtro POINT para que no se difumine)
 * ------------------
*/
static Texture2D g_texturas[VEHICULO_CANTIDAD];

static const char *const RUTAS_TEXTURAS[VEHICULO_CANTIDAD] = {
    [VEHICULO_CUBO] = ICONO_CUBO,
    [VEHICULO_NAVE] = ICONO_NAVE,
    [VEHICULO_WAVE] = ICONO_WAVE,
};

void Jugador_CargarRecursos(void)
{
    for (int v = 0; v < VEHICULO_CANTIDAD; v++) {
        g_texturas[v] = (Texture2D){ 0 };
        if (!FileExists(RUTAS_TEXTURAS[v])) {
            TraceLog(LOG_WARNING, "JUGADOR: no se encontro '%s'", RUTAS_TEXTURAS[v]);
            continue;
        }
        g_texturas[v] = LoadTexture(RUTAS_TEXTURAS[v]);
        if (g_texturas[v].id != 0) SetTextureFilter(g_texturas[v], TEXTURE_FILTER_POINT);
    }
}

void Jugador_LiberarRecursos(void)
{
    for (int v = 0; v < VEHICULO_CANTIDAD; v++) {
        if (g_texturas[v].id != 0) UnloadTexture(g_texturas[v]);
        g_texturas[v] = (Texture2D){ 0 };
    }
}

/* ------------------
 * TAMAÑOS POR VEHÍCULO
 * ------------------
*/
static float LadoCuerpo(TipoVehiculo vehiculo)
{
    switch (vehiculo) {
    case VEHICULO_NAVE: return TAM_CUERPO_NAVE;
    case VEHICULO_WAVE: return TAM_CUERPO_WAVE;
    default:            return TAM_CUERPO_CUBO;
    }
}

/* ------------------
 * Lado (px) de la caja con la que el vehículo toca los peligros
 * ------------------
*/
static float LadoPeligro(TipoVehiculo vehiculo)
{
    switch (vehiculo) {
    case VEHICULO_NAVE: return TAM_PELIGRO_NAVE;
    case VEHICULO_WAVE: return TAM_PELIGRO_WAVE;
    default:            return TAM_PELIGRO_CUBO;
    }
}

/* ------------------
 * Lado (px) con el que se dibuja el sprite del vehículo
 * ------------------
*/
static float LadoDibujo(TipoVehiculo vehiculo)
{
    switch (vehiculo) {
    case VEHICULO_NAVE: return TAM_DIBUJO_NAVE;
    case VEHICULO_WAVE: return TAM_DIBUJO_WAVE;
    default:            return TAM_DIBUJO_CUBO;
    }
}

Rectangle Jugador_Cuerpo(const Jugador *jugador)
{
    float lado = LadoCuerpo(jugador->vehiculo);
    return (Rectangle){ jugador->pos.x - lado * 0.5f, jugador->pos.y - lado * 0.5f, lado, lado };
}

Rectangle Jugador_CajaPeligro(const Jugador *jugador)
{
    float lado = LadoPeligro(jugador->vehiculo);
    return (Rectangle){ jugador->pos.x - lado * 0.5f, jugador->pos.y - lado * 0.5f, lado, lado };
}

const char *Jugador_NombreVehiculo(TipoVehiculo vehiculo)
{
    switch (vehiculo) {
    case VEHICULO_NAVE: return "Nave";
    case VEHICULO_WAVE: return "Wave";
    default:            return "Cubo";
    }
}

/* ------------------
 * INICIO Y CAMBIO DE VEHÍCULO
 * ------------------
*/
void Jugador_Iniciar(Jugador *jugador)
{
    memset(jugador, 0, sizeof *jugador);
    jugador->vehiculo = VEHICULO_CUBO;
    jugador->pos = (Vector2){ CASILLA * 0.5f, -TAM_CUERPO_CUBO * 0.5f };
    jugador->enSuelo = true;
}

/* ------------------
 * Limita un valor al rango [minimo, maximo]
 * ------------------
*/
static float Acotar(float valor, float minimo, float maximo)
{
    return valor < minimo ? minimo : (valor > maximo ? maximo : valor);
}

void Jugador_CambiarVehiculo(Jugador *jugador, TipoVehiculo vehiculo)
{
    if (vehiculo == jugador->vehiculo || vehiculo <= VEHICULO_NINGUNO || vehiculo >= VEHICULO_CANTIDAD) return;

    jugador->vehiculo = vehiculo;
    jugador->enSuelo = false;
    jugador->pegadoTecho = false;
    jugador->estelaCantidad = 0;
    jugador->estelaDireccion = 2; 

    switch (vehiculo) {
    case VEHICULO_NAVE:
        jugador->vy = Acotar(jugador->vy, -NAVE_VELOCIDAD_MAX_SUBIDA, NAVE_VELOCIDAD_MAX_BAJADA);
        jugador->rotacion = 0.0f;
        break;
    case VEHICULO_WAVE:   /* el wave no tiene inercia: arranca plano */
        jugador->vy = 0.0f;
        jugador->rotacion = 0.0f;
        break;
    default:
        jugador->vy = Acotar(jugador->vy, -VELOCIDAD_SALTO, VELOCIDAD_CAIDA);
        break;
    }
}

/* ------------------
 * VELOCIDAD VERTICAL: aquí es donde se diferencian los vehículos
 * ------------------
*/
static void ActualizarVelocidadVertical(Jugador *jugador, float tiempoTranscurrido, bool mantenido)
{
    switch (jugador->vehiculo) {
    case VEHICULO_CUBO:
        /* Mantener presionado = saltar en cuanto toque el suelo (como en GD) */
        if (jugador->enSuelo && mantenido) {
            jugador->vy = -VELOCIDAD_SALTO;
            jugador->enSuelo = false;
        }
        jugador->vy += GRAVEDAD * tiempoTranscurrido;
        if (jugador->vy > VELOCIDAD_CAIDA) jugador->vy = VELOCIDAD_CAIDA;
        break;

    case VEHICULO_NAVE:
        /* Sin clic cae acelerando; con clic sube acelerando; ambos con tope */
        if (mantenido) jugador->vy -= NAVE_ACELERACION_SUBIDA * tiempoTranscurrido;
        else           jugador->vy += NAVE_ACELERACION_BAJADA * tiempoTranscurrido;
        jugador->vy = Acotar(jugador->vy, -NAVE_VELOCIDAD_MAX_SUBIDA, NAVE_VELOCIDAD_MAX_BAJADA);
        break;

    case VEHICULO_WAVE:
        /* Diente de sierra: dirección fija a 45°, cambio instantáneo */
        jugador->vy = mantenido ? -WAVE_VELOCIDAD_VERTICAL : WAVE_VELOCIDAD_VERTICAL;
        break;

    default:
        break;
    }
}

/* ------------------
 * COLISIONES CON SÓLIDOS
 * ------------------
*/

/* ------------------
 * Rectángulo de hitbox de un sólido; false si el objeto no es sólido o no tiene rectanguloángulo
 * ------------------
*/
static bool RectSolido(const ObjetoNivel *objeto, Rectangle *rectangulo)
{
    const DefObjeto *def = Objetos_ObtenerDef(objeto->tipo);
    return def && def->categoria == SOLIDO && Objetos_ObtenerHitboxRect(objeto, rectangulo);
}

/* ------------------
 * Devuelve false si el jugador murió por un choque lateral.
 * ------------------
*/
static bool ResolverEjeX(Jugador *jugador, const ObjetoNivel *const *objetos, int cantidad, bool *apoyado)
{
    Rectangle cuerpo = Jugador_Cuerpo(jugador);

    for (int i = 0; i < cantidad; i++) {
        Rectangle bloque;
        if (!RectSolido(objetos[i], &bloque) || !CheckCollisionRecs(cuerpo, bloque)) continue;

        float hundidoAbajo  = (cuerpo.y + cuerpo.height) - bloque.y;    /* entró por la cara superior */
        float hundidoArriba = (bloque.y + bloque.height) - cuerpo.y;    /* entró por la cara inferior */

        if (hundidoAbajo <= TOLERANCIA_ESCALON) {
            jugador->pos.y -= hundidoAbajo;
            if (jugador->vy >= 0.0f) {   /* si va subiendo (salto) conserva el impulso */
                jugador->vy = 0.0f;
                *apoyado = true;
            }
        } else if (hundidoArriba <= TOLERANCIA_ESCALON && jugador->vehiculo != VEHICULO_CUBO) {
            jugador->pos.y += hundidoArriba;
            if (jugador->vy < 0.0f) jugador->vy = 0.0f;
        } else {
            return false;
        }
        cuerpo = Jugador_Cuerpo(jugador);
    }
    return true;
}

/* ------------------
 * Después de avanzar en Y. Devuelve false si el cubo golpeó la cara inferior de un bloque.
 * ------------------
*/
static bool ResolverEjeY(Jugador *jugador, const ObjetoNivel *const *objetos, int cantidad)
{
    Rectangle cuerpo = Jugador_Cuerpo(jugador);

    for (int i = 0; i < cantidad; i++) {
        Rectangle bloque;
        if (!RectSolido(objetos[i], &bloque) || !CheckCollisionRecs(cuerpo, bloque)) continue;

        float hundidoAbajo  = (cuerpo.y + cuerpo.height) - bloque.y;
        float hundidoArriba = (bloque.y + bloque.height) - cuerpo.y;
        bool cae = jugador->vy > 0.0f || (jugador->vy == 0.0f && hundidoAbajo <= hundidoArriba);

        if (cae) {   /* aterriza sobre el bloque */
            jugador->pos.y -= hundidoAbajo;
            jugador->vy = 0.0f;
            jugador->enSuelo = true;
        } else {     /* choca con la cara inferior */
            if (jugador->vehiculo == VEHICULO_CUBO) return false;
            jugador->pos.y += hundidoArriba;
            jugador->vy = 0.0f;
            jugador->pegadoTecho = true;
        }
        cuerpo = Jugador_Cuerpo(jugador);
    }
    return true;
}

/* ------------------
 * Suelo y techo del pasillo: topes duros que nunca matan.
 * El cubo solo tiene suelo; la nave y el wave tienen suelo y techo.
 * ------------------
*/
static void AplicarLimites(Jugador *jugador, LimitesPasillo limites)
{
    float mitad = LadoCuerpo(jugador->vehiculo) * 0.5f;

    if (jugador->pos.y + mitad > limites.pisoY) {
        jugador->pos.y = limites.pisoY - mitad;
        if (jugador->vy > 0.0f) jugador->vy = 0.0f;
        jugador->enSuelo = true;
    }
    if (jugador->vehiculo != VEHICULO_CUBO && limites.hayTecho && jugador->pos.y - mitad < limites.techoY) {
        jugador->pos.y = limites.techoY + mitad;
        if (jugador->vy < 0.0f) jugador->vy = 0.0f;
        jugador->pegadoTecho = true;
    }
}

/* ------------------
 * La caja de peligro del jugador toca algún obstáculo de la lista
 * ------------------
*/
static bool TocaPeligro(const Jugador *jugador, const ObjetoNivel *const *objetos, int cantidad)
{
    Rectangle caja = Jugador_CajaPeligro(jugador);
    for (int i = 0; i < cantidad; i++) {
        const DefObjeto *def = Objetos_ObtenerDef(objetos[i]->tipo);
        if (def && def->categoria == OBSTACULO && Objetos_Colisiona(objetos[i], caja)) return true;
    }
    return false;
}

/* ------------------
 * ROTACIÓN Y ESTELA (solo visuales)
 * ------------------
*/
static void ActualizarRotacion(Jugador *jugador, float tiempoTranscurrido)
{
    switch (jugador->vehiculo) {
    case VEHICULO_CUBO:
        /* Gira en el aire y se acomoda al múltiplo de 90° más cercano al caer */
        if (!jugador->enSuelo) {
            jugador->rotacion += VUELTA_SALTO * tiempoTranscurrido;
        } else {
            float objetivo = roundf(jugador->rotacion / 90.0f) * 90.0f;
            jugador->rotacion += (objetivo - jugador->rotacion) * fminf(1.0f, tiempoTranscurrido * 30.0f);
        }
        if (jugador->rotacion >= 360.0f) jugador->rotacion -= 360.0f;
        break;

    case VEHICULO_NAVE: {
        float objetivo = atan2f(jugador->vy, VELOCIDAD_JUGADOR) * RAD2DEG;
        jugador->rotacion += (objetivo - jugador->rotacion) * fminf(1.0f, tiempoTranscurrido * NAVE_ROTACION_SUAVIZADO);
    } break;

    case VEHICULO_WAVE:
        /* Siempre a +-45°; plano mientras resbala por el suelo o el techo */
        if (jugador->vy > 1.0f) jugador->rotacion =  45.0f;
        else if (jugador->vy < -1.0f) jugador->rotacion = -45.0f;
        else jugador->rotacion = 0.0f;
        break;

    default:
        break;
    }
}

/* ------------------
 * Agrega un vértice a la estela del wave cada vez que cambia de dirección y recorta lo viejo
 * ------------------
*/
static void ActualizarEstela(Jugador *jugador)
{
    if (jugador->vehiculo != VEHICULO_WAVE) return;

    int direccion = jugador->vy > 1.0f ? 1 : (jugador->vy < -1.0f ? -1 : 0);

    /* Un vértice nuevo en cada cambio de dirección: la estela es una quebrada */
    if (direccion != jugador->estelaDireccion) {
        if (jugador->estelaCantidad == WAVE_ESTELA_PUNTOS) {
            memmove(jugador->estela, jugador->estela + 1, sizeof(Vector2) * (WAVE_ESTELA_PUNTOS - 1));
            jugador->estelaCantidad--;
        }
        jugador->estela[jugador->estelaCantidad++] = jugador->pos;
        jugador->estelaDireccion = direccion;
    }

    /* Descartar el tramo que ya quedó demasiado atrás */
    while (jugador->estelaCantidad >= 2 && jugador->estela[1].x < jugador->pos.x - WAVE_ESTELA_LARGO) {
        memmove(jugador->estela, jugador->estela + 1, sizeof(Vector2) * (size_t)(jugador->estelaCantidad - 1));
        jugador->estelaCantidad--;
    }
}

/* ------------------
 * UN PASO DE FÍSICA
 * ------------------
*/
bool Jugador_Paso(Jugador *jugador, float tiempoTranscurrido, bool mantenido, LimitesPasillo limites,
                  const ObjetoNivel *const *cercanos, int cantidad)
{
    ActualizarVelocidadVertical(jugador, tiempoTranscurrido, mantenido);

    /* 1) Eje X: avanza y revisa choques de costado */
    bool apoyadoEnEscalon = false;
    jugador->pos.x += VELOCIDAD_JUGADOR * tiempoTranscurrido;
    if (!ResolverEjeX(jugador, cercanos, cantidad, &apoyadoEnEscalon)) return false;

    /* 2) Eje Y: avanza y se apoya / choca por arriba o por debajo */
    jugador->enSuelo = apoyadoEnEscalon;
    jugador->pegadoTecho = false;
    jugador->pos.y += jugador->vy * tiempoTranscurrido;
    if (!ResolverEjeY(jugador, cercanos, cantidad)) return false;

    /* 3) Suelo y techo del pasillo */
    AplicarLimites(jugador, limites);

    /* 4) Pinchos y sierras */
    if (TocaPeligro(jugador, cercanos, cantidad)) return false;

    ActualizarRotacion(jugador, tiempoTranscurrido);
    ActualizarEstela(jugador);
    return true;
}

/* ------------------
 * DIBUJO
 * ------------------
*/

/* ------------------
 * Dibuja la textura del vehículo centrada en pos, con el lado mayor igual
 * al tamaño de dibujo y respetando la proporción del PNG.
 * ------------------
*/
static bool DibujarTextura(const Jugador *jugador, float rotacionExtra)
{
    Texture2D textura = g_texturas[jugador->vehiculo];
    if (textura.id == 0) return false;

    float lado = LadoDibujo(jugador->vehiculo);
    float mayor = (float)(textura.width > textura.height ? textura.width : textura.height);
    float ancho = lado * textura.width / mayor, alto = lado * textura.height / mayor;

    Rectangle origen  = { 0, 0, (float)textura.width, (float)textura.height };
    Rectangle destino = { jugador->pos.x, jugador->pos.y, ancho, alto };
    Vector2   pivote  = { ancho * 0.5f, alto * 0.5f };
    DrawTexturePro(textura, origen, destino, pivote, jugador->rotacion + rotacionExtra, COL_TINTE_JUGADOR);
    return true;
}

/* ------------------
 * Cuadrado centrado en "centro" y girado "rotacion" grados
 * ------------------
*/
static void DibujarCuadroGirado(Vector2 centro, float lado, float rotacion, Color color)
{
    DrawRectanglePro((Rectangle){ centro.x, centro.y, lado, lado }, (Vector2){ lado * 0.5f, lado * 0.5f }, rotacion, color);
}

/* ------------------
 * Sin textura: cubo con cuadros anidados (como la primera versión)
 * ------------------
*/
static void DibujarCuboSimple(const Jugador *jugador)
{
    float s = TAM_DIBUJO_CUBO;
    DibujarCuadroGirado(jugador->pos, s,          jugador->rotacion, BLACK);
    DibujarCuadroGirado(jugador->pos, s * 0.86f,  jugador->rotacion, COL_JUGADOR_PRINCIPAL);
    DibujarCuadroGirado(jugador->pos, s * 0.56f,  jugador->rotacion, BLACK);
    DibujarCuadroGirado(jugador->pos, s * 0.44f,  jugador->rotacion, COL_JUGADOR_SECUNDARIO);
    DibujarCuadroGirado(jugador->pos, s * 0.16f,  jugador->rotacion, BLACK);
}

/* ------------------
 * Sin textura: punta de flecha que mira hacia donde apunta "rotacion"
 * ------------------
*/
static void DibujarFlechaSimple(const Jugador *jugador, float lado, Color relleno)
{
    float a = jugador->rotacion * DEG2RAD;
    float c = cosf(a), s = sinf(a);
    float largo = lado * 0.5f, ancho = lado * 0.38f;
    Vector2 punta  = { jugador->pos.x + c * largo, jugador->pos.y + s * largo };
    Vector2 atras1 = { jugador->pos.x - c * largo - s * ancho, jugador->pos.y - s * largo + c * ancho };
    Vector2 atras2 = { jugador->pos.x - c * largo + s * ancho, jugador->pos.y - s * largo - c * ancho };
    float cruz = (atras1.x - punta.x) * (atras2.y - punta.y) - (atras1.y - punta.y) * (atras2.x - punta.x);
    if (cruz < 0.0f) { DrawTriangle(punta, atras1, atras2, relleno); }
    else             { DrawTriangle(punta, atras2, atras1, relleno); }
    DrawTriangleLines(punta, atras1, atras2, BLACK);
}

/* ------------------
 * Dibuja la estela del wave como una quebrada que se desvanece
 * ------------------
*/
static void DibujarEstela(const Jugador *jugador)
{
    if (jugador->estelaCantidad == 0) return;

    for (int pasada = 0; pasada < 2; pasada++) {
        float grosor = pasada == 0 ? WAVE_ESTELA_GROSOR * 1.7f : WAVE_ESTELA_GROSOR;
        Color color = pasada == 0 ? BLACK : COL_VEHICULO_WAVE;

        for (int i = 0; i < jugador->estelaCantidad; i++) {
            Vector2 a = jugador->estela[i];
            Vector2 b = (i + 1 < jugador->estelaCantidad) ? jugador->estela[i + 1] : jugador->pos;
            float atras = jugador->pos.x - fminf(a.x, b.x);                 /* qué tan vieja es la punta de atrás */
            float alfa = Acotar(1.0f - atras / WAVE_ESTELA_LARGO, 0.0f, 1.0f);
            DrawLineEx(a, b, grosor, Fade(color, alfa * (pasada == 0 ? 0.55f : 1.0f)));
            DrawCircleV(b, grosor * 0.5f, Fade(color, alfa * (pasada == 0 ? 0.55f : 1.0f)));
        }
    }
}

void Jugador_Dibujar(const Jugador *jugador)
{
    switch (jugador->vehiculo) {
    case VEHICULO_NAVE:
        /* El PNG apunta arriba-derecha: se gira 45° de más para que mire a la derecha */
        if (!DibujarTextura(jugador, NAVE_ROTACION_BASE)) DibujarFlechaSimple(jugador, TAM_DIBUJO_NAVE, COL_VEHICULO_NAVE);
        break;

    case VEHICULO_WAVE:
        DibujarEstela(jugador);
        if (!DibujarTextura(jugador, 0.0f)) DibujarFlechaSimple(jugador, TAM_DIBUJO_WAVE, COL_VEHICULO_WAVE);
        break;

    default:
        if (!DibujarTextura(jugador, 0.0f)) DibujarCuboSimple(jugador);
        break;
    }
}

void Jugador_DibujarHitboxes(const Jugador *jugador)
{
    DrawRectangleLinesEx(Jugador_Cuerpo(jugador), 2.0f, (Color){ 80, 160, 255, 255 });
    DrawRectangleLinesEx(Jugador_CajaPeligro(jugador), 2.0f, RED);
}
