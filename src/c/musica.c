#include "musica.h"
#include <stddef.h>

/* ---------------------------
 * CATÁLOGO DE PISTAS
 * Mismo patrón que OBJECT_DEFS en objetos.c: una fila por pista.
 * ---------------------------
 */
typedef struct {
    const char *nombre;
    const char *ruta;
} PistaDef;

static const PistaDef PISTAS[PISTA_CANTIDAD] = {
    [PISTA_BADLAND]       = { "Badland",       RUTA_MUSICA "Badland.mp3"       },
    [PISTA_INFILTRATION]  = { "Infiltration",  RUTA_MUSICA "Infiltration.mp3"  },
    [PISTA_THERMODYNAMIX] = { "Thermodynamix", RUTA_MUSICA "Thermodynamix.mp3" },
};

/* Estado del módulo: una sola pista cargada */
static Music g_musica;
static int   g_pista   = PISTA_NINGUNA;
static bool  g_cargada = false;

/* ---------------------------
 * CICLO DE VIDA
 * ---------------------------
 */
void Musica_Init(void)
{
    if (!IsAudioDeviceReady()) InitAudioDevice();
    g_pista = PISTA_NINGUNA;
    g_cargada = false;
}

static void Descargar(void)
{
    if (g_cargada) {
        StopMusicStream(g_musica);
        UnloadMusicStream(g_musica);
    }
    g_musica = (Music){ 0 };
    g_cargada = false;
    g_pista = PISTA_NINGUNA;
}

void Musica_Cerrar(void)
{
    Descargar();
    if (IsAudioDeviceReady()) CloseAudioDevice();
}

/* ---------------------------
 * CATÁLOGO
 * ---------------------------
 */
bool Musica_PistaValida(int pista)
{
    return pista >= 0 && pista < PISTA_CANTIDAD;
}

const char *Musica_Nombre(int pista)
{
    return Musica_PistaValida(pista) ? PISTAS[pista].nombre : "Sin musica";
}

bool Musica_Seleccionar(int pista)
{
    if (pista == g_pista && (g_cargada || pista == PISTA_NINGUNA))
        return true;

    Descargar();
    if (!Musica_PistaValida(pista))
        return pista == PISTA_NINGUNA;  

    const char *ruta = PISTAS[pista].ruta;
    if (!FileExists(ruta)) {
        TraceLog(LOG_WARNING, "MUSICA: no se encontro '%s'", ruta);
        return false;
    }

    g_musica = LoadMusicStream(ruta);
    if (g_musica.frameCount == 0 || g_musica.stream.buffer == NULL) {
        TraceLog(LOG_WARNING, "MUSICA: no se pudo cargar '%s'", ruta);
        UnloadMusicStream(g_musica);   /* libera lo que sí alcanzó a abrir */
        g_musica = (Music){ 0 };
        return false;
    }

    g_musica.looping = true;
    SetMusicVolume(g_musica, MUSICA_VOLUMEN);
    g_cargada = true;
    g_pista = pista;
    return true;
}

int Musica_Actual(void)
{
    return g_pista;
}

/* ---------------------------
 * REPRODUCCIÓN
 * ---------------------------
 */
void Musica_Reproducir(void)
{
    if (!g_cargada) return;
    ResumeMusicStream(g_musica);
    StopMusicStream(g_musica);
    PlayMusicStream(g_musica);
}

void Musica_Pausar(void)
{
    if (g_cargada) PauseMusicStream(g_musica);
}

void Musica_Reanudar(void)
{
    if (g_cargada) ResumeMusicStream(g_musica);
}

void Musica_Reiniciar(void)
{
    Musica_Reproducir();
}

void Musica_Detener(void)
{
    if (g_cargada) StopMusicStream(g_musica);
}

void Musica_Actualizar(void)
{
    if (g_cargada) UpdateMusicStream(g_musica);
}

bool Musica_Sonando(void)
{
    return g_cargada && IsMusicStreamPlaying(g_musica);
}

float Musica_Segundos(void)
{
    return g_cargada ? GetMusicTimePlayed(g_musica) : 0.0f;
}
