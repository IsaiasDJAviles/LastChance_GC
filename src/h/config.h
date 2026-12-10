#ifndef CONFIG_H
#define CONFIG_H

#include "raylib.h"

/* ------------------
 * VENTANA DEL JUEGO
 * ------------------
*/
#define VENTANA_TITULO      "The Last Chance-GC-IJAR"
#define PANTALLA_ANCHO      1920
#define PANTALLA_ALTO       1080   /* FHD */
#define PANTALLA_ANCHO_MIN  1280
#define PANTALLA_ALTO_MIN   720    /* HD  */

/* ------------------
 * Alto (en píxeles de mundo) que la cámara del juego muestra siempre.
 * ------------------
*/
#define ALTO_REFERENCIA     720.0f

/* ------------------
 * RUTAS DE ARCHIVOS
 * Relativas a la carpeta
 * ------------------
*/
#define RUTA_ASSETS         "assets/"
#define RUTA_DECO           RUTA_ASSETS "Deco/"
#define RUTA_ICONOS         RUTA_ASSETS "Iconos/"
#define RUTA_OBSTACULOS     RUTA_ASSETS "Obstaculos/"
#define RUTA_PORTALES       RUTA_ASSETS "Portales/"
#define RUTA_ROSTRO         RUTA_ASSETS "Rostro/"
#define RUTA_MUSICA         "music/"
#define RUTA_MENU           RUTA_ASSETS "menu/"

/* ------------------
 * Sprites de los tres vehículos del jugador
 * ------------------
*/
#define ICONO_CUBO          RUTA_ICONOS "Cubo.png"
#define ICONO_NAVE          RUTA_ICONOS "Nave.png"
#define ICONO_WAVE          RUTA_ICONOS "Wave.png"

#define ROSTRO_MALLA        RUTA_ROSTRO "rostro_malla.txt"
#define ROSTRO_TEXTURA      RUTA_ROSTRO "textura.png"

/* ------------------
 * Un archivo por nivel.
 * Uso: TextFormat(RUTA_NIVEL_FMT, 1) -> "niveles/nivel1.txt"
 * ------------------
*/
#define RUTA_NIVELES        "niveles/"
#define RUTA_NIVEL_FMT      RUTA_NIVELES "nivel%d.txt"

/* ------------------
 * ESTRUCTURA DEL JUEGO
 * ------------------
*/
#define NUM_NIVELES            3
#define NUM_ANIMACIONES        3       /* una antes de cada nivel */

/* ------------------
 * ARCHIVO DE NIVEL (.txt)
 * ------------------
*/
#define NIVEL_FIRMA         "TLCNIVEL"
#define NIVEL_VERSION       2

/* ------------------
 * CONFIGURACIÓN DEL ESCENARIO
 * El suelo base está en y = 0 y hacia arriba la y es negativa.
 * ------------------
*/
#define CASILLA             64.0f
#define ALTURA_MAXIMA       40      /* casillas hacia arriba desde el suelo */
#define ANCHURA_MAXIMA      20000   /* casillas hacia la derecha            */

/* ------------------
 * La lista de objetos es dinámica y no tiene tope real; este límite solo
 * protege contra un .txt dañado que pida millones de objetos.
 * ------------------
*/
#define MAX_OBJETOS         5000

/* ------------------
 * FÍSICAS COMUNES DEL JUGADOR
 * ------------------
*/
#define TAMANIO_JUGADOR     CASILLA
#define VELOCIDAD_JUGADOR   (10.5f * CASILLA)
#define PASO_FISICA         (1.0f / 240.0f)
#define TIEMPO_REAPARICION  0.9f  

/* ------------------
 * Tolerancia de escalón: si el jugador choca de lado contra un bloque cuya
 * cara superior (o inferior, en nave y wave) queda a menos de esta distancia,
 * se acomoda encima en vez de morir. Perdona los aterrizajes por un píxel.
 * ------------------
*/
#define TOLERANCIA_ESCALON  (0.20f * CASILLA)

/* ------------------
 * VEHÍCULO 1: CUBO
 * Salto de altura fija; mantener presionado salta otra vez al tocar el piso.
 * ------------------
*/
#define ALTURA_SALTO        (2.15f * CASILLA)
#define TIEMPO_AIRE         0.44f
#define GRAVEDAD            (8.0f * ALTURA_SALTO / (TIEMPO_AIRE * TIEMPO_AIRE))
#define VELOCIDAD_SALTO     (4.0f * ALTURA_SALTO / TIEMPO_AIRE)
#define VELOCIDAD_CAIDA     (2.6f * VELOCIDAD_SALTO)
#define VUELTA_SALTO        (180.0f / TIEMPO_AIRE)   /* grados por segundo en el aire */

