#ifndef MENU_H
#define MENU_H

#include "raylib.h"
#include "config.h"
#include <stdbool.h>

/* ------------------
 * MENÚ PRINCIPAL
 * ------------------
*/

/* ------------------
 * Lo que el menú le pide a main
 * ------------------
*/
typedef enum {
    MENU_SOLICITUD_NINGUNA,
    MENU_SOLICITUD_HISTORIA,   /* play del centro: animaciones y niveles desde nivelSolicitado */
    MENU_SOLICITUD_JUGAR,      /* estrella: solo el nivel, nivelSolicitado dice cuál */
    MENU_SOLICITUD_EDITOR
} SolicitudMenu;

/* ------------------
 * Botón redondo dibujado con una textura del menú.
 * radio ya viene escalado al tamaño de la ventana.
 * ------------------
*/
typedef struct {
    Texture2D textura;
    Vector2 centro;
    float radio;
    float escalaAnimada;      /* 1 normal; crece con el mouse y se encoge al presionar */
    bool sobreElBoton;
    bool presionado;          /* el clic empezó sobre este botón */
    bool habilitado;
} BotonMenu;

/* ------------------
 * Lo que el menú sabe de cada archivo niveles/nivelN.txt
 * ------------------
*/
typedef struct {
    bool disponible;          /* el archivo carga y tiene al menos un objeto */
    int  cantidadObjetos;
    int  musica;
} ResumenNivel;

/* ------------------
 * Estado del menú. Vive en main (estático) durante toda la ejecución.
 * ------------------
*/
typedef struct {
    Texture2D texturaJugar, texturaNiveles, texturaEditor;
    Music musicaFondo;
    bool musicaCargada;

    ResumenNivel niveles[NUM_NIVELES];
    int cantidadDisponibles;

    BotonMenu botonJugar, botonNiveles, botonEditor;

    /* Ventana con la lista de niveles disponibles (se abre con la estrella) */
    bool selectorAbierto;
    float aperturaSelector;   /* 0 cerrado .. 1 abierto (animación) */
    Rectangle panelSelector;
    Rectangle tarjetas[NUM_NIVELES];
    BotonMenu botonesSelector[NUM_NIVELES];
    int tarjetaPresionada;    /* -1 = ninguna */

    Camera2D camaraFondo;
    float tiempo;
    float tiempoAvisoSinNiveles;   /* resalta la leyenda al intentar jugar sin niveles */

    SolicitudMenu solicitud;
    int nivelSolicitado;
} Menu;

/* ------------------
 * Ciclo de vida.
 *  Menu_Iniciar: carga texturas y música. Después de InitWindow y Musica_Iniciar.
 *  Menu_Liberar: descarga todo. Antes de Musica_Cerrar y CloseWindow.
 *  Menu_Entrar:  al mostrar el menú; revisa los niveles y reinicia la música.
 *  Menu_Salir:   al dejar el menú; detiene la música.
 * ------------------
*/
void Menu_Iniciar(Menu *menu);
void Menu_Liberar(Menu *menu);
void Menu_Entrar(Menu *menu);
void Menu_Salir(Menu *menu);

/* ------------------
 * Revisa qué archivos de nivel existen y tienen objetos
 * ------------------
*/
void Menu_RevisarNiveles(Menu *menu);

/* ------------------
 * Número del primer nivel disponible DESPUÉS de numeroActual (0 si no hay).
 * Con numeroActual = 0 devuelve el primer nivel disponible.
 * ------------------
*/
int Menu_SiguienteNivelDisponible(const Menu *menu, int numeroActual);

void Menu_Actualizar(Menu *menu, float tiempoTranscurrido);
void Menu_Dibujar(const Menu *menu);

#endif /* MENU_H */