/* ------------------
 * VEHÍCULO 2: NAVE
 * ------------------
*/
#define NAVE_ACELERACION_SUBIDA    (37.0f * CASILLA)
#define NAVE_ACELERACION_BAJADA    (32.0f * CASILLA)
#define NAVE_VELOCIDAD_MAX_SUBIDA  (9.5f * CASILLA)
#define NAVE_VELOCIDAD_MAX_BAJADA  (11.0f * CASILLA)
#define NAVE_ROTACION_BASE         45.0f 
#define NAVE_ROTACION_SUAVIZADO    18.0f   /* qué tan rápido el ángulo sigue a la velocidad */

/* ------------------
 * VEHÍCULO 3: WAVE
 * ------------------
*/
#define WAVE_VELOCIDAD_VERTICAL    VELOCIDAD_JUGADOR
#define WAVE_ESTELA_PUNTOS         64     
#define WAVE_ESTELA_LARGO          (9.0f * CASILLA)
#define WAVE_ESTELA_GROSOR         (0.16f * CASILLA)

/* ------------------
 * Tamaños de cada vehículo, en píxeles de mundo.
 * ------------------
*/
#define TAM_CUERPO_CUBO     (1.00f * CASILLA)
#define TAM_CUERPO_NAVE     (0.80f * CASILLA)
#define TAM_CUERPO_WAVE     (0.30f * CASILLA)

#define TAM_PELIGRO_CUBO    (0.70f * CASILLA)
#define TAM_PELIGRO_NAVE    (0.70f * CASILLA)
#define TAM_PELIGRO_WAVE    (0.20f * CASILLA)

#define TAM_DIBUJO_CUBO     (1.00f * CASILLA)
#define TAM_DIBUJO_NAVE     (1.15f * CASILLA)
#define TAM_DIBUJO_WAVE     (0.75f * CASILLA)

/* ------------------
 * PASILLOS (techo y suelo de la nave y del wave)
 * ------------------
*/
#define ALTURA_PASILLO          10
#define VELOCIDAD_PASILLO       (22.0f * CASILLA)
#define PASILLO_MARGEN_SALIDA   14   /* casillas extra que se aleja el techo al salir de un pasillo */

/* ------------------
 * CÁMARA DEL JUEGO
 * ------------------
*/
#define CAMARA_POSICION_X       0.30f 
#define CAMARA_SUELO_CUBO       0.72f 
#define CAMARA_SUAVIZADO        7.0f 
#define CAMARA_ELEVACION_CUBO   (4.0f * CASILLA)

/* ------------------
 * MÚSICA
 * ------------------
*/
#define MUSICA_VOLUMEN      0.7f

/* ------------------
 * ANIMACIÓN DEL LOGO DE RAYLIB
*/
#define LOGO_LADO                   256.0f
#define LOGO_GROSOR                 16.0f
#define LOGO_ALTO_REFERENCIA        720.0f  
#define LOGO_TIEMPO_PARPADEO        2.0f   
#define LOGO_PERIODO_PARPADEO       0.25f    
#define LOGO_VELOCIDAD_BARRAS       240.0f  
#define LOGO_TIEMPO_POR_LETRA       0.2f   
#define LOGO_LETRAS_ANTES_DE_DESVANECER  10
#define LOGO_VELOCIDAD_DESVANECIDO  1.2f   
#define LOGO_PAUSA_FINAL            0.3f   

/* ------------------
 * MENÚ PRINCIPAL
 * Las medidas están pensadas para 1920 x 1080 y se escalan con la ventana.
 * ------------------
*/
#define MENU_TEXTURA_JUGAR          RUTA_MENU "play.png"
#define MENU_TEXTURA_NIVELES        RUTA_MENU "star.png"
#define MENU_TEXTURA_EDITOR         RUTA_MENU "editor.png"
#define MENU_MUSICA                 RUTA_MUSICA "JungleDriver.mp3"
#define MENU_MUSICA_VOLUMEN         0.6f
#define MENU_ANCHO_REFERENCIA       1920.0f
#define MENU_ALTO_REFERENCIA        1080.0f
#define MENU_DIAMETRO_JUGAR         300.0f
#define MENU_DIAMETRO_LATERAL       200.0f
#define MENU_DIAMETRO_SELECTOR      110.0f
#define MENU_VELOCIDAD_FONDO        (2.5f * CASILLA)   /* desplazamiento del fondo (px de mundo / s) */
#define MENU_ALTURA_SUELO           0.88f              /* fracción de la pantalla donde queda el suelo */
#define MENU_TEXTO_SIN_NIVELES      "Sin niveles por el momento"

/* ------------------
 * ANIMACIONES ENTRE NIVELES
 * La historia, las cámaras y los tiempos están en guion.c
 * ------------------
*/
#define CINEMATICA_LETRAS_POR_SEGUNDO   30.0f
#define CINEMATICA_FUNDIDO              0.45f   /* segundos que tarda en aparecer cada viñeta */
#define CINEMATICA_FRANJA_SUPERIOR      0.07f   /* fracciones del alto de la pantalla */
#define CINEMATICA_FRANJA_INFERIOR      0.20f

/* ------------------
 * EDITOR
 * ------------------
*/
#define EDITOR_ALTO_PANEL   190.0f
#define EDITOR_ZOOM_MIN     0.3f
#define EDITOR_ZOOM_MAX     2.0f
#define HISTORIAL_MAX       128

/* ------------------
 * Menú desplegable (selector de música y de nivel del editor)
 * ------------------
*/
#define DESPLEGABLE_ANCHO   260.0f
#define DESPLEGABLE_ALTO    40.0f   /* alto de la caja y de cada opción */
#define DESPLEGABLE_TEXTO   20

/* ------------------
 * PALETA DE COLORES
 * ------------------
*/
#define COL_FONDO              (Color){  30,  90, 225, 255 }
#define COL_FONDO_CUADRO       (Color){  22,  74, 205, 255 }
#define COL_FONDO_LINEA        (Color){  52, 112, 240, 255 }
#define COL_SUELO              (Color){  12,  60, 190, 255 }
#define COL_SUELO_LINEA        (Color){   8,  45, 160, 255 }
#define COL_SUELO_BORDE        (Color){ 190, 230, 255, 255 }
#define COL_CUADRICULA         (Color){   0,   0,  40,  90 }
#define COL_PANEL              (Color){  14,  16,  26, 255 }
#define COL_PANEL_BORDE        (Color){  70,  80, 110, 255 }
#define COL_TEXTO_CONTORNO     (Color){  18,  18,  24, 255 }
#define COL_TITULO_MENU        (Color){ 255, 228,  60, 255 }
#define COL_AVISO_MENU         (Color){ 255, 120,  90, 255 }

#define COL_BOTON_VERDE        (Color){ 110, 215,  35, 255 }
#define COL_BOTON_CIAN         (Color){  40, 215, 225, 255 }
#define COL_BOTON_GRIS         (Color){ 140, 140, 150, 255 }
#define COL_BOTON_PIZARRA      (Color){  80, 100, 135, 255 }
#define COL_BOTON_MORADO       (Color){ 160,  80, 200, 255 }
#define COL_BOTON_ROJO         (Color){ 215,  70,  60, 255 }
#define COL_BOTON_TURQUESA     (Color){  30, 150, 170, 255 }
#define COL_RANURA             (Color){ 165, 165, 175, 255 }
#define COL_RANURA_VACIA       (Color){  60,  62,  74, 255 }

#define COL_DESPLEGABLE        (Color){  40,  44,  62, 245 }
#define COL_DESPLEGABLE_HOVER  (Color){  70,  80, 110, 255 }
#define COL_DESPLEGABLE_ELEG   (Color){ 110, 215,  35, 255 }   /* opción elegida */

/* ------------------
 * Color de cada vehículo y de su portal (también se usa en el pasillo del editor)
 * ------------------
*/
#define COL_VEHICULO_CUBO      (Color){ 255, 170,  40, 255 }
#define COL_VEHICULO_NAVE      (Color){ 255,  80, 200, 255 }
#define COL_VEHICULO_WAVE      (Color){  40, 200, 255, 255 }

/* ------------------
 * Tinte que se multiplica al sprite de los vehículos
 * ------------------
*/
#define COL_TINTE_JUGADOR      LIME

/* ------------------
 * Por si no carga la textura del jugador
 * ------------------
*/
#define COL_JUGADOR_PRINCIPAL  (Color){ 125, 255,   0, 255 }
#define COL_JUGADOR_SECUNDARIO (Color){   0, 220, 255, 255 }

#endif
